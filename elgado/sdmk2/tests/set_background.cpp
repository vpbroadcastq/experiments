#include "utils.h"
#include <gtest/gtest.h>
#include <fakehidapi/fakehidapi.h>
#include <sdmk2/sdmk2.h>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <utility>
#include <vector>

namespace {

class SetBackground : public testing::Test {
protected:
    hid_device device {};
    fakehidapi::mock mock;

    // For large data, expect sdmk2 will call hid_write multiple times on 1024 byte chunks of the data.
    // These are the chunks.
    std::vector<std::vector<uint8_t>> reports;

    // Specifies which call to hid_write() (ie, which chunk number) should simulate a failure.
    // - 0 => All writes succeed (default).
    // - 1 => The first write fails.
    // - 2 => The second write fails
    std::size_t fail_on_write {};

    // The value returned by hid_write when fail_on_write indicates that a failure should occur
    int write_result {-1};
    std::expected<sdmk2,sdmk2::error> sd = open_device();
    const std::vector<uint8_t> payload = testutils::gray_screen_jpeg();
    const std::expected<sdmk2::full_screen_jpeg,sdmk2::error> image = sdmk2::full_screen_jpeg::create(payload);

    std::expected<sdmk2,sdmk2::error> open_device() {
        mock.hid_init = [] { return 0; };
        mock.hid_open = [this](unsigned short, unsigned short, const wchar_t*) {
            return &device;
        };
        mock.hid_close = [this](hid_device* dev) {
            EXPECT_EQ(dev, &device);
        };
        mock.hid_write = [this](hid_device* dev, const unsigned char* data, std::size_t length) {
            EXPECT_EQ(dev, &device);
            reports.emplace_back(data, data+length);
            if (reports.size() == fail_on_write) {
                return write_result;
            }
            return static_cast<int>(length);
        };
        return sdmk2::open();
    }

