#pragma once
#include <array>
#include <expected>
#include <string>
#include <cstdint>
#include <filesystem>
#include <span>
#include <concepts>
#include <type_traits>
#include <ranges>
#include <print>
#include <format>
#include <vector>
#include <thread>
#include <chrono>
#include <string_view>
#include <variant>



class sdmk2 {
    void* p_ {};

public:
    class error {
    public:
        enum class category {
            // Indicates an sdmk2 object that does not represent an underlying physical device.  
            // Possibly it was not successfully initialized, or was moved-from.
            invalid_sdmk2_object,

            hid_init_error,
            hid_open_error,
            hid_get_info_error, // hid_get_device_info fails
            wrong_device_type, // The path supplied to create() was opened by hid but it isn't an sdmk2
            hid_read_error, // hid_read fails
            hid_get_feature_report_error,
            hid_set_nonblocking_error,
            hid_send_feature_report_error,

            invalid_report_size,
            invalid_report_id,
            invalid_command_id,

            file_read_error,
            invalid_image_width,
            invalid_image_h,
            invalid_jpeg_data,

            // A nonblocking read had no pending input.  This isn't really an error (TODO)
            no_data,
            
            missing_device_info,
            invalid_button_state,
            invalid_key_index,
            invalid_background_index,
            invalid_brightness,
            invalid_sleep_duration,
            invalid_image_size,
            hid_write_error,
        };

        explicit error(category cat) noexcept : cat_(cat) {}
        error(category, std::string) noexcept;
        std::string_view info() const noexcept;
        category get_category() const noexcept;

    private:
        error()=delete;

        category cat_ {};
        std::string info_;
    };


    static std::expected<sdmk2,sdmk2::error> open();
    // TODO:  On Windows, this is a device interface path and std::filesystem is probably not appropriate
    static std::expected<sdmk2,sdmk2::error> open(const std::filesystem::path& path);

    sdmk2(sdmk2&&);
    sdmk2& operator=(sdmk2&&);
    ~sdmk2();

    std::expected<void,sdmk2::error> set_nonblocking_reads();
    std::expected<void,sdmk2::error> set_blocking_reads();
    std::expected<std::string,sdmk2::error> get_device_path();
    std::expected<std::string,sdmk2::error> get_manufacturer();
    std::expected<std::string,sdmk2::error> get_product_string();
    std::expected<std::string,sdmk2::error> get_serial_number();

    // Read input report
    class input_report {
        using array_t = std::array<uint8_t,19>;
        using vector_t = std::vector<uint8_t>;
        std::variant<array_t,vector_t> data {};

        input_report()=delete;
        input_report(std::vector<uint8_t>&&);
        input_report(std::span<uint8_t>);
        std::span<const uint8_t> get_view() const;
    public:
        static std::expected<sdmk2::input_report,sdmk2::error> create(std::vector<uint8_t>);

        input_report(const input_report&)=default;
        input_report& operator=(const input_report&)=default;
        input_report(input_report&&);
        input_report& operator=(input_report&&);
        ~input_report()=default;

        uint8_t report_id() const;
        uint8_t command_id() const;
        std::span<const uint8_t> payload() const;
    };

    // A nonblocking read with no pending report returns error::category::no_data.  This isn't really an error.
    std::expected<sdmk2::input_report,sdmk2::error> read();


    class full_button_state {
        uint16_t s_ {};

        static bool is_down(uint16_t, int);
        static bool is_up(uint16_t, int);

        struct down_pred {
            uint16_t state;
            bool operator()(int i) const;
        };

        struct up_pred {
            uint16_t state;
            bool operator()(int i) const;
        };

    public:
        full_button_state()=default;  // No buttons pressed

        // All known input reports are 15 bytes of data corresponding to the state of each button, but,
        // input_report can represent other (bigger) data.  
        static std::expected<full_button_state,sdmk2::error> create(const input_report&);

        int num_down() const;
        int num_up() const;
        int is_down(int) const;
        int is_up(int) const;

        using down_button_view = std::ranges::filter_view<std::ranges::iota_view<int,int>,down_pred>;
        down_button_view down_buttons() const;

        using up_button_view = std::ranges::filter_view<std::ranges::iota_view<int,int>,up_pred>;
        up_button_view up_buttons() const;
    };


    //
    // Getter feature reports
    //
    struct firmware_ver {
        std::string ver {};
        uint32_t checksum {};
    };
    std::expected<firmware_ver,sdmk2::error> get_firmware_ver_ld();
    std::expected<firmware_ver,sdmk2::error> get_firmware_ver_ap2();
    std::expected<std::string,sdmk2::error> get_serial_num();  // Duplicates get_serial_number();
    std::expected<firmware_ver,sdmk2::error> get_firmware_ver_ap1();
    std::expected<int32_t,sdmk2::error> get_sleep_mode_duration();

    struct info {
        uint8_t nrows {};
        uint8_t ncols {};
        uint16_t button_w {};
        uint16_t button_h {};
        uint16_t lcd_w {};
        uint16_t lcd_h {};
        uint8_t image_bpp {};
        uint8_t image_color_scheme {};
        uint8_t num_button_imgs {};
        uint8_t num_lcd_imgs {};
        uint8_t num_frames_demo {};
    };
    std::expected<info,sdmk2::error> get_device_info();
    
    //
    // Setter feature reports
    //
    std::expected<void,sdmk2::error> show_logo();
    struct color {
        uint8_t r {};
        uint8_t g {};
        uint8_t b {};
    };
    std::expected<void,sdmk2::error> fill_lcd(color);
    std::expected<void,sdmk2::error> fill_key(int, color);
    std::expected<void,sdmk2::error> set_backlight_brightness(int); // [0x00,0x64]
    std::expected<void,sdmk2::error> set_sleep_mode_duration(int32_t); // Duration in seconds (TODO:  std::chrono)

    //
    // Output reports. Pass the complete JPEG, already rotated 180 degrees.
    //
    class button_jpeg {
        std::vector<uint8_t> data_;
        explicit button_jpeg(std::vector<uint8_t>&& data);
    public:
        static std::expected<button_jpeg,sdmk2::error> create(const std::filesystem::path& path);
        static std::expected<button_jpeg,sdmk2::error> create(std::vector<uint8_t> data);

        button_jpeg(const button_jpeg&)=default;
        button_jpeg& operator=(const button_jpeg&)=default;
        std::span<const uint8_t> data() const;
    };

    class full_screen_jpeg {
        std::vector<uint8_t> data_;
        explicit full_screen_jpeg(std::vector<uint8_t>&& data);
    public:
        static std::expected<full_screen_jpeg,sdmk2::error> create(const std::filesystem::path& path);
        static std::expected<full_screen_jpeg,sdmk2::error> create(std::vector<uint8_t> data);

        full_screen_jpeg(const full_screen_jpeg&)=default;
        full_screen_jpeg& operator=(const full_screen_jpeg&)=default;
        std::span<const uint8_t> data() const;
    };

    std::expected<void,sdmk2::error> set_full_screen_image(const full_screen_jpeg& image); // 480 x 272
    std::expected<void,sdmk2::error> set_key_image(int k, const button_jpeg& image); // 72 x 72
    std::expected<void,sdmk2::error> set_background(int index, const full_screen_jpeg& image);


private:
    sdmk2();
    sdmk2(const sdmk2&)=delete;
    sdmk2& operator=(const sdmk2&)=delete;
};




















