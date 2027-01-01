#include "utils.h"
#include <gtest/gtest.h>
#include <fakehidapi/fakehidapi.h>
#include <sdmk2/sdmk2.h>
#include <vector>


TEST(HidWrite, SetBackgroundSendsOnePaddedReport) {
    std::vector<uint8_t> report;
    int writes {};
    hid_device device {};
    fakehidapi::mock mock;
    mock.hid_init = [] { return 0; };
    mock.hid_open = [&device](unsigned short, unsigned short, const wchar_t*) {
        return &device;
    };
    mock.hid_close = [&device](hid_device* dev) {
        EXPECT_EQ(dev, &device);
    };
    mock.hid_write = [&device, &writes, &report](hid_device* dev, const unsigned char* data, size_t length) {
        EXPECT_EQ(dev, &device);
        ++writes;
        report.assign(data, data+length);
        return static_cast<int>(length);
    };

    std::expected<sdmk2,sdmk2::error> sd = sdmk2::open();
    ASSERT_TRUE(sd);
    const std::vector<uint8_t> payload = testutils::gray_screen_jpeg();
    std::expected<sdmk2::full_screen_jpeg,sdmk2::error> image = sdmk2::full_screen_jpeg::create(payload);
    ASSERT_TRUE(image);
    ASSERT_TRUE(sd->set_background(5, *image));

    ASSERT_EQ(writes, 1);
    std::vector<uint8_t> expected {
        0x02, 0x0D, 5, 1,  // Report, command, background index, final chunk
        0, 0,              // Chunk index
        static_cast<uint8_t>(payload.size()), static_cast<uint8_t>(payload.size() >> 8)
    };
    expected.insert(expected.end(), payload.begin(), payload.end());
    expected.resize(1024, 0);
    EXPECT_EQ(report, expected);
}
