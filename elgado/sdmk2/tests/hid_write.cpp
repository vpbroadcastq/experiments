#include <gtest/gtest.h>
#include <fakehidapi/fakehidapi.h>
#include <sdmk2/sdmk2.h>
#include <array>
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
    // Only the transport is under test, so use a short payload.
    std::array<uint8_t,3> payload {0x11, 0x22, 0x33};
    ASSERT_TRUE(sd->set_background(5, payload));

    ASSERT_EQ(writes, 1);
    std::vector<uint8_t> expected {
        0x02, 0x0D, 5, 1,  // Report, command, background index, final chunk
        0, 0, 3, 0,        // Chunk index and size, little-endian
        0x11, 0x22, 0x33
    };
    expected.resize(1024, 0);
    EXPECT_EQ(report, expected);
}
