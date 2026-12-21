#include "sdmk2.h"
#include "utils.h"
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
#include <utility>
#include <hidapi/hidapi.h>


struct impl {
    hid_device* h {nullptr};
    const hid_device_info* info {nullptr};

    enum class get_feature : uint8_t {
        firmware_ver_ld = 0x04u,
        firmware_ver_ap2 = 0x05u,
        serial_num = 0x06u,
        firmware_ver_ap1 = 0x07u,
        unit_info = 0x08u,
        sleep_mode_duration = 0x0Au,
    };

    enum class set_feature : uint8_t {
        show_logo = 0x02u,
        fill_lcd = 0x05u,
        fill_key = 0x06u,
        backlight_brightness = 0x08u,
        sleep_mode_duration = 0x0Du,
    };

    static constexpr uint8_t setter_feature_report_id {0x03};
    static constexpr int max_input_report_sz {512}; // So says the Elgado documentation
    static constexpr uint16_t vendor_id {0x0fd9};
    static constexpr uint16_t product_id {0x0080};
};


//
// sdmk2::input_report
//
std::optional<sdmk2::input_report> sdmk2::input_report::create(std::vector<uint8_t> v) {
    if (v.size() < 4) {
        return {};
    }
    uint16_t payload_len = v[2] + ((v[3])<<8);  // uint16 LE
    if (v.size()-4 < payload_len) {
        return {};
    }
    
    if (v.size() <= 15) {
        return input_report(std::span<uint8_t>(v.data(), v.data()+v.size()));
    }
    return input_report(std::move(v));
}


sdmk2::input_report::input_report(std::vector<uint8_t>&& v) : data(std::move(v)) {
    // No validation.  Should only be called by create()
}


sdmk2::input_report::input_report(std::span<uint8_t> s) {
    // No validation.  Should only be called by create.  The span must have size()==15
    
    // Assert that the first alternate in the variant is the array type so that i can just std::get it
    // without having to explictly construct the thing (the first alt in a variant is what the variant
    // default ctor populates it with).  
    using first_alternate = typename std::remove_reference_t<decltype(std::get<0>(data))>;
    static_assert(std::is_same<first_alternate,array_t>::value);
    std::array<uint8_t,15>& a = std::get<array_t>(data);
    std::ranges::copy(s,a.begin());
}


sdmk2::input_report::input_report(sdmk2::input_report&& rhs) : data(std::move(rhs.data)) {
    rhs.data = array_t{};
    std::get<array_t>(rhs.data).fill(0);
}


sdmk2::input_report& sdmk2::input_report::operator=(sdmk2::input_report&& rhs) {
    data = std::move(rhs.data);
    rhs.data = array_t{};
    std::get<array_t>(rhs.data).fill(0);
    return *this;
}


std::span<const uint8_t> sdmk2::input_report::get_view() const {
    if (std::holds_alternative<array_t>(data)) {
        return std::get<array_t>(data);
    }
    return std::get<vector_t>(data);
}


uint8_t sdmk2::input_report::report_id() const {
    std::span<const uint8_t> s = get_view();
    return s[0];
}


uint8_t sdmk2::input_report::command_id() const {
    std::span<const uint8_t> s = get_view();
    return s[1];
}


std::span<const uint8_t> sdmk2::input_report::payload() {
    std::span<const uint8_t> s = get_view();
    uint16_t len = s[2] + ((s[3])<<8);
    return std::span<const uint8_t>(s.data()+4, len);
}


//
// sdmk2
//
std::optional<sdmk2> sdmk2::open() noexcept {
    int init_result = hid_init();
    if (init_result != 0) {
        std::println("hid_init() == {}",init_result);
        return {};
    }

    // unsigned short vendor_id, unsigned short product_id, const wchar_t *serial_number
    hid_device* h = hid_open(impl::vendor_id, impl::product_id, nullptr);
    if (!h) {
        std::println("Failed to hid_open()");
        return {};
    }

    sdmk2 result{};
    result.p_ = new impl {.h=h};
    return std::move(result);
}


sdmk2::sdmk2() = default;


sdmk2::sdmk2(sdmk2&& rhs) {
    p_ = rhs.p_;
    rhs.p_ = nullptr;
}


sdmk2& sdmk2::operator=(sdmk2&& rhs) {
    if (this == &rhs) {
        return *this;
    }

    if (p_) {
        impl* p = static_cast<impl*>(p_);
        hid_close(p->h);
        delete static_cast<impl*>(p_);
    }

    p_ = rhs.p_;
    rhs.p_ = nullptr;

    return *this;
}


// Not calling hid_exit, because that is process-wide
sdmk2::~sdmk2() {
    if (!p_) {
        return;
    }

    impl* p = static_cast<impl*>(p_);
    hid_close(p->h);
    delete p;
}


bool sdmk2::set_nonblocking_reads() {
    if (!p_) {
        return false;
    }

    impl* p = static_cast<impl*>(p_);
    int result = hid_set_nonblocking(p->h, 1);
    return result == 0;
}


