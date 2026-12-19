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

    static constexpr uint16_t vendor_id {0x0fd9};
    static constexpr uint16_t product_id {0x0080};
};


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



