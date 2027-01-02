#include <gtest/gtest.h>
#include <fakehidapi/fakehidapi.h>
#include <sdmk2/sdmk2.h>
#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <limits>
#include <utility>

namespace {

class SetterFeatureReports : public testing::Test {
protected:
    hid_device device {};
    fakehidapi::mock mock;
    std::array<uint8_t,32> report {};
    bool send_feature_report_was_called {false};
    int send_result {32}; // Number of bytes accepted by HIDAPI, or -1 on failure.
    std::expected<sdmk2,sdmk2::error> sd = open_device();

    std::expected<sdmk2,sdmk2::error> open_device() {
        mock.hid_init = [] { return 0; };
        mock.hid_open = [this](unsigned short, unsigned short, const wchar_t*) {
            return &device;
        };
        mock.hid_close = [this](hid_device* dev) {
            EXPECT_EQ(dev, &device);
        };
        mock.hid_send_feature_report = [this](hid_device* dev, const unsigned char* data, std::size_t length) {
            EXPECT_EQ(dev, &device);
            send_feature_report_was_called = true;
            if (length != report.size()) {
                ADD_FAILURE() << "Expected a 32-byte feature report, got " << length << " bytes";
                return -1;
            }
            std::copy_n(data, length, report.begin());
            return send_result;
        };
        mock.hid_error = [this](hid_device* dev) {
            EXPECT_EQ(dev, &device);
            return L"Device disconnected";
        };
        return sdmk2::open();
    }

