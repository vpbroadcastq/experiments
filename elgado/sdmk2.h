#pragma once
#include <string>
#include <string_view>
#include <concepts>
#include <type_traits>
#include <ranges>
#include <print>
#include <format>
#include <vector>
#include <thread>
#include <chrono>
#include <optional>



class sdmk2 {
    void* p_ {};

public:
    static std::optional<sdmk2> open() noexcept;

    sdmk2(sdmk2&&);
    sdmk2& operator=(sdmk2&&);
    ~sdmk2();

    std::optional<std::string> get_device_path();
    std::optional<std::string> get_manufacturer();
    std::optional<std::string> get_product_string();
    std::optional<std::string> get_serial_number();

    // Read input report
    // TODO:  If input reports from the mk2 are always 15 bytes, this could be an array
    // TODO:  This should encapsulate its own validation logic
    class input_report {
        std::vector<uint8_t> data {};
    public:
        uint8_t report_id() const;
        uint8_t command_id() const;
        std::span<const uint8_t> payload();
        friend class sdmk2;
    };
    std::optional<sdmk2::input_report> read();

    //
    // Get feature reports
    //
    struct firmware_ver {
        std::string ver {};
        uint32_t checksum {};
    };
    std::optional<firmware_ver> get_firmware_ver_ld();
    std::optional<firmware_ver> get_firmware_ver_ap2();
    std::optional<std::string> get_serial_num();  // Duplicates get_serial_number();
    std::optional<firmware_ver> get_firmware_ver_ap1();
    std::optional<int32_t> get_sleep_mode_duration();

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
    std::optional<info> get_device_info();
    //    unit_info = 0x08u,
    //    sleep_mode_duration = 0x0Au,
    

private:
    sdmk2();
    sdmk2(const sdmk2&)=delete;
    sdmk2& operator=(const sdmk2&)=delete;

    std::optional<std::array<uint8_t,32>> get_feature_report(uint8_t);
};




















