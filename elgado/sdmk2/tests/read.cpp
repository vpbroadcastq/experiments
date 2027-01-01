#include <gtest/gtest.h>
#include <fakehidapi/fakehidapi.h>
#include <sdmk2/sdmk2.h>
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <utility>
#include <vector>

namespace {

class Read : public testing::Test {
protected:
    hid_device device {};
    fakehidapi::mock mock;

    // An empty packet simulates an idle nonblocking read.  A failed read returns -1 regardless of the packet contents.
    std::vector<uint8_t> packet;  // That data that hid-read is to read
    bool fail_read {}; // true => Force hid_read to fail
    const wchar_t* read_error_message {nullptr};
    std::expected<sdmk2,sdmk2::error> sd = open_device();

    std::expected<sdmk2,sdmk2::error> open_device() {
        mock.hid_init = [] { return 0; };
        mock.hid_open = [this](unsigned short, unsigned short, const wchar_t*) {
            return &device;
        };
        mock.hid_close = [this](hid_device* dev) {
            EXPECT_EQ(dev, &device);
        };
        mock.hid_set_nonblocking = [](hid_device*, int) { return 0; };
        mock.hid_read = [this](hid_device* dev, unsigned char* data, std::size_t length) {
            EXPECT_EQ(dev, &device);
            if (fail_read) {
                return -1;
            }
            const std::size_t num_bytes = std::min(length, packet.size());
            std::copy_n(packet.begin(), num_bytes, data);
            return static_cast<int>(num_bytes);
        };
        mock.hid_read_error = [this](hid_device* dev) {
            EXPECT_EQ(dev, &device);
            return read_error_message;
        };
        return sdmk2::open();
    }