    void SetUp() override {
        ASSERT_TRUE(sd);
        ASSERT_TRUE(image);
    }
};


TEST_F(SetBackground, SendsOnePaddedReport) {
    ASSERT_TRUE(sd->set_background(5, *image));
    ASSERT_EQ(reports.size(), 1u);
    std::vector<uint8_t> expected {
        0x02, 0x0D, 5, 1,  // Report, command, background index, final chunk
        0, 0,              // Chunk index
        static_cast<uint8_t>(payload.size()), static_cast<uint8_t>(payload.size() >> 8)
    };
    expected.insert(expected.end(), payload.begin(), payload.end());
    // testutils::gray_screen_jpeg() produces fewer than 1016 bytes, so the JPEG
    // and 8-byte header leave room to zero-pad the report to 1024 bytes.
    ASSERT_LT(expected.size(), 1024u);
    const std::size_t padding = 1024 - expected.size();
    expected.insert(expected.end(), padding, 0);
    EXPECT_EQ(reports.front(), expected);
}


TEST_F(SetBackground, AcceptsFirstAndLastBackgroundIndices) {
    ASSERT_TRUE(sd->set_background(0, *image));
    ASSERT_TRUE(sd->set_background(255, *image));
    ASSERT_EQ(reports.size(), 2u);
    ASSERT_EQ(reports[0].size(), 1024u);
    ASSERT_EQ(reports[1].size(), 1024u);
    EXPECT_EQ(reports[0][2], 0);
    EXPECT_EQ(reports[1][2], 255);
}


TEST_F(SetBackground, RejectsOutOfRangeIndicesWithoutWriting) {
    for (int index : {-1, 256}) {
        SCOPED_TRACE(index);
        std::expected<void,sdmk2::error> result = sd->set_background(index, *image);
        ASSERT_FALSE(result);
        EXPECT_EQ(result.error().get_category(), sdmk2::error::category::invalid_background_index);
    }
    EXPECT_TRUE(reports.empty());
}


TEST_F(SetBackground, RejectsMovedFromDeviceWithoutWriting) {
    sdmk2 owner = std::move(*sd);
    std::expected<void,sdmk2::error> result = sd->set_background(5, *image);
    ASSERT_FALSE(result);
    EXPECT_EQ(result.error().get_category(), sdmk2::error::category::invalid_sdmk2_object);
    EXPECT_TRUE(reports.empty());
    EXPECT_TRUE(owner.set_background(5, *image));
}


TEST_F(SetBackground, RejectsImageExceedingChunkIndexRangeWithoutWriting) {
    // The report has a 16-bit chunk index and 1016 bytes of payload.
    constexpr std::size_t max_bytes = 65536u * 1016u;
    std::expected<sdmk2::full_screen_jpeg,sdmk2::error> oversized =
        sdmk2::full_screen_jpeg::create(testutils::gray_screen_jpeg(max_bytes + 1));
    ASSERT_TRUE(oversized);
    std::expected<void,sdmk2::error> result = sd->set_background(5, *oversized);
    ASSERT_FALSE(result);
    EXPECT_EQ(result.error().get_category(), sdmk2::error::category::invalid_image_size);
    EXPECT_TRUE(reports.empty());
}


TEST_F(SetBackground, MarksAnExactlyFullReportAsFinal) {
    std::expected<sdmk2::full_screen_jpeg,sdmk2::error> exact =
        sdmk2::full_screen_jpeg::create(testutils::gray_screen_jpeg(1016));
    ASSERT_TRUE(exact);
    ASSERT_TRUE(sd->set_background(5, *exact));
    ASSERT_EQ(reports.size(), 1u);
    ASSERT_EQ(reports[0].size(), 1024u);
    EXPECT_EQ(reports[0][3], 1);
    EXPECT_EQ(reports[0][6], 0xF8);
    EXPECT_EQ(reports[0][7], 0x03);
}


TEST_F(SetBackground, SplitsAtPayloadBoundaryAndPadsOnlyTheFinalReport) {
    const std::vector<uint8_t> bytes = testutils::gray_screen_jpeg(1017);
    std::expected<sdmk2::full_screen_jpeg,sdmk2::error> split = sdmk2::full_screen_jpeg::create(bytes);
    ASSERT_TRUE(split);
    ASSERT_TRUE(sd->set_background(7, *split));
    ASSERT_EQ(reports.size(), 2u);
    std::vector<uint8_t> first {0x02, 0x0D, 7, 0, 0, 0, 0xF8, 0x03};
    first.insert(first.end(), bytes.begin(), bytes.begin()+1016);
    // The first report holds 1016 of the 1017 JPEG bytes. The last report
    // contains the 8-byte header and one JPEG byte, so zero-pad the rest.
    std::vector<uint8_t> last {0x02, 0x0D, 7, 1, 1, 0, 1, 0, bytes.back()};
    ASSERT_EQ(last.size(), 9u);
    const std::size_t padding = 1024 - last.size();
    last.insert(last.end(), padding, 0);
    EXPECT_EQ(reports[0], first);
    EXPECT_EQ(reports[1], last);
}


TEST_F(SetBackground, RejectsShortWriteAndStopsUpload) {
    std::expected<sdmk2::full_screen_jpeg,sdmk2::error> split
        = sdmk2::full_screen_jpeg::create(testutils::gray_screen_jpeg(1017));
    ASSERT_TRUE(split);
    fail_on_write = 1;
    write_result = 1023;
    std::expected<void,sdmk2::error> result = sd->set_background(5, *split);
    ASSERT_FALSE(result);
    EXPECT_EQ(result.error().get_category(), sdmk2::error::category::invalid_report_size);
    EXPECT_EQ(reports.size(), 1u);
}


TEST_F(SetBackground, ReturnsDeviceErrorAndStopsAfterFailedSecondChunk) {
    std::expected<sdmk2::full_screen_jpeg,sdmk2::error> three_chunks =
        sdmk2::full_screen_jpeg::create(testutils::gray_screen_jpeg(2033));
    ASSERT_TRUE(three_chunks);
    fail_on_write = 2;
    mock.hid_error = [this](hid_device* dev) {
        EXPECT_EQ(dev, &device);
        return L"Device disconnected";
    };
    std::expected<void,sdmk2::error> result = sd->set_background(5, *three_chunks);
    ASSERT_FALSE(result);
    EXPECT_EQ(result.error().get_category(), sdmk2::error::category::hid_write_error);
    EXPECT_EQ(result.error().info(), "Device disconnected");
    EXPECT_EQ(reports.size(), 2u);
}

} // namespace
