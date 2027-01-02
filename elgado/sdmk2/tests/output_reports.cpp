#include "utils.h"
#include <gtest/gtest.h>
#include <fakehidapi/fakehidapi.h>
#include <sdmk2/sdmk2.h>
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <span>
#include <utility>
#include <vector>

namespace {

class OutputReports : public testing::Test {
protected:
    hid_device device {};
    fakehidapi::mock mock;

    // Each attempted 1024-byte report carries an 8-byte header and up to 1016 JPEG bytes.
    std::vector<std::vector<uint8_t>> reports;

    // One-based write to fail. Zero lets the entire upload succeed.
    std::size_t fail_on_write {};
    int write_result {-1};
    std::expected<sdmk2,sdmk2::error> sd = open_device();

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
// Each case exercises one public image setter. Full-screen reports reserve
// the index byte, while key and background reports identify the upload target.
//
struct UploadCase {
    const char* name {};
    uint8_t command {};
    uint8_t index {};
};

class ImageUpload : public OutputReports, public testing::WithParamInterface<UploadCase> {
protected:
    std::vector<uint8_t> jpeg(std::size_t size) {
        if (GetParam().command == 0x07) {
            return testutils::gray_button_jpeg(size);
        }
        return testutils::gray_screen_jpeg(size);
    }

    std::expected<void,sdmk2::error> upload(std::vector<uint8_t> bytes) {
        if (GetParam().command == 0x07) {
            std::expected<sdmk2::button_jpeg,sdmk2::error> image = sdmk2::button_jpeg::create(std::move(bytes));
            if (!image) {
                ADD_FAILURE() << "Invalid button JPEG fixture";
                return std::unexpected(image.error());
            }
            return sd->set_key_image(GetParam().index, *image);
        }

        std::expected<sdmk2::full_screen_jpeg,sdmk2::error> image = sdmk2::full_screen_jpeg::create(std::move(bytes));
        if (!image) {
            ADD_FAILURE() << "Invalid screen JPEG fixture";
            return std::unexpected(image.error());
        }
        if (GetParam().command == 0x0D) {
            return sd->set_background(GetParam().index, *image);
        }
        return sd->set_full_screen_image(*image);
    }