    void SetUp() override {
        ASSERT_TRUE(sd);
    }
};


//
// Valid reports. The four-byte header contains the report ID, command ID
// and little-endian payload length. Only the declared bytes belong to the payload.
//
TEST_F(Read, ReturnsButtonReportWithAllFifteenKeyStates) {
    const std::vector<uint8_t> states {1, 0, 0, 1, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 1};
    packet = {0x01, 0x00, 0x0F, 0x00};
    packet.insert(packet.end(), states.begin(), states.end());

    std::expected<sdmk2::input_report,sdmk2::error> report = sd->read();
    ASSERT_TRUE(report);
    EXPECT_EQ(report->report_id(), 0x01);
    EXPECT_EQ(report->command_id(), 0x00);
    EXPECT_TRUE(std::ranges::equal(report->payload(), states));
}


TEST_F(Read, AcceptsCompleteHeaderWithEmptyPayload) {
    packet = {0x01, 0x00, 0x00, 0x00};
    std::expected<sdmk2::input_report,sdmk2::error> report = sd->read();
    ASSERT_TRUE(report);
    EXPECT_TRUE(report->payload().empty());
}


TEST_F(Read, ExcludesBytesAfterDeclaredPayload) {
    packet = {0x01, 0x00, 0x02, 0x00, 0xAB, 0x00, 0xCD, 0xEF};
    std::expected<sdmk2::input_report,sdmk2::error> report = sd->read();
    ASSERT_TRUE(report);
    ASSERT_EQ(report->payload().size(), 2u);
    EXPECT_EQ(report->payload()[0], 0xAB);
    EXPECT_EQ(report->payload()[1], 0x00);
}


TEST_F(Read, AcceptsMaximumLengthReportWithLittleEndianPayloadSize) {
    // The 512-byte report has room for 508 (0x01FC) payload bytes.
    packet = {0x01, 0x00, 0xFC, 0x01};
    const std::vector<uint8_t> payload(508, 0xAB);
    packet.insert(packet.end(), payload.begin(), payload.end());

    std::expected<sdmk2::input_report,sdmk2::error> report = sd->read();
    ASSERT_TRUE(report);
    EXPECT_TRUE(std::ranges::equal(report->payload(), payload));
}


//
// Malformed reports. Vary one header field or length at a time so each
// failure can be attributed to the specific problem reported to the caller.
//
TEST_F(Read, RejectsIncompleteHeaders) {
    const std::vector<uint8_t> header {0x01, 0x00, 0x00, 0x00};
    for (std::size_t num_bytes = 1; num_bytes < header.size(); ++num_bytes) {
        SCOPED_TRACE(num_bytes);
        packet.assign(header.begin(), header.begin()+num_bytes);
        std::expected<sdmk2::input_report,sdmk2::error> report = sd->read();
        ASSERT_FALSE(report);
        EXPECT_EQ(report.error().get_category(), sdmk2::error::category::invalid_report_size);
    }
}


TEST_F(Read, RejectsTruncatedPayload) {
    // The header declares three bytes but only two arrived.
    packet = {0x01, 0x00, 0x03, 0x00, 0x11, 0x22};
    std::expected<sdmk2::input_report,sdmk2::error> report = sd->read();
    ASSERT_FALSE(report);
    EXPECT_EQ(report.error().get_category(), sdmk2::error::category::invalid_report_size);
}


TEST_F(Read, RejectsDeclaredPayloadLargerThanReportCapacity) {
    // 509 (0x01FD) bytes cannot fit even when the entire report is available.
    packet = {0x01, 0x00, 0xFD, 0x01};
    packet.insert(packet.end(), 508, 0x00);
    std::expected<sdmk2::input_report,sdmk2::error> report = sd->read();
    ASSERT_FALSE(report);
    EXPECT_EQ(report.error().get_category(), sdmk2::error::category::invalid_report_size);
}


TEST_F(Read, RejectsUnexpectedReportId) {
    packet = {0x02, 0x00, 0x01, 0x00, 0x01};
    std::expected<sdmk2::input_report,sdmk2::error> report = sd->read();
    ASSERT_FALSE(report);
    EXPECT_EQ(report.error().get_category(), sdmk2::error::category::invalid_report_id);
}


TEST_F(Read, RejectsUnexpectedCommandId) {
    packet = {0x01, 0x01, 0x01, 0x00, 0x01};
    std::expected<sdmk2::input_report,sdmk2::error> report = sd->read();
    ASSERT_FALSE(report);
    EXPECT_EQ(report.error().get_category(), sdmk2::error::category::invalid_command_id);
}


//
// Device and I/O outcomes. An idle poll, a failed HID read and a moved-from
// device each have a distinct result even though none produces a report.
//
TEST_F(Read, IdleNonblockingReadDoesNotRepeatPreviousPacket) {
    ASSERT_TRUE(sd->set_nonblocking_reads());
    packet = {0x01, 0x00, 0x01, 0x00, 0x42};
    ASSERT_TRUE(sd->read());

    packet.clear();
    std::expected<sdmk2::input_report,sdmk2::error> idle = sd->read();
    ASSERT_FALSE(idle);
    EXPECT_EQ(idle.error().get_category(), sdmk2::error::category::no_data);
}


TEST_F(Read, ReturnsDeviceReadDiagnosticOnFailure) {
    fail_read = true;
    read_error_message = L"Device disconnected";
    std::expected<sdmk2::input_report,sdmk2::error> report = sd->read();
    ASSERT_FALSE(report);
    EXPECT_EQ(report.error().get_category(), sdmk2::error::category::hid_read_error);
    EXPECT_EQ(report.error().info(), "Device disconnected");
}


TEST_F(Read, ReportsReadFailureEvenWithoutADiagnostic) {
    fail_read = true;
    std::expected<sdmk2::input_report,sdmk2::error> report = sd->read();
    ASSERT_FALSE(report);
    EXPECT_EQ(report.error().get_category(), sdmk2::error::category::hid_read_error);
}


TEST_F(Read, RejectsMovedFromDeviceButNewOwnerCanRead) {
    packet = {0x01, 0x00, 0x01, 0x00, 0x42};
    sdmk2 owner = std::move(*sd);
    std::expected<sdmk2::input_report,sdmk2::error> invalid = sd->read();
    ASSERT_FALSE(invalid);
    EXPECT_EQ(invalid.error().get_category(), sdmk2::error::category::invalid_sdmk2_object);

    std::expected<sdmk2::input_report,sdmk2::error> report = owner.read();
    ASSERT_TRUE(report);
    ASSERT_EQ(report->payload().size(), 1u);
    EXPECT_EQ(report->payload().front(), 0x42);
}


//
// Successive reads. A new packet should be readable after an idle poll or
// a malformed packet, and earlier reports should retain their own data.
//
TEST_F(Read, ReturnsNextPacketAfterIdlePoll) {
    ASSERT_TRUE(sd->set_nonblocking_reads());
    std::expected<sdmk2::input_report,sdmk2::error> idle = sd->read();
    ASSERT_FALSE(idle);
    ASSERT_EQ(idle.error().get_category(), sdmk2::error::category::no_data);

    packet = {0x01, 0x00, 0x01, 0x00, 0x23};
    std::expected<sdmk2::input_report,sdmk2::error> report = sd->read();
    ASSERT_TRUE(report);
    ASSERT_EQ(report->payload().size(), 1u);
    EXPECT_EQ(report->payload().front(), 0x23);
}


TEST_F(Read, ReturnsNextPacketAfterMalformedReport) {
    packet = {0x01, 0x00, 0x02, 0x00, 0x42};
    std::expected<sdmk2::input_report,sdmk2::error> truncated = sd->read();
    ASSERT_FALSE(truncated);
    ASSERT_EQ(truncated.error().get_category(), sdmk2::error::category::invalid_report_size);

    packet = {0x01, 0x00, 0x01, 0x00, 0x24};
    std::expected<sdmk2::input_report,sdmk2::error> report = sd->read();
    ASSERT_TRUE(report);
    ASSERT_EQ(report->payload().size(), 1u);
    EXPECT_EQ(report->payload().front(), 0x24);
}


TEST_F(Read, LaterReadsDoNotOverwriteEarlierReports) {
    packet = {0x01, 0x00, 0x10, 0x00};
    packet.insert(packet.end(), 16, 0xAB);
    std::expected<sdmk2::input_report,sdmk2::error> first = sd->read();
    ASSERT_TRUE(first);

    packet = {0x01, 0x00, 0x01, 0x00, 0xCD};
    std::expected<sdmk2::input_report,sdmk2::error> second = sd->read();
    ASSERT_TRUE(second);
    ASSERT_EQ(second->payload().size(), 1u);
    EXPECT_EQ(second->payload().front(), 0xCD);
    const std::vector<uint8_t> original(16, 0xAB);
    EXPECT_TRUE(std::ranges::equal(first->payload(), original));
}

} // namespace
