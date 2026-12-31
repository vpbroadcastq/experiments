#include <hidapi/hidapi.h>

extern "C" {

int HID_API_CALL hid_init() {
    return 0;
}

int HID_API_CALL hid_exit() {
    return 0;
}

hid_device_info* HID_API_CALL hid_enumerate(unsigned short, unsigned short) {
    return nullptr;
}

void HID_API_CALL hid_free_enumeration(hid_device_info*) {}

hid_device* HID_API_CALL hid_open(unsigned short, unsigned short, const wchar_t*) {
    return nullptr;
}

hid_device* HID_API_CALL hid_open_path(const char*) {
    return nullptr;
}

int HID_API_CALL hid_write(hid_device*, const unsigned char*, size_t) {
    return 0;
}

int HID_API_CALL hid_read_timeout(hid_device*, unsigned char*, size_t, int) {
    return 0;
}

int HID_API_CALL hid_read(hid_device*, unsigned char*, size_t) {
    return 0;
}

const wchar_t* HID_API_CALL hid_read_error(hid_device*) {
    return nullptr;
}

int HID_API_CALL hid_set_nonblocking(hid_device*, int) {
    return 0;
}

int HID_API_CALL hid_send_feature_report(hid_device*, const unsigned char*, size_t) {
    return 0;
}

int HID_API_CALL hid_get_feature_report(hid_device*, unsigned char*, size_t) {
    return 0;
}

int HID_API_CALL hid_send_output_report(hid_device*, const unsigned char*, size_t) {
    return 0;
}

int HID_API_CALL hid_get_input_report(hid_device*, unsigned char*, size_t) {
    return 0;
}

void HID_API_CALL hid_close(hid_device*) {}

int HID_API_CALL hid_get_manufacturer_string(hid_device*, wchar_t*, size_t) {
    return 0;
}

int HID_API_CALL hid_get_product_string(hid_device*, wchar_t*, size_t) {
    return 0;
}

int HID_API_CALL hid_get_serial_number_string(hid_device*, wchar_t*, size_t) {
    return 0;
}

hid_device_info* HID_API_CALL hid_get_device_info(hid_device*) {
    return nullptr;
}

int HID_API_CALL hid_get_indexed_string(hid_device*, int, wchar_t*, size_t) {
    return 0;
}

int HID_API_CALL hid_get_report_descriptor(hid_device*, unsigned char*, size_t) {
    return 0;
}

const wchar_t* HID_API_CALL hid_error(hid_device*) {
    return nullptr;
}

const hid_api_version* HID_API_CALL hid_version() {
    return nullptr;
}

const char* HID_API_CALL hid_version_str() {
    return nullptr;
}

} // extern "C"