    void SetUp() override {
        ASSERT_TRUE(sd);
    }
};


//
// Each setter sends report ID 0x03 followed by its command and arguments.
// The remaining elements of each 32-byte expected report are zero-initialized.
//
struct SetterCase {
    const char* name {};
    std::expected<void,sdmk2::error> (*invoke)(sdmk2&);
    std::array<uint8_t,32> expected {};
};

class FeatureSetter : public SetterFeatureReports, public testing::WithParamInterface<SetterCase> {};

INSTANTIATE_TEST_SUITE_P(Sdmk2, FeatureSetter,
    testing::Values(
        SetterCase{"ShowLogo",
            [](sdmk2& sd) { return sd.show_logo(); },
            {0x03, 0x02}},
        SetterCase{"FillLcd",
            [](sdmk2& sd) { return sd.fill_lcd({0x12, 0x80, 0xFF}); },
            {0x03, 0x05, 0x12, 0x80, 0xFF}},
        SetterCase{"FillKey",
            [](sdmk2& sd) { return sd.fill_key(7, {0xFF, 0x00, 0x81}); },
            {0x03, 0x06, 7, 0xFF, 0x00, 0x81}},
        SetterCase{"SetBacklightBrightness",
            [](sdmk2& sd) { return sd.set_backlight_brightness(47); },
            {0x03, 0x08, 47}},
        SetterCase{"SetSleepModeDuration",
            [](sdmk2& sd) { return sd.set_sleep_mode_duration(0x12345678); },
            {0x03, 0x0D, 0x78, 0x56, 0x34, 0x12}}
    ),
    [](const testing::TestParamInfo<SetterCase>& param) { return param.param.name; });


TEST_P(FeatureSetter, SendsCompleteZeroPaddedReport) {
    ASSERT_TRUE(GetParam().invoke(*sd));
    ASSERT_TRUE(send_feature_report_was_called);
    EXPECT_EQ(report, GetParam().expected);
}


//
// Shared failure behavior. A moved-from device cannot send a command.
// HID failures carry a diagnostic, while incomplete transfers have a distinct category.
//
TEST_P(FeatureSetter, RejectsMovedFromDeviceWithoutSending) {
    sdmk2 owner = std::move(*sd);
    std::expected<void,sdmk2::error> result = GetParam().invoke(*sd);
    ASSERT_FALSE(result);
    EXPECT_EQ(result.error().get_category(), sdmk2::error::category::invalid_sdmk2_object);
    EXPECT_FALSE(send_feature_report_was_called);
}


TEST_P(FeatureSetter, ReturnsDeviceDiagnosticWhenTransferFails) {
    send_result = -1;
    std::expected<void,sdmk2::error> result = GetParam().invoke(*sd);
    ASSERT_FALSE(result);
    EXPECT_EQ(result.error().get_category(), sdmk2::error::category::hid_send_feature_report_error);
    EXPECT_EQ(result.error().info(), "Device disconnected");
    EXPECT_TRUE(send_feature_report_was_called);
}


TEST_P(FeatureSetter, RejectsEmptyTransfer) {
    send_result = 0;
    std::expected<void,sdmk2::error> result = GetParam().invoke(*sd);
    ASSERT_FALSE(result);
    EXPECT_EQ(result.error().get_category(), sdmk2::error::category::invalid_report_size);
    EXPECT_TRUE(send_feature_report_was_called);
}


TEST_P(FeatureSetter, RejectsShortTransfer) {
    // Even if only the last padding byte is missing, the transfer is incomplete.
    send_result = 31;
    std::expected<void,sdmk2::error> result = GetParam().invoke(*sd);
    ASSERT_FALSE(result);
    EXPECT_EQ(result.error().get_category(), sdmk2::error::category::invalid_report_size);
    EXPECT_TRUE(send_feature_report_was_called);
}


//
// Valid boundaries. Each endpoint gets a fresh device and must produce
// a report with the requested value.
//
class SetterBoundary : public SetterFeatureReports, public testing::WithParamInterface<SetterCase> {};

INSTANTIATE_TEST_SUITE_P(Sdmk2, SetterBoundary,
    testing::Values(
        SetterCase{"FirstKey",
            [](sdmk2& sd) { return sd.fill_key(0, {0, 0, 0}); },
            {0x03, 0x06, 0, 0, 0, 0}},
        SetterCase{"LastKey",
            [](sdmk2& sd) { return sd.fill_key(14, {255, 255, 255}); },
            {0x03, 0x06, 14, 255, 255, 255}},
        SetterCase{"ZeroBrightness",
            [](sdmk2& sd) { return sd.set_backlight_brightness(0); },
            {0x03, 0x08, 0}},
        SetterCase{"FullBrightness",
            [](sdmk2& sd) { return sd.set_backlight_brightness(100); },
            {0x03, 0x08, 100}},
        SetterCase{"ZeroSleepDuration",
            [](sdmk2& sd) { return sd.set_sleep_mode_duration(0); },
            {0x03, 0x0D, 0, 0, 0, 0}},
        SetterCase{"MaximumSleepDuration",
            [](sdmk2& sd) { return sd.set_sleep_mode_duration(std::numeric_limits<int32_t>::max()); },
            {0x03, 0x0D, 0xFF, 0xFF, 0xFF, 0x7F}}
    ),
    [](const testing::TestParamInfo<SetterCase>& param) { return param.param.name; });


TEST_P(SetterBoundary, SendsCompleteZeroPaddedReport) {
    ASSERT_TRUE(GetParam().invoke(*sd));
    ASSERT_TRUE(send_feature_report_was_called);
    EXPECT_EQ(report, GetParam().expected);
}


//
// Invalid arguments must produce no report. Include 256 for the single-byte
// fields because narrowing it before validation would turn it into a valid zero.
//
class InvalidKeyIndex : public SetterFeatureReports, public testing::WithParamInterface<int> {};

INSTANTIATE_TEST_SUITE_P(Sdmk2, InvalidKeyIndex, testing::Values(-1, 15, 256));

TEST_P(InvalidKeyIndex, FillKeyRejectsIndexWithoutSending) {
    std::expected<void,sdmk2::error> result = sd->fill_key(GetParam(), {1, 2, 3});
    ASSERT_FALSE(result);
    EXPECT_EQ(result.error().get_category(), sdmk2::error::category::invalid_key_index);
    EXPECT_FALSE(send_feature_report_was_called);
}


class InvalidBrightness : public SetterFeatureReports, public testing::WithParamInterface<int> {};

INSTANTIATE_TEST_SUITE_P(Sdmk2, InvalidBrightness, testing::Values(-1, 101, 256));

TEST_P(InvalidBrightness, RejectsBrightnessWithoutSending) {
    std::expected<void,sdmk2::error> result = sd->set_backlight_brightness(GetParam());
    ASSERT_FALSE(result);
    EXPECT_EQ(result.error().get_category(), sdmk2::error::category::invalid_brightness);
    EXPECT_FALSE(send_feature_report_was_called);
}


class InvalidSleepDuration : public SetterFeatureReports, public testing::WithParamInterface<int32_t> {};

INSTANTIATE_TEST_SUITE_P(Sdmk2, InvalidSleepDuration,
    testing::Values(int32_t{-1}, std::numeric_limits<int32_t>::min()));

TEST_P(InvalidSleepDuration, RejectsNegativeDurationWithoutSending) {
    std::expected<void,sdmk2::error> result = sd->set_sleep_mode_duration(GetParam());
    ASSERT_FALSE(result);
    EXPECT_EQ(result.error().get_category(), sdmk2::error::category::invalid_sleep_duration);
    EXPECT_FALSE(send_feature_report_was_called);
}

} // namespace