bool sdmk2::set_blocking_reads() {
    if (!p_) {
        return false;
    }

    impl* p = static_cast<impl*>(p_);
    int result = hid_set_nonblocking(p->h, 0);
    return result == 0;
}


std::optional<std::string> sdmk2::get_device_path() {
    if (!p_) {
        return {};
    }

    impl* p = static_cast<impl*>(p_);
    if (!p->info) {
        p->info = hid_get_device_info(p->h);
    }

    if (!p->info || !p->info->path) {
        return {};
    }
    return p->info->path;
}


std::optional<std::string> sdmk2::get_manufacturer() {
    if (!p_) {
        return {};
    }

    impl* p = static_cast<impl*>(p_);
    if (!p->info) {
        p->info = hid_get_device_info(p->h);
    }

    if (!p->info || !p->info->manufacturer_string) {
        return {};
    }
    return wstr_to_utf8(p->info->manufacturer_string);
}


std::optional<std::string> sdmk2::get_product_string() {
    if (!p_) {
        return {};
    }

    impl* p = static_cast<impl*>(p_);
    if (!p->info) {
        p->info = hid_get_device_info(p->h);
    }

    if (!p->info || !p->info->product_string) {
        return {};
    }
    return wstr_to_utf8(p->info->product_string);
}


std::optional<std::string> sdmk2::get_serial_number() {
    if (!p_) {
        return {};
    }

    impl* p = static_cast<impl*>(p_);
    if (!p->info) {
        p->info = hid_get_device_info(p->h);
    }

    if (!p->info || !p->info->serial_number) {
        return {};
    }
    return wstr_to_utf8(p->info->serial_number);
}

std::optional<sdmk2::input_report> sdmk2::read() {
    if (!p_) {
        return {};
    }

    impl* p = static_cast<impl*>(p_);
    std::vector<uint8_t> data {};
    data.resize(impl::max_input_report_sz);
    int res = hid_read(p->h, reinterpret_cast<unsigned char*>(data.data()), data.size());
    if (res == -1 || res == 0) {
        return {};
    }
    data.resize(res);
    return sdmk2::input_report::create(std::move(data));
}


std::optional<sdmk2::firmware_ver> sdmk2::get_firmware_ver_ld() {
    if (!p_) {
        return {};
    }

    impl* p = static_cast<impl*>(p_);

    std::array<uint8_t,32> data {};
    data.fill(0);
    data[0] = static_cast<uint8_t>(impl::get_feature::firmware_ver_ld);

    int get_result = hid_get_feature_report(p->h, data.data(), data.size());
    if (get_result != 32) { // -1 for error but also i expect these messages to always be 32 bytes
        return {};
    }

    sdmk2::firmware_ver result {};
    result.checksum = data[2] + (data[3]<<8) + (data[4]<<16) + (data[5]<<24);
    result.ver = std::string(data.data()+6,data.data()+6+8);
    return result;
}


std::optional<sdmk2::firmware_ver> sdmk2::get_firmware_ver_ap2() {
    if (!p_) {
        return {};
    }

    impl* p = static_cast<impl*>(p_);

    std::array<uint8_t,32> data {};
    data.fill(0);
    data[0] = static_cast<uint8_t>(impl::get_feature::firmware_ver_ap2);

    int get_result = hid_get_feature_report(p->h, data.data(), data.size());
    if (get_result != 32) { // -1 for error but also i expect these messages to always be 32 bytes
        return {};
    }

    sdmk2::firmware_ver result {};
    result.checksum = data[2] + (data[3]<<8) + (data[4]<<16) + (data[5]<<24);
    result.ver = std::string(data.data()+6,data.data()+6+8);
    return result;
}


std::optional<sdmk2::firmware_ver> sdmk2::get_firmware_ver_ap1() {
    if (!p_) {
        return {};
    }

    impl* p = static_cast<impl*>(p_);

    std::array<uint8_t,32> data {};
    data.fill(0);
    data[0] = static_cast<uint8_t>(impl::get_feature::firmware_ver_ap1);

    int get_result = hid_get_feature_report(p->h, data.data(), data.size());
    if (get_result != 32) { // -1 for error but also i expect these messages to always be 32 bytes
        return {};
    }

    sdmk2::firmware_ver result {};
    result.checksum = data[2] + (data[3]<<8) + (data[4]<<16) + (data[5]<<24);
    result.ver = std::string(data.data()+6,data.data()+6+8);
    return result;
}


std::optional<std::string> sdmk2::get_serial_num() {
    if (!p_) {
        return {};
    }

    impl* p = static_cast<impl*>(p_);

    std::array<uint8_t,32> data {};
    data.fill(0);
    data[0] = static_cast<uint8_t>(impl::get_feature::serial_num);

    int get_result = hid_get_feature_report(p->h, data.data(), data.size());
    if (get_result != 32) { // -1 for error but also i expect these messages to always be 32 bytes
        return {};
    }
    uint8_t len = data[1]; // The documentation says 0xC or 0xE
    if (len+2 > data.size()) {  // +2:  First byte is the feature flag, second is the length field
        return {};
    }

    char* pdata = reinterpret_cast<char*>(data.data());
    return std::string(pdata+2,pdata+2+len);
}


