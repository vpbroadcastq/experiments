#include <gtest/gtest.h>
#include <fakehidapi/fakehidapi.h>
#include <sdmk2/sdmk2.h>
#include <expected>
#include <filesystem>
#include <functional>
#include <string>
#include <utility>

namespace {

class DeviceStrings : public testing::Test {
protected:
    hid_device device {};
    hid_device_info info {};
    fakehidapi::mock mock;
    hid_device_info* info_result {&info};

    // HIDAPI exposes mutable pointers. Keep their storage alive for the entire test.
    std::string path {"/dev/hidraw7"};
    std::wstring manufacturer {L"Elgato \u00ae"};
    std::wstring product {L"Stream Deck \u2122"};
    std::wstring serial {L"MK2-\u03b1-123"};

    void SetUp() override {
        info.vendor_id = 0x0FD9;
        info.product_id = 0x0080;
        info.path = path.data();
        info.manufacturer_string = manufacturer.data();
        info.product_string = product.data();
        info.serial_number = serial.data();

        mock.hid_init = [] { return 0; };
        mock.hid_open = [this](unsigned short, unsigned short, const wchar_t*) {
            return &device;
        };
        mock.hid_open_path = [this](const char*) { return &device; };
        mock.hid_get_device_info = [this](hid_device* dev) {
            EXPECT_EQ(dev, &device);
            return info_result;
        };
        mock.hid_close = [this](hid_device* dev) {
            EXPECT_EQ(dev, &device);
        };
    }
};


struct GetterCase {
    const char* name;
    std::expected<std::string,sdmk2::error> (sdmk2::*getter)();
    const char* expected;
    void (*clear_field)(hid_device_info&);
};

class DeviceStringGetter : public DeviceStrings, public testing::WithParamInterface<GetterCase> {};


INSTANTIATE_TEST_SUITE_P(Sdmk2, DeviceStringGetter,
    testing::Values(
        GetterCase{"GetDevicePath", &sdmk2::get_device_path, "/dev/hidraw7",
            [](hid_device_info& info) { info.path = nullptr; }},
        GetterCase{"GetManufacturer", &sdmk2::get_manufacturer, "Elgato \xC2\xAE",
            [](hid_device_info& info) { info.manufacturer_string = nullptr; }},
        GetterCase{"GetProductString", &sdmk2::get_product_string, "Stream Deck \xE2\x84\xA2",
            [](hid_device_info& info) { info.product_string = nullptr; }},
        GetterCase{"GetSerialNumber", &sdmk2::get_serial_number, "MK2-\xCE\xB1-123",
            [](hid_device_info& info) { info.serial_number = nullptr; }}
    ),
    [](const testing::TestParamInfo<GetterCase>& param) { return param.param.name; });


TEST_P(DeviceStringGetter, ReturnsRequestedFieldAsUtf8) {
    std::expected<sdmk2,sdmk2::error> sd = sdmk2::open();
    ASSERT_TRUE(sd);
    std::expected<std::string,sdmk2::error> result = std::invoke(GetParam().getter, *sd);
    ASSERT_TRUE(result);
    EXPECT_EQ(*result, GetParam().expected);
}


TEST_P(DeviceStringGetter, ReturnsRequestedFieldAfterOpeningByPath) {
    std::expected<sdmk2,sdmk2::error> sd = sdmk2::open(std::filesystem::path{path});
    ASSERT_TRUE(sd);
    std::expected<std::string,sdmk2::error> result = std::invoke(GetParam().getter, *sd);
    ASSERT_TRUE(result);
    EXPECT_EQ(*result, GetParam().expected);
}


TEST_P(DeviceStringGetter, ReportsMissingFieldWhenOtherFieldsArePresent) {
    GetParam().clear_field(info);
    std::expected<sdmk2,sdmk2::error> sd = sdmk2::open();
    ASSERT_TRUE(sd);
    std::expected<std::string,sdmk2::error> result = std::invoke(GetParam().getter, *sd);
    ASSERT_FALSE(result);
    EXPECT_EQ(result.error().get_category(), sdmk2::error::category::missing_device_info);
}


TEST_P(DeviceStringGetter, AcceptsPresentButEmptyString) {
    path[0] = '\0';
    manufacturer[0] = L'\0';
    product[0] = L'\0';
    serial[0] = L'\0';
    std::expected<sdmk2,sdmk2::error> sd = sdmk2::open();
    ASSERT_TRUE(sd);
    std::expected<std::string,sdmk2::error> result = std::invoke(GetParam().getter, *sd);
    ASSERT_TRUE(result);
    EXPECT_TRUE(result->empty());
}


TEST_P(DeviceStringGetter, ReturnsHidDiagnosticAndRetriesFailedLookup) {
    std::expected<sdmk2,sdmk2::error> sd = sdmk2::open();
    ASSERT_TRUE(sd);
    info_result = nullptr;
    mock.hid_error = [this](hid_device* dev) {
        EXPECT_EQ(dev, &device);
        return L"Device info unavailable";
    };
    std::expected<std::string,sdmk2::error> failed = std::invoke(GetParam().getter, *sd);
    ASSERT_FALSE(failed);
    EXPECT_EQ(failed.error().get_category(), sdmk2::error::category::hid_get_info_error);
    EXPECT_EQ(failed.error().info(), "Device info unavailable");

    info_result = &info;
    std::expected<std::string,sdmk2::error> retry = std::invoke(GetParam().getter, *sd);
    ASSERT_TRUE(retry);
    EXPECT_EQ(*retry, GetParam().expected);
}


TEST_P(DeviceStringGetter, RejectsMovedFromDevice) {
    std::expected<sdmk2,sdmk2::error> sd = sdmk2::open();
    ASSERT_TRUE(sd);
    sdmk2 owner = std::move(*sd);
    std::expected<std::string,sdmk2::error> result = std::invoke(GetParam().getter, *sd);
    ASSERT_FALSE(result);
    EXPECT_EQ(result.error().get_category(), sdmk2::error::category::invalid_sdmk2_object);
}

} // namespace
