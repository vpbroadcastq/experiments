#include <gtest/gtest.h>
#include <fakehidapi/fakehidapi.h>
#include <sdmk2/sdmk2.h>
#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <functional>
#include <source_location>
#include <string>
#include <utility>

namespace {

class GetterFeatureReports : public testing::Test {
protected:
    hid_device device {};
    fakehidapi::mock mock;

    // Byte 0 is the report ID. Byte 1 is the payload length except for unit info,
    // where the first data field immediately follows the report ID.
    std::array<uint8_t,32> report {};  // The data that hid_get_feature_report is going to return
    int num_bytes_returned {32};
    bool fail_transfer {};
    std::expected<sdmk2,sdmk2::error> sd = open_device();

    std::expected<sdmk2,sdmk2::error> open_device() {
        mock.hid_init = [] { return 0; };
        mock.hid_open = [this](unsigned short, unsigned short, const wchar_t*) {
            return &device;
        };
        mock.hid_close = [this](hid_device* dev) {
            EXPECT_EQ(dev, &device);
        };
        mock.hid_get_feature_report = [this](hid_device* dev, unsigned char* data, std::size_t length) {
            EXPECT_EQ(dev, &device);
            if (length < report.size()) {
                ADD_FAILURE() << "Feature report buffer is too small";
                return -1;
            }
            EXPECT_EQ(data[0], report[0]);
            if (fail_transfer) {
                return -1;
            }
            std::copy_n(report.begin(), num_bytes_returned, data);
            return num_bytes_returned;
        };
        mock.hid_error = [this](hid_device* dev) {
            EXPECT_EQ(dev, &device);
            return L"Feature report unavailable";
        };
        return sdmk2::open();
    }