std::optional<int32_t> sdmk2::get_sleep_mode_duration() {
    if (!p_) {
        return {};
    }

    impl* p = static_cast<impl*>(p_);

    std::array<uint8_t,32> data {};
    data.fill(0);
    data[0] = static_cast<uint8_t>(impl::get_feature::sleep_mode_duration);

    int get_result = hid_get_feature_report(p->h, data.data(), data.size());
    if (get_result != 32) { // -1 for error but also i expect these messages to always be 32 bytes
        return {};
    }

    uint8_t len = data[1]; // Expect 4 since the payload is an int32
    if (len != 4) {
        return {};
    }

    int32_t duration = data[2] + (data[3]<<8) + (data[4]<<16) + (data[5]<<24);
    return duration;
}


std::optional<sdmk2::info> sdmk2::get_device_info() {
    if (!p_) {
        return {};
    }

    impl* p = static_cast<impl*>(p_);

    std::array<uint8_t,32> data {};
    data.fill(0);
    data[0] = static_cast<uint8_t>(impl::get_feature::unit_info);

    int get_result = hid_get_feature_report(p->h, data.data(), data.size());
    if (get_result != 32) { // -1 for error but also i expect these messages to always be 32 bytes
        return {};
    }

    sdmk2::info result {
        .nrows = data[1],
        .ncols = data[2],
        .button_w = static_cast<uint16_t>(data[3] + (data[4]<<8)),
        .button_h = static_cast<uint16_t>(data[5] + (data[6]<<8)),
        .lcd_w = static_cast<uint16_t>(data[7] + (data[8]<<8)),
        .lcd_h = static_cast<uint16_t>(data[9] + (data[10]<<8)),
        .image_bpp = data[11],
        .image_color_scheme = data[12],
        .num_button_imgs = data[13],
        .num_lcd_imgs = data[14],
        .num_frames_demo = data[15],
    };

    return result;
}


bool sdmk2::show_logo() {
    if (!p_) {
        return {};
    }

    impl* p = static_cast<impl*>(p_);
    std::array<uint8_t,32> data {};
    data.fill(0);
    data[0] = impl::setter_feature_report_id;
    data[1] = static_cast<uint8_t>(impl::set_feature::show_logo);
    int result = hid_send_feature_report(p->h, data.data(), data.size());
    
    return result != -1;
}


bool sdmk2::fill_lcd(sdmk2::color c) {
    if (!p_) {
        return {};
    }

    impl* p = static_cast<impl*>(p_);
    std::array<uint8_t,32> data {};
    data.fill(0);
    data[0] = impl::setter_feature_report_id;
    data[1] = static_cast<uint8_t>(impl::set_feature::fill_lcd);
    data[2] = c.r;
    data[3] = c.g;
    data[4] = c.b;
    int result = hid_send_feature_report(p->h, data.data(), data.size());
    
    return result != -1;
}


bool sdmk2::fill_key(int k, sdmk2::color c) {
    if (!p_) {
        return {};
    }

    if (k<0 || k>14) {
        return false;
    }
    impl* p = static_cast<impl*>(p_);
    std::array<uint8_t,32> data {};
    data.fill(0);
    data[0] = impl::setter_feature_report_id;
    data[1] = static_cast<uint8_t>(impl::set_feature::fill_key);
    data[2] = static_cast<uint8_t>(k);
    data[3] = c.r;
    data[4] = c.g;
    data[5] = c.b;
    int result = hid_send_feature_report(p->h, data.data(), data.size());
    
    return result != -1;
}


bool sdmk2::set_backlight_brightness(int b) {
    if (!p_) {
        return {};
    }

    if (b<0 || b>0x64) {  // 0x64==100
        return false;
    }
    impl* p = static_cast<impl*>(p_);
    std::array<uint8_t,32> data {};
    data.fill(0);
    data[0] = impl::setter_feature_report_id;
    data[1] = static_cast<uint8_t>(impl::set_feature::backlight_brightness);
    data[2] = static_cast<uint8_t>(b);
    int result = hid_send_feature_report(p->h, data.data(), data.size());
    
    return result != -1;
}


bool sdmk2::set_sleep_mode_duration(int32_t seconds) {
    if (!p_) {
        return {};
    }

    if (seconds<0) {
        return false;
    }
    impl* p = static_cast<impl*>(p_);
    std::array<uint8_t,32> data {};
    data.fill(0);
    data[0] = impl::setter_feature_report_id;
    data[1] = static_cast<uint8_t>(impl::set_feature::sleep_mode_duration);
    data[2] = seconds & (0x00'00'00'FFu);
    data[3] = (seconds & (0x00'00'FF'00u))>>8;
    data[4] = (seconds & (0x00'FF'00'00u))>>16;
    data[5] = (seconds & (0xFF'00'00'00u))>>24;
    int result = hid_send_feature_report(p->h, data.data(), data.size());
    
    return result != -1;
}