    void expect_report(std::size_t index, bool final, std::span<const uint8_t> payload) {
        SCOPED_TRACE(index);
        ASSERT_LT(index, reports.size());
        const std::vector<uint8_t>& report = reports[index];
        ASSERT_EQ(report.size(), 1024u);
        EXPECT_EQ(report[0], 0x02);
        EXPECT_EQ(report[1], GetParam().command);
        EXPECT_EQ(report[2], GetParam().index);
        EXPECT_EQ(report[3], static_cast<uint8_t>(final));

        // Decode both little-endian fields. The background command reverses
        // the order used by the full-screen and key image commands.
        const uint16_t first = report[4] | (report[5] << 8);
        const uint16_t second = report[6] | (report[7] << 8);
        if (GetParam().command == 0x0D) {
            EXPECT_EQ(first, index);
            EXPECT_EQ(second, payload.size());
        } else {
            EXPECT_EQ(first, payload.size());
            EXPECT_EQ(second, index);
        }

        // After the 8-byte header, every byte beyond the JPEG chunk is padding.
        // For a full 1016-byte chunk the padding span is empty.
        const std::span<const uint8_t> body = std::span<const uint8_t>(report).subspan(8);
        ASSERT_LE(payload.size(), body.size());
        EXPECT_TRUE(std::ranges::equal(body.first(payload.size()), payload));
        EXPECT_TRUE(std::ranges::all_of(body.subspan(payload.size()), [](uint8_t byte) { return byte == 0; }));
    }
};

INSTANTIATE_TEST_SUITE_P(Sdmk2, ImageUpload,
    testing::Values(
        UploadCase{"SetFullScreenImage", 0x08, 0},
        UploadCase{"SetKeyImage", 0x07, 7},
        UploadCase{"SetBackground", 0x0D, 5}
    ),
    [](const testing::TestParamInfo<UploadCase>& param) { return param.param.name; });


//
// Successful uploads. Check every header and JPEG byte, including the final
// flag when the image ends exactly at a chunk boundary.
//
TEST_P(ImageUpload, SendsOnePaddedReport) {
    const std::vector<uint8_t> bytes = jpeg(700);
    ASSERT_TRUE(upload(bytes));
    ASSERT_EQ(reports.size(), 1u);
    expect_report(0, true, bytes);
}


TEST_P(ImageUpload, MarksAnExactlyFullReportAsFinal) {
    const std::vector<uint8_t> bytes = jpeg(1016);
    ASSERT_TRUE(upload(bytes));
    ASSERT_EQ(reports.size(), 1u);
    expect_report(0, true, bytes);
}


TEST_P(ImageUpload, SplitsAtPayloadBoundaryAndPadsOnlyTheFinalReport) {
    const std::vector<uint8_t> bytes = jpeg(1017);
    ASSERT_TRUE(upload(bytes));
    ASSERT_EQ(reports.size(), 2u);
    const std::span<const uint8_t> payload {bytes};
    expect_report(0, false, payload.first(1016));
    expect_report(1, true, payload.last(1));
}


TEST_P(ImageUpload, EndsOnSecondFullChunkWithoutAnExtraReport) {
    const std::vector<uint8_t> bytes = jpeg(2032);
    ASSERT_TRUE(upload(bytes));
    ASSERT_EQ(reports.size(), 2u);
    const std::span<const uint8_t> payload {bytes};
    expect_report(0, false, payload.first(1016));
    expect_report(1, true, payload.last(1016));
}


TEST_P(ImageUpload, PreservesChunkIndicesBeyondOneByte) {
    // The final report has index 0x0100 and carries 0x0123 bytes. Distinct
    // values expose swapped fields even when both use their high byte.
    const std::vector<uint8_t> bytes = jpeg(256 * 1016 + 0x0123);
    ASSERT_TRUE(upload(bytes));
    ASSERT_EQ(reports.size(), 257u);
    const std::span<const uint8_t> payload {bytes};
    for (std::size_t index = 0; index < 256; ++index) {
        expect_report(index, false, payload.subspan(index * 1016, 1016));
    }
    expect_report(256, true, payload.last(0x0123));
}


//
// Invalid devices and images. The JPEG factories enforce format and dimensions.
// A valid JPEG can still exceed the 16-bit chunk index range.
//
TEST_P(ImageUpload, RejectsMovedFromDeviceWithoutWriting) {
    sdmk2 owner = std::move(*sd);
    std::expected<void,sdmk2::error> result = upload(jpeg(700));
    ASSERT_FALSE(result);
    EXPECT_EQ(result.error().get_category(), sdmk2::error::category::invalid_sdmk2_object);
    EXPECT_TRUE(reports.empty());
}


TEST_P(ImageUpload, RejectsImageExceedingChunkIndexRangeWithoutWriting) {
    constexpr std::size_t max_bytes = 65536u * 1016u;
    std::expected<void,sdmk2::error> result = upload(jpeg(max_bytes + 1));
    ASSERT_FALSE(result);
    EXPECT_EQ(result.error().get_category(), sdmk2::error::category::invalid_image_size);
    EXPECT_TRUE(reports.empty());
}


//
// Interrupted uploads. Never send subsequent chunks after a short write or
// a device error, even when earlier chunks were accepted.
//
TEST_P(ImageUpload, StopsAfterShortFirstWrite) {
    fail_on_write = 1;
    write_result = 1023;
    std::expected<void,sdmk2::error> result = upload(jpeg(1017));
    ASSERT_FALSE(result);
    EXPECT_EQ(result.error().get_category(), sdmk2::error::category::invalid_report_size);
    EXPECT_EQ(reports.size(), 1u);
}


TEST_P(ImageUpload, StopsAfterEmptyWriteOnSecondChunk) {
    fail_on_write = 2;
    write_result = 0;
    std::expected<void,sdmk2::error> result = upload(jpeg(2033));
    ASSERT_FALSE(result);
    EXPECT_EQ(result.error().get_category(), sdmk2::error::category::invalid_report_size);
    EXPECT_EQ(reports.size(), 2u);
}


TEST_P(ImageUpload, ReturnsDeviceErrorAndStopsAfterFailedSecondChunk) {
    fail_on_write = 2;
    std::expected<void,sdmk2::error> result = upload(jpeg(2033));
    ASSERT_FALSE(result);
    EXPECT_EQ(result.error().get_category(), sdmk2::error::category::hid_write_error);
    EXPECT_EQ(result.error().info(), "Device disconnected");
    EXPECT_EQ(reports.size(), 2u);
}


//
// Target indices. Test each endpoint and each invalid value on a fresh device.
// An invalid request must not send any part of the image.
//
class SetKeyImage : public OutputReports, public testing::WithParamInterface<int> {};

INSTANTIATE_TEST_SUITE_P(Sdmk2, SetKeyImage, testing::Values(-1, 0, 14, 15, 256));

TEST_P(SetKeyImage, ValidatesKeyIndexBeforeSending) {
    std::expected<sdmk2::button_jpeg,sdmk2::error> image =
        sdmk2::button_jpeg::create(testutils::gray_button_jpeg());
    ASSERT_TRUE(image);
    const int index = GetParam();
    std::expected<void,sdmk2::error> result = sd->set_key_image(index, *image);
    if (index == 0 || index == 14) {
        ASSERT_TRUE(result);
        ASSERT_EQ(reports.size(), 1u);
        ASSERT_EQ(reports.front().size(), 1024u);
        EXPECT_EQ(reports.front()[2], index);
    } else {
        ASSERT_FALSE(result);
        EXPECT_EQ(result.error().get_category(), sdmk2::error::category::invalid_key_index);
        EXPECT_TRUE(reports.empty());
    }
}


class SetBackground : public OutputReports, public testing::WithParamInterface<int> {};

INSTANTIATE_TEST_SUITE_P(Sdmk2, SetBackground, testing::Values(-1, 0, 255, 256));

TEST_P(SetBackground, ValidatesBackgroundIndexBeforeSending) {
    std::expected<sdmk2::full_screen_jpeg,sdmk2::error> image =
        sdmk2::full_screen_jpeg::create(testutils::gray_screen_jpeg());
    ASSERT_TRUE(image);
    const int index = GetParam();
    std::expected<void,sdmk2::error> result = sd->set_background(index, *image);
    if (index == 0 || index == 255) {
        ASSERT_TRUE(result);
        ASSERT_EQ(reports.size(), 1u);
        ASSERT_EQ(reports.front().size(), 1024u);
        EXPECT_EQ(reports.front()[2], index);
    } else {
        ASSERT_FALSE(result);
        EXPECT_EQ(result.error().get_category(), sdmk2::error::category::invalid_background_index);
        EXPECT_TRUE(reports.empty());
    }
}

} // namespace
