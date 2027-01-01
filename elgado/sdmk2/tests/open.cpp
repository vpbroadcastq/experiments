#include <gtest/gtest.h>
#include <fakehidapi/fakehidapi.h>
#include <sdmk2/sdmk2.h>
#include <expected>
#include <filesystem>

namespace {

class Open : public testing::Test {
protected:
    hid_device device {};
    hid_device_info info {};
    fakehidapi::mock mock;
    const std::filesystem::path path {"/dev/hidraw7"};

    int init_result {};
    hid_device* open_result {&device};
    hid_device_info* info_result {&info};
    const wchar_t* error_message {nullptr}; // The mock hid_error() will return this

    int num_init_calls {};
    int num_open_calls {};
    int num_open_path_calls {};
    int num_info_calls {};
    int num_close_calls {};

    void SetUp() override {
        info.vendor_id = 0x0FD9;
        info.product_id = 0x0080;
        mock.hid_init = [this] {
            ++num_init_calls;
            return init_result;
        };
        mock.hid_open = [this](unsigned short vendor, unsigned short product, const wchar_t* serial) {
            ++num_open_calls;
            EXPECT_EQ(num_init_calls, 1);
            EXPECT_EQ(vendor, 0x0FD9);
            EXPECT_EQ(product, 0x0080);
            EXPECT_EQ(serial, nullptr);
            return open_result;
        };
        mock.hid_open_path = [this](const char* requested_path) {
            ++num_open_path_calls;
            EXPECT_EQ(num_init_calls, 1);
            EXPECT_STREQ(requested_path, path.string().c_str());
            return open_result;
        };
        mock.hid_get_device_info = [this](hid_device* dev) {
            ++num_info_calls;
            EXPECT_EQ(dev, &device);
            return info_result;
        };
        mock.hid_error = [this](hid_device* dev) {
            // Only a failed device info lookup has an open handle for diagnostics.
            if (num_info_calls > 0) {
                EXPECT_EQ(dev, &device);
            } else {
                EXPECT_EQ(dev, nullptr);
            }
            EXPECT_EQ(num_close_calls, 0);
            return error_message;
        };
        mock.hid_close = [this](hid_device* dev) {
            EXPECT_EQ(dev, &device);
            ++num_close_calls;
        };
    }
};


TEST_F(Open, OpensMk2ByVendorAndProductUntilDestroyed) {
    {
        std::expected<sdmk2,sdmk2::error> sd = sdmk2::open();
        ASSERT_TRUE(sd);
        EXPECT_EQ(num_open_calls, 1);
        EXPECT_EQ(num_open_path_calls, 0);
        EXPECT_EQ(num_close_calls, 0);
    }
    EXPECT_EQ(num_close_calls, 1);
}


TEST_F(Open, OpensMatchingDeviceAtRequestedPathUntilDestroyed) {
    {
        std::expected<sdmk2,sdmk2::error> sd = sdmk2::open(path);
        ASSERT_TRUE(sd);
        EXPECT_EQ(num_open_path_calls, 1);
        EXPECT_EQ(num_open_calls, 0);
        EXPECT_EQ(num_info_calls, 1);
        EXPECT_EQ(num_close_calls, 0);
    }
    EXPECT_EQ(num_close_calls, 1);
}


TEST_F(Open, InitializationFailureStopsDeviceSearch) {
    init_result = -1;
    error_message = L"Initialization failed";
    std::expected<sdmk2,sdmk2::error> sd = sdmk2::open();
    ASSERT_FALSE(sd);
    EXPECT_EQ(sd.error().get_category(), sdmk2::error::category::hid_init_error);
    EXPECT_EQ(sd.error().info(), "Initialization failed");
    EXPECT_EQ(num_init_calls, 1);
    EXPECT_EQ(num_open_calls, 0);
    EXPECT_EQ(num_open_path_calls, 0);
    EXPECT_EQ(num_close_calls, 0);
}


TEST_F(Open, InitializationFailureStopsPathOpen) {
    init_result = -1;
    error_message = L"Initialization failed";
    std::expected<sdmk2,sdmk2::error> sd = sdmk2::open(path);
    ASSERT_FALSE(sd);
    EXPECT_EQ(sd.error().get_category(), sdmk2::error::category::hid_init_error);
    EXPECT_EQ(sd.error().info(), "Initialization failed");
    EXPECT_EQ(num_init_calls, 1);
    EXPECT_EQ(num_open_calls, 0);
    EXPECT_EQ(num_open_path_calls, 0);
    EXPECT_EQ(num_close_calls, 0);
}


TEST_F(Open, ReportsMissingDeviceWithoutClosingANullHandle) {
    open_result = nullptr;
    error_message = L"No matching device";
    std::expected<sdmk2,sdmk2::error> sd = sdmk2::open();
    ASSERT_FALSE(sd);
    EXPECT_EQ(sd.error().get_category(), sdmk2::error::category::hid_open_error);
    EXPECT_EQ(sd.error().info(), "No matching device");
    EXPECT_EQ(num_open_calls, 1);
    EXPECT_EQ(num_info_calls, 0);
    EXPECT_EQ(num_close_calls, 0);
}


TEST_F(Open, FailedPathOpenDoesNotFallBackToAnotherDevice) {
    open_result = nullptr;
    error_message = L"Access denied";
    std::expected<sdmk2,sdmk2::error> sd = sdmk2::open(path);
    ASSERT_FALSE(sd);
    EXPECT_EQ(sd.error().get_category(), sdmk2::error::category::hid_open_error);
    EXPECT_EQ(sd.error().info(), "Access denied");
    EXPECT_EQ(num_open_path_calls, 1);
    EXPECT_EQ(num_open_calls, 0);
    EXPECT_EQ(num_info_calls, 0);
    EXPECT_EQ(num_close_calls, 0);
}


TEST_F(Open, PreservesErrorCategoryWhenHidProvidesNoMessage) {
    open_result = nullptr;
    error_message = nullptr;
    std::expected<sdmk2,sdmk2::error> sd = sdmk2::open();
    ASSERT_FALSE(sd);
    EXPECT_EQ(sd.error().get_category(), sdmk2::error::category::hid_open_error);
    EXPECT_TRUE(sd.error().info().empty());
    EXPECT_EQ(num_close_calls, 0);
}


TEST_F(Open, PathInfoFailureReturnsDeviceDiagnosticAndClosesHandle) {
    info_result = nullptr;
    error_message = L"Device disconnected";
    std::expected<sdmk2,sdmk2::error> sd = sdmk2::open(path);
    ASSERT_FALSE(sd);
    EXPECT_EQ(sd.error().get_category(), sdmk2::error::category::hid_get_info_error);
    EXPECT_EQ(sd.error().info(), "Device disconnected");
    EXPECT_EQ(num_close_calls, 1);
}


TEST_F(Open, RejectsPathWithWrongVendorAndClosesHandle) {
    info.vendor_id = 0xFFFF;
    std::expected<sdmk2,sdmk2::error> sd = sdmk2::open(path);
    ASSERT_FALSE(sd);
    EXPECT_EQ(sd.error().get_category(), sdmk2::error::category::wrong_device_type);
    EXPECT_EQ(num_close_calls, 1);
}


TEST_F(Open, RejectsPathWithWrongProductAndClosesHandle) {
    info.product_id = 0xFFFF;
    std::expected<sdmk2,sdmk2::error> sd = sdmk2::open(path);
    ASSERT_FALSE(sd);
    EXPECT_EQ(sd.error().get_category(), sdmk2::error::category::wrong_device_type);
    EXPECT_EQ(num_close_calls, 1);
}

} // namespace
