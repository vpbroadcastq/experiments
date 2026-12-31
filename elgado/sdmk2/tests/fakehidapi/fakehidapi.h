#pragma once
#include <functional>
#include <hidapi/hidapi.h>

// Complete HIDAPI's opaque type so tests can create their own device handles.
struct hid_device_ {};

namespace fakehidapi {

// Create one instance per test method.  Tests must run serially on the same thread.
class mock {
public:
    mock();
    ~mock();
    mock(const mock&) = delete;
    mock& operator=(const mock&) = delete;
    mock(mock&&) = delete;
    mock& operator=(mock&&) = delete;

    std::function<decltype(::hid_init)> hid_init;
    std::function<decltype(::hid_exit)> hid_exit;
    std::function<decltype(::hid_enumerate)> hid_enumerate;
    std::function<decltype(::hid_free_enumeration)> hid_free_enumeration;
    std::function<decltype(::hid_open)> hid_open;
    std::function<decltype(::hid_open_path)> hid_open_path;
    std::function<decltype(::hid_write)> hid_write;
    std::function<decltype(::hid_read_timeout)> hid_read_timeout;
    std::function<decltype(::hid_read)> hid_read;
    std::function<decltype(::hid_read_error)> hid_read_error;
    std::function<decltype(::hid_set_nonblocking)> hid_set_nonblocking;
    std::function<decltype(::hid_send_feature_report)> hid_send_feature_report;
    std::function<decltype(::hid_get_feature_report)> hid_get_feature_report;
    std::function<decltype(::hid_send_output_report)> hid_send_output_report;
    std::function<decltype(::hid_get_input_report)> hid_get_input_report;
    std::function<decltype(::hid_close)> hid_close;
    std::function<decltype(::hid_get_manufacturer_string)> hid_get_manufacturer_string;
    std::function<decltype(::hid_get_product_string)> hid_get_product_string;
    std::function<decltype(::hid_get_serial_number_string)> hid_get_serial_number_string;
    std::function<decltype(::hid_get_device_info)> hid_get_device_info;
    std::function<decltype(::hid_get_indexed_string)> hid_get_indexed_string;
    std::function<decltype(::hid_get_report_descriptor)> hid_get_report_descriptor;
    std::function<decltype(::hid_error)> hid_error;
    std::function<decltype(::hid_version)> hid_version;
    std::function<decltype(::hid_version_str)> hid_version_str;
};

} // namespace fakehidapi