    void SetUp() override {
        ASSERT_TRUE(sd);
    }
};


//
// Firmware versions. Each getter requests a different report ID, but all three
// return a little-endian checksum followed by exactly eight version bytes.
//
struct FirmwareCase {
    const char* name {};
    uint8_t report_id {};
    std::expected<sdmk2::firmware_ver,sdmk2::error> (sdmk2::*getter)();
};

class FirmwareVersion : public GetterFeatureReports, public testing::WithParamInterface<FirmwareCase> {};

INSTANTIATE_TEST_SUITE_P(Sdmk2, FirmwareVersion,
    testing::Values(
        FirmwareCase{"LD", 0x04, &sdmk2::get_firmware_ver_ld},
        FirmwareCase{"AP2", 0x05, &sdmk2::get_firmware_ver_ap2},
        FirmwareCase{"AP1", 0x07, &sdmk2::get_firmware_ver_ap1}
    ),
    [](const testing::TestParamInfo<FirmwareCase>& param) { return param.param.name; });


TEST_P(FirmwareVersion, DecodesChecksumAndVersionWithoutTrailingPadding) {
    report = {GetParam().report_id, 12, 0x78, 0x56, 0x34, 0xF2,
              '1', '.', '2', '3', '.', '4', '5', '6', 0xFF};
    std::expected<sdmk2::firmware_ver,sdmk2::error> result = std::invoke(GetParam().getter, *sd);
    ASSERT_TRUE(result);
    EXPECT_EQ(result->checksum, 0xF2345678u);
    EXPECT_EQ(result->ver, "1.23.456");
}


TEST_P(FirmwareVersion, RejectsIncorrectPayloadLength) {
    for (int length : {0, 11, 13, 255}) {
        SCOPED_TRACE(length);
        report = {GetParam().report_id, static_cast<uint8_t>(length)};
        std::expected<sdmk2::firmware_ver,sdmk2::error> result = std::invoke(GetParam().getter, *sd);
        ASSERT_FALSE(result);
        EXPECT_EQ(result.error().get_category(), sdmk2::error::category::invalid_report_size);
    }
}


//
// Serial numbers. The feature report accepts two specific lengths. The bytes
// after the declared serial number must not become part of the returned string.
//
TEST_F(GetterFeatureReports, ReturnsTwelveByteSerialNumber) {
    report = {0x06, 12, 'A', 'B', '1', '2', '3', '4', '5', '6', '7', '8', '9', '0', 0xFF};
    std::expected<std::string,sdmk2::error> result = sd->get_serial_num();
    ASSERT_TRUE(result);
    EXPECT_EQ(*result, "AB1234567890");
}


TEST_F(GetterFeatureReports, ReturnsFourteenByteSerialNumber) {
    report = {0x06, 14, 'M', 'K', '2', '-', '1', '2', '3', '4', '5', '6', '7', '8', '9', '0', 0xFF};
    std::expected<std::string,sdmk2::error> result = sd->get_serial_num();
    ASSERT_TRUE(result);
    EXPECT_EQ(*result, "MK2-1234567890");
}


TEST_F(GetterFeatureReports, RejectsUnsupportedSerialNumberLengths) {
    for (int length : {0, 11, 13, 15, 255}) {
        SCOPED_TRACE(length);
        report = {0x06, static_cast<uint8_t>(length)};
        std::expected<std::string,sdmk2::error> result = sd->get_serial_num();
        ASSERT_FALSE(result);
        EXPECT_EQ(result.error().get_category(), sdmk2::error::category::invalid_report_size);
    }
}


//
// Sleep duration. The device reports seconds in a four-byte little-endian
// field. A duration of zero is a successful result.
//
TEST_F(GetterFeatureReports, DecodesSleepDurationInSeconds) {
    report = {0x0A, 4, 0x78, 0x56, 0x34, 0x12};
    std::expected<int32_t,sdmk2::error> result = sd->get_sleep_mode_duration();
    ASSERT_TRUE(result);
    EXPECT_EQ(*result, 0x12345678);
}


TEST_F(GetterFeatureReports, AcceptsZeroSleepDuration) {
    report = {0x0A, 4, 0, 0, 0, 0};
    std::expected<int32_t,sdmk2::error> result = sd->get_sleep_mode_duration();
    ASSERT_TRUE(result);
    EXPECT_EQ(*result, 0);
}


TEST_F(GetterFeatureReports, RejectsIncorrectSleepDurationLength) {
    for (int length : {0, 3, 5, 255}) {
        SCOPED_TRACE(length);
        report = {0x0A, static_cast<uint8_t>(length)};
        std::expected<int32_t,sdmk2::error> result = sd->get_sleep_mode_duration();
        ASSERT_FALSE(result);
        EXPECT_EQ(result.error().get_category(), sdmk2::error::category::invalid_report_size);
    }
}


//
// Device information. Report 0x08 starts with the key layout, followed by
// four little-endian dimensions and five single-byte image and demo fields.
//
TEST_F(GetterFeatureReports, DecodesDeviceInfo) {
    report = {
        0x08, 3, 5,              // Report ID, rows, columns
        0x48, 0, 0x48, 0,        // 72 x 72 buttons
        0xE0, 0x01, 0x10, 0x01,  // 480 x 272 LCD
        24, 1,                   // Bits per pixel and color scheme
        15, 2, 9                 // Button images, LCD images and demo frames
    };
    std::expected<sdmk2::info,sdmk2::error> result = sd->get_device_info();
    ASSERT_TRUE(result);
    EXPECT_EQ(result->nrows, 3);
    EXPECT_EQ(result->ncols, 5);
    EXPECT_EQ(result->button_w, 72);
    EXPECT_EQ(result->button_h, 72);
    EXPECT_EQ(result->lcd_w, 480);
    EXPECT_EQ(result->lcd_h, 272);
    EXPECT_EQ(result->image_bpp, 24);
    EXPECT_EQ(result->image_color_scheme, 1);
    EXPECT_EQ(result->num_button_imgs, 15);
    EXPECT_EQ(result->num_lcd_imgs, 2);
    EXPECT_EQ(result->num_frames_demo, 9);
}


TEST_F(GetterFeatureReports, DecodesEachDeviceDimensionIndependently) {
    // Distinct high and low bytes expose swapped dimensions and truncated values
    // that the equal width and height of a real MK.2 button would hide.
    report = {0x08, 3, 5, 0x34, 0x12, 0x78, 0x56, 0xBC, 0x9A, 0xF0, 0xDE};
    std::expected<sdmk2::info,sdmk2::error> result = sd->get_device_info();
    ASSERT_TRUE(result);
    EXPECT_EQ(result->button_w, 0x1234);
    EXPECT_EQ(result->button_h, 0x5678);
    EXPECT_EQ(result->lcd_w, 0x9ABC);
    EXPECT_EQ(result->lcd_h, 0xDEF0);
}


//
// Shared failures. Each getter must distinguish a moved-from device, a failed
// HID transfer and an incomplete transfer.
//
template<typename T>
void expect_error(const std::expected<T,sdmk2::error>& result, sdmk2::error::category category,
                  std::source_location caller = std::source_location::current()) {
    // Point failures at the individual getter call in the test.
    testing::ScopedTrace trace(caller.file_name(), static_cast<int>(caller.line()), "Getter under test");
    ASSERT_FALSE(result);
    EXPECT_EQ(result.error().get_category(), category);
    if (category == sdmk2::error::category::hid_get_feature_report_error) {
        EXPECT_EQ(result.error().info(), "Feature report unavailable");
    }
}


TEST_F(GetterFeatureReports, RejectsMovedFromDevice) {
    sdmk2 owner = std::move(*sd);
    expect_error(sd->get_firmware_ver_ld(), sdmk2::error::category::invalid_sdmk2_object);
    expect_error(sd->get_firmware_ver_ap2(), sdmk2::error::category::invalid_sdmk2_object);
    expect_error(sd->get_firmware_ver_ap1(), sdmk2::error::category::invalid_sdmk2_object);
    expect_error(sd->get_serial_num(), sdmk2::error::category::invalid_sdmk2_object);
    expect_error(sd->get_sleep_mode_duration(), sdmk2::error::category::invalid_sdmk2_object);
    expect_error(sd->get_device_info(), sdmk2::error::category::invalid_sdmk2_object);
}


TEST_F(GetterFeatureReports, ReturnsDeviceDiagnosticWhenTransferFails) {
    fail_transfer = true;
    report[0] = 0x04;
    expect_error(sd->get_firmware_ver_ld(), sdmk2::error::category::hid_get_feature_report_error);
    report[0] = 0x05;
    expect_error(sd->get_firmware_ver_ap2(), sdmk2::error::category::hid_get_feature_report_error);
    report[0] = 0x07;
    expect_error(sd->get_firmware_ver_ap1(), sdmk2::error::category::hid_get_feature_report_error);
    report[0] = 0x06;
    expect_error(sd->get_serial_num(), sdmk2::error::category::hid_get_feature_report_error);
    report[0] = 0x0A;
    expect_error(sd->get_sleep_mode_duration(), sdmk2::error::category::hid_get_feature_report_error);
    report[0] = 0x08;
    expect_error(sd->get_device_info(), sdmk2::error::category::hid_get_feature_report_error);
}


TEST_F(GetterFeatureReports, RejectsEmptyAndShortTransfers) {
    // A 31-byte transfer contains the entire payload but is missing a padding byte.
    for (int num_bytes : {0, 31}) {
        SCOPED_TRACE(num_bytes);
        num_bytes_returned = num_bytes;
        report = {0x04, 12};
        expect_error(sd->get_firmware_ver_ld(), sdmk2::error::category::invalid_report_size);
        report = {0x05, 12};
        expect_error(sd->get_firmware_ver_ap2(), sdmk2::error::category::invalid_report_size);
        report = {0x07, 12};
        expect_error(sd->get_firmware_ver_ap1(), sdmk2::error::category::invalid_report_size);
        report = {0x06, 12};
        expect_error(sd->get_serial_num(), sdmk2::error::category::invalid_report_size);
        report = {0x0A, 4};
        expect_error(sd->get_sleep_mode_duration(), sdmk2::error::category::invalid_report_size);
        report = {0x08, 3, 5, 0x48, 0, 0x48, 0, 0xE0, 0x01, 0x10, 0x01, 24, 1, 15, 2, 9};
        expect_error(sd->get_device_info(), sdmk2::error::category::invalid_report_size);
    }
}

} // namespace
