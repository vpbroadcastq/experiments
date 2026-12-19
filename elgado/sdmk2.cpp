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

    static bool input_report_is_valid(std::span<const uint8_t> s);

    static constexpr int max_input_report_sz {512}; // So says trhe Elgado documentation
    static constexpr uint16_t vendor_id {0x0fd9};
    static constexpr uint16_t product_id {0x0080};
};

bool impl::input_report_is_valid(std::span<const uint8_t> s) {
    if (s.size() < 4) {
        return false;
    }
    uint16_t payload_len = s[2] + ((s[3])<<8);  // uint16 LE
    if (s.size()-4 < payload_len) {
        return false;
    }
    
    //input_report result {};
    //result.report = std::span<const uint8_t>(data.data(),data.data()+payload_len+4);
    return true;
}

//
// sdmk2::input_report
//
uint8_t sdmk2::input_report::report_id() const {
    return data[0];
}

uint8_t sdmk2::input_report::command_id() const {
    return data[1];
}

std::span<const uint8_t> sdmk2::input_report::payload() {
    uint16_t len = data[2] + ((data[3])<<8);
    return std::span<const uint8_t>(data.data()+4, len);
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
        [[maybe_unused]] int exit_result = hid_exit();
        return {};
    }

    // TODO:  This should not be here
    [[maybe_unused]] int result_blkng = hid_set_nonblocking(h, 1);

    sdmk2 result{};
    result.p_ = new impl {.h=h};
    return std::move(result);
}


sdmk2::sdmk2() = default;


sdmk2::sdmk2(sdmk2&& rhs) {
    p_ = rhs.p_;
    rhs.p_ = nullptr;
}


// TODO:  self-move protection
sdmk2& sdmk2::operator=(sdmk2&& rhs) {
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


std::string sdmk2::get_device_path() {
    impl* p = static_cast<impl*>(p_);
    if (!p->info) {
        p->info = hid_get_device_info(p->h);
    }

    return p->info->path;
}


std::string sdmk2::get_manufacturer() {
    impl* p = static_cast<impl*>(p_);
    if (!p->info) {
        p->info = hid_get_device_info(p->h);
    }

    return wstr_to_utf8(p->info->manufacturer_string);
}


std::string sdmk2::get_product_string() {
    impl* p = static_cast<impl*>(p_);
    if (!p->info) {
        p->info = hid_get_device_info(p->h);
    }

    return wstr_to_utf8(p->info->product_string);
}


std::string sdmk2::get_serial_number() {
    impl* p = static_cast<impl*>(p_);
    if (!p->info) {
        p->info = hid_get_device_info(p->h);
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
    if (res == -1 | res == 0) {
        return {};
    }
    data.resize(res);
    if (!impl::input_report_is_valid(data)) {
        return {};
    }

    sdmk2::input_report result {};
    result.data = std::move(data);
    return result;
}



