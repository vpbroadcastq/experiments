#include "fakehidapi.h"
#include <cstdlib>
#include <iostream>
#include <print>
#include <source_location>

namespace {
fakehidapi::mock* g_active_mock {nullptr};

template<typename Callback>
const Callback& require_callback(Callback fakehidapi::mock::*member,
        std::source_location location = std::source_location::current()) {
    if (!g_active_mock || !(g_active_mock->*member)) {
        std::println(std::cerr, "fakehidapi: unexpected call to {}", location.function_name());
        std::abort();
    }
    return g_active_mock->*member;
}
}


fakehidapi::mock::mock() {
    if (g_active_mock) {
        std::println(std::cerr, "fakehidapi: another mock is already active");
        std::abort();
    }
    g_active_mock = this;
}


fakehidapi::mock::~mock() {
    g_active_mock = nullptr;
}


extern "C" {

int HID_API_CALL hid_init() {
    return require_callback(&fakehidapi::mock::hid_init)();
}

int HID_API_CALL hid_exit() {
    return require_callback(&fakehidapi::mock::hid_exit)();
}

hid_device_info* HID_API_CALL hid_enumerate(unsigned short vendor_id, unsigned short product_id) {
    return require_callback(&fakehidapi::mock::hid_enumerate)(vendor_id, product_id);
}

void HID_API_CALL hid_free_enumeration(hid_device_info* devices) {
    return require_callback(&fakehidapi::mock::hid_free_enumeration)(devices);
}

hid_device* HID_API_CALL hid_open(unsigned short vendor_id, unsigned short product_id, const wchar_t* serial_number) {
    return require_callback(&fakehidapi::mock::hid_open)(vendor_id, product_id, serial_number);
}

hid_device* HID_API_CALL hid_open_path(const char* path) {
    return require_callback(&fakehidapi::mock::hid_open_path)(path);
}

int HID_API_CALL hid_write(hid_device* dev, const unsigned char* data, size_t length) {
    return require_callback(&fakehidapi::mock::hid_write)(dev, data, length);
}

int HID_API_CALL hid_read_timeout(hid_device* dev, unsigned char* data, size_t length, int milliseconds) {
    return require_callback(&fakehidapi::mock::hid_read_timeout)(dev, data, length, milliseconds);
}

int HID_API_CALL hid_read(hid_device* dev, unsigned char* data, size_t length) {
    return require_callback(&fakehidapi::mock::hid_read)(dev, data, length);
}

const wchar_t* HID_API_CALL hid_read_error(hid_device* dev) {
    return require_callback(&fakehidapi::mock::hid_read_error)(dev);
}

int HID_API_CALL hid_set_nonblocking(hid_device* dev, int nonblock) {
    return require_callback(&fakehidapi::mock::hid_set_nonblocking)(dev, nonblock);
}

int HID_API_CALL hid_send_feature_report(hid_device* dev, const unsigned char* data, size_t length) {
    return require_callback(&fakehidapi::mock::hid_send_feature_report)(dev, data, length);
}

int HID_API_CALL hid_get_feature_report(hid_device* dev, unsigned char* data, size_t length) {
    return require_callback(&fakehidapi::mock::hid_get_feature_report)(dev, data, length);
}

int HID_API_CALL hid_send_output_report(hid_device* dev, const unsigned char* data, size_t length) {
    return require_callback(&fakehidapi::mock::hid_send_output_report)(dev, data, length);
}

int HID_API_CALL hid_get_input_report(hid_device* dev, unsigned char* data, size_t length) {
    return require_callback(&fakehidapi::mock::hid_get_input_report)(dev, data, length);
}

void HID_API_CALL hid_close(hid_device* dev) {
    return require_callback(&fakehidapi::mock::hid_close)(dev);
}

int HID_API_CALL hid_get_manufacturer_string(hid_device* dev, wchar_t* data, size_t length) {
    return require_callback(&fakehidapi::mock::hid_get_manufacturer_string)(dev, data, length);
}

int HID_API_CALL hid_get_product_string(hid_device* dev, wchar_t* data, size_t length) {
    return require_callback(&fakehidapi::mock::hid_get_product_string)(dev, data, length);
}

int HID_API_CALL hid_get_serial_number_string(hid_device* dev, wchar_t* data, size_t length) {
    return require_callback(&fakehidapi::mock::hid_get_serial_number_string)(dev, data, length);
}

hid_device_info* HID_API_CALL hid_get_device_info(hid_device* dev) {
    return require_callback(&fakehidapi::mock::hid_get_device_info)(dev);
}

int HID_API_CALL hid_get_indexed_string(hid_device* dev, int index, wchar_t* data, size_t length) {
    return require_callback(&fakehidapi::mock::hid_get_indexed_string)(dev, index, data, length);
}

int HID_API_CALL hid_get_report_descriptor(hid_device* dev, unsigned char* data, size_t length) {
    return require_callback(&fakehidapi::mock::hid_get_report_descriptor)(dev, data, length);
}

const wchar_t* HID_API_CALL hid_error(hid_device* dev) {
    return require_callback(&fakehidapi::mock::hid_error)(dev);
}

const hid_api_version* HID_API_CALL hid_version() {
    return require_callback(&fakehidapi::mock::hid_version)();
}

const char* HID_API_CALL hid_version_str() {
    return require_callback(&fakehidapi::mock::hid_version_str)();
}

} // extern "C"


