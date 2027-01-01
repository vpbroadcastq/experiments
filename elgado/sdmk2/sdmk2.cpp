#include "sdmk2.h"
#include "utils.h"
#include <algorithm>
#include <expected>
#include <optional>
#include <bit>
#include <cstdint>
#include <span>
#include <string>
#include <concepts>
#include <type_traits>
#include <ranges>
#include <print>
#include <format>
#include <vector>
#include <thread>
#include <chrono>
#include <utility>
#include <limits>
#include <hidapi/hidapi.h>


static std::unexpected<sdmk2::error> hid_failure(sdmk2::error::category cat, hid_device* device) {
    const wchar_t* message {nullptr};
    if (cat == sdmk2::error::category::hid_read_error) {
        message = hid_read_error(device);
    } else {
        message = hid_error(device);
    }
    if (!message) {
        return std::unexpected(sdmk2::error(cat));
    }
    return std::unexpected(sdmk2::error(cat, wstr_to_utf8(message)));
}

struct impl {
    hid_device* h {nullptr};
    const hid_device_info* info {nullptr};

    enum class get_feature : uint8_t {
        firmware_ver_ld = 0x04u,
        firmware_ver_ap2 = 0x05u,
        serial_num = 0x06u,
        firmware_ver_ap1 = 0x07u,
        unit_info = 0x08u,
        sleep_mode_duration = 0x0Au,
    };

    enum class set_feature : uint8_t {
        show_logo = 0x02u,
        fill_lcd = 0x05u,
        fill_key = 0x06u,
        backlight_brightness = 0x08u,
        sleep_mode_duration = 0x0Du,
    };

    enum class output_report : uint8_t {
        update_key_image = 0x07u,
        update_full_screen_image = 0x08u,
        update_background = 0x0Du,
    };

    static constexpr uint8_t output_report_id {0x02};
    static constexpr int output_report_max_length {1024};
    static constexpr int output_report_header_length {8};
    std::expected<void,sdmk2::error> write_image(output_report command, uint8_t index, std::span<const uint8_t> image);

    // Input reports always have this report id and this command id
    static constexpr int max_input_report_sz {512};
    static constexpr uint8_t input_report_report_id {0x01};
    static constexpr uint8_t input_report_command_id {0x00};

    // All feature reports (getter & setter) have this length.  Most don't actually use all 32 bytes
    // but you're expected to padd with 0's up to 32.  Both hid_get_feature_report and
    // hid_Set_feature_report are expected to read this many bytes.
    static constexpr int feature_report_max_length {32};
    std::expected<void,sdmk2::error> send_feature_report(const std::array<uint8_t,feature_report_max_length>& data);

    // There are three getter feature reports for firmware version (LD, AP1, AP2).  All these reports
    // are expected to return with the same "data length" of 12.  This corresponds to a 4 byte
    // "checksum" and an 8 byte version string.
    static constexpr uint8_t getter_feature_report_firmware_ver_data_len {0x0C};
    static constexpr uint8_t setter_feature_report_id {0x03};

    // The serial number returned by the getter feature report must be one of these two lengths
    static constexpr uint8_t serial_num_len_1 {0x0C};
    static constexpr uint8_t serial_num_len_2 {0x0E};

    static constexpr uint16_t vendor_id {0x0fd9};
    static constexpr uint16_t product_id {0x0080};
};

// TODO:  Should this be a method on impl or should it be a private method on sdmk2?
std::expected<void,sdmk2::error> impl::write_image(impl::output_report cmd, uint8_t index, std::span<const uint8_t> image) {
    constexpr size_t chunk_capacity = output_report_max_length - output_report_header_length;
    constexpr size_t max_number_chunk_idxs = std::numeric_limits<uint16_t>::max()+1;
    // Chunk indices are zero-based and occupy two bytes.
    if (image.empty() || image.size() > (max_number_chunk_idxs*chunk_capacity)) {
        return std::unexpected(sdmk2::error(sdmk2::error::category::invalid_image_size));
    }
    
    std::size_t curr_chunk_index {0};
    std::array<uint8_t,output_report_max_length> data {};
    while (!image.empty()) {
        std::size_t curr_chunk_size = std::min(image.size(), chunk_capacity);
        if (curr_chunk_size < chunk_capacity) {
            data.fill(0);  // Pad with 0's up to 1024 bytes (output_report_max_length)
        }

        data[0] = output_report_id;
        data[1] = static_cast<uint8_t>(cmd);
        data[2] = index;
        data[3] = (curr_chunk_size == image.size()) ? 1 : 0;  // IsLastChunk flag
        // The "update background" report reverses the order of the chunk idx and chunk size fields
        if (cmd == impl::output_report::update_background) {
            data[4] = static_cast<uint8_t>(curr_chunk_index & 0xFFu);
            data[5] = static_cast<uint8_t>(curr_chunk_index >> 8);
            data[6] = static_cast<uint8_t>(curr_chunk_size & 0xFFu);
            data[7] = static_cast<uint8_t>(curr_chunk_size >> 8);
        } else {
            data[4] = static_cast<uint8_t>(curr_chunk_size & 0xFFu);
            data[5] = static_cast<uint8_t>(curr_chunk_size >> 8);
            data[6] = static_cast<uint8_t>(curr_chunk_index & 0xFFu);
            data[7] = static_cast<uint8_t>(curr_chunk_index >> 8);
        }
        std::ranges::copy(image.first(curr_chunk_size), data.begin()+output_report_header_length);

        int result = hid_write(h, data.data(), data.size());
        if (result < 0) {
            return hid_failure(sdmk2::error::category::hid_write_error, h);
        }
        if (result != output_report_max_length) {
            return std::unexpected(sdmk2::error(sdmk2::error::category::invalid_report_size));
        }
        image = image.subspan(curr_chunk_size);
        ++curr_chunk_index;
    }
    return {};
}


std::expected<void,sdmk2::error> impl::send_feature_report(const std::array<uint8_t,feature_report_max_length>& data) {
    int count = hid_send_feature_report(h, data.data(), data.size());
    if (count < 0) {
        return hid_failure(sdmk2::error::category::hid_send_feature_report_error, h);
    }
    if (count != feature_report_max_length) {
        return std::unexpected(sdmk2::error(sdmk2::error::category::invalid_report_size));
    }
    return {};
}



//
// sdmk2::error
//
sdmk2::error::error(sdmk2::error::category cat, std::string info) noexcept : cat_(cat), info_(std::move(info)) {
    //...
}

std::string_view sdmk2::error::info() const noexcept {
    return info_;
}

sdmk2::error::category sdmk2::error::get_category() const noexcept {
    return cat_;
}


//
// sdmk2::input_report
//

// Although create() is called only by sdmk2::read(), it is public, and so has to validate its input
std::expected<sdmk2::input_report,sdmk2::error> sdmk2::input_report::create(std::vector<uint8_t> v) {
    if (v.size() < 4) {
        return std::unexpected(sdmk2::error(sdmk2::error::category::invalid_report_size));
    }
    uint16_t payload_len = v[2] + ((v[3])<<8);  // uint16 LE
    if (v.size()-4 < payload_len || payload_len+4 > static_cast<int>(impl::max_input_report_sz)) {
        return std::unexpected(sdmk2::error(sdmk2::error::category::invalid_report_size));
    }

    if (v[0] != impl::input_report_report_id) {
        return std::unexpected(sdmk2::error(sdmk2::error::category::invalid_report_id));
    }
    if (v[1] != impl::input_report_command_id) {
        return std::unexpected(sdmk2::error(sdmk2::error::category::invalid_command_id));
    }
    
    v.resize(payload_len+4);
    if (v.size() <= std::tuple_size_v<array_t>) {
        return input_report(std::span<uint8_t>(v.data(), v.data()+v.size()));
    }
    return input_report(std::move(v));
}


sdmk2::input_report::input_report(std::vector<uint8_t>&& v) : data(std::move(v)) {
    // No validation.  Should only be called by create().
}


sdmk2::input_report::input_report(std::span<uint8_t> s) {
    // No validation.  Should only be called by create.  The span must have size()==19
    
    // Assert that the first alternate in the variant is the array type so that i can just std::get it
    // without having to explictly construct the thing (the first alt in a variant is what the variant
    // default ctor populates it with).  
    using first_alternate = typename std::remove_reference_t<decltype(std::get<0>(data))>;
    static_assert(std::is_same<first_alternate,array_t>::value);
    std::array<uint8_t,std::tuple_size_v<array_t>>& a = std::get<array_t>(data);
    std::ranges::copy(s,a.begin());
}


sdmk2::input_report::input_report(sdmk2::input_report&& rhs) : data(std::move(rhs.data)) {
    rhs.data = array_t{};
    std::get<array_t>(rhs.data).fill(0);
}


sdmk2::input_report& sdmk2::input_report::operator=(sdmk2::input_report&& rhs) {
    if (this == &rhs) {
        return *this;
    }
    data = std::move(rhs.data);
    rhs.data = array_t{};
    std::get<array_t>(rhs.data).fill(0);
    return *this;
}


std::span<const uint8_t> sdmk2::input_report::get_view() const {
    if (std::holds_alternative<array_t>(data)) {
        return std::get<array_t>(data);
    }
    return std::get<vector_t>(data);
}


uint8_t sdmk2::input_report::report_id() const {
    std::span<const uint8_t> s = get_view();
    return s[0];
}


uint8_t sdmk2::input_report::command_id() const {
    std::span<const uint8_t> s = get_view();
    return s[1];
}


std::span<const uint8_t> sdmk2::input_report::payload() const {
    std::span<const uint8_t> s = get_view();
    uint16_t len = s[2] + ((s[3])<<8);
    return std::span<const uint8_t>(s.data()+4, len);
}



//
// button_jpeg
//
sdmk2::button_jpeg::button_jpeg(std::vector<uint8_t>&& data) : data_(std::move(data)) {
    //...
}


std::expected<sdmk2::button_jpeg,sdmk2::error> sdmk2::button_jpeg::create(const std::filesystem::path& path) {
    std::optional<std::vector<uint8_t>> bytes = read_file(path);
    if (!bytes) {
        return std::unexpected(sdmk2::error(sdmk2::error::category::file_read_error, path.string()));
    }
    return create(std::move(*bytes));
}


std::expected<sdmk2::button_jpeg,sdmk2::error> sdmk2::button_jpeg::create(std::vector<uint8_t> data) {
    is_jpeg_result result = is_valid_jpeg(data);
    if (!result.is_valid) {
        return std::unexpected(sdmk2::error(sdmk2::error::category::invalid_jpeg_data));
    }
    if (result.dimensions.width != 72) {
        return std::unexpected(sdmk2::error(sdmk2::error::category::invalid_image_width));
    }
    if (result.dimensions.height != 72) {
        return std::unexpected(sdmk2::error(sdmk2::error::category::invalid_image_h));
    }
    return button_jpeg(std::move(data));
}


std::span<const uint8_t> sdmk2::button_jpeg::data() const {
    return data_;
}


//
// full_screen_jpeg
//
sdmk2::full_screen_jpeg::full_screen_jpeg(std::vector<uint8_t>&& data) : data_(std::move(data)) {}


std::expected<sdmk2::full_screen_jpeg,sdmk2::error> sdmk2::full_screen_jpeg::create(const std::filesystem::path& path) {
    std::optional<std::vector<uint8_t>> bytes = read_file(path);
    if (!bytes) {
        return std::unexpected(sdmk2::error(sdmk2::error::category::file_read_error, path.string()));
    }
    return create(std::move(*bytes));
}


std::expected<sdmk2::full_screen_jpeg,sdmk2::error> sdmk2::full_screen_jpeg::create(std::vector<uint8_t> data) {
    is_jpeg_result result = is_valid_jpeg(data);
    if (!result.is_valid) {
        return std::unexpected(sdmk2::error(sdmk2::error::category::invalid_jpeg_data));
    }
    if (result.dimensions.width != 480) {
        return std::unexpected(sdmk2::error(sdmk2::error::category::invalid_image_width));
    }
    if (result.dimensions.height != 272) {
        return std::unexpected(sdmk2::error(sdmk2::error::category::invalid_image_h));
    }
    return full_screen_jpeg(std::move(data));
}


std::span<const uint8_t> sdmk2::full_screen_jpeg::data() const {
    return data_;
}


//
// sdmk2
//
std::expected<sdmk2,sdmk2::error> sdmk2::open() {
    if (hid_init() != 0) {
        return hid_failure(sdmk2::error::category::hid_init_error, nullptr);
    }

    // newing impl before hid_open to avoid leaking the handle if new throws
    sdmk2 result{};
    impl* p = new impl {};
    result.p_ = p;
    p->h = hid_open(impl::vendor_id, impl::product_id, nullptr);
    if (!p->h) {
        return hid_failure(sdmk2::error::category::hid_open_error, nullptr);
    }
    return result;
}


std::expected<sdmk2,sdmk2::error> sdmk2::open(const std::filesystem::path& path) {
    if (hid_init() != 0) {
        return hid_failure(sdmk2::error::category::hid_init_error, nullptr);
    }

    // newing impl before hid_open to avoid leaking the handle if new throws
    sdmk2 result{};
    impl* p = new impl {};
    result.p_ = p;
    p->h = hid_open_path(path.string().c_str());
    if (!p->h) {
        return hid_failure(sdmk2::error::category::hid_open_error, nullptr);
    }

    // result owns the handle and will close it on either failure path below.
    p->info = hid_get_device_info(p->h);
    if (!p->info) {
        return hid_failure(sdmk2::error::category::hid_get_info_error, p->h);
    }
    // A /dev/hidrawX path may have been reassigned to another device.
    if (p->info->vendor_id != impl::vendor_id || p->info->product_id != impl::product_id) {
        return std::unexpected(sdmk2::error(sdmk2::error::category::wrong_device_type));
    }
    return result;
}


sdmk2::sdmk2() = default;


sdmk2::sdmk2(sdmk2&& rhs) {
    p_ = rhs.p_;
    rhs.p_ = nullptr;
}


sdmk2& sdmk2::operator=(sdmk2&& rhs) {
    if (this == &rhs) {
        return *this;
    }

    if (p_) {
        impl* p = static_cast<impl*>(p_);
        hid_close(p->h);
        delete static_cast<impl*>(p_);
    }

    p_ = rhs.p_;
    rhs.p_ = nullptr;

    return *this;
}


// Not calling hid_exit, because that is process-wide
sdmk2::~sdmk2() {
    if (!p_) {
        return;
    }

    impl* p = static_cast<impl*>(p_);
    if (p->h) {
        hid_close(p->h);
    }
    delete p;
}


std::expected<void,sdmk2::error> sdmk2::set_nonblocking_reads() {
    if (!p_) {
        return std::unexpected(sdmk2::error(sdmk2::error::category::invalid_sdmk2_object));
    }
    impl* p = static_cast<impl*>(p_);
    if (hid_set_nonblocking(p->h, 1) != 0) {
        return hid_failure(sdmk2::error::category::hid_set_nonblocking_error, p->h);
    }
    return {};
}


std::expected<void,sdmk2::error> sdmk2::set_blocking_reads() {
    if (!p_) {
        return std::unexpected(sdmk2::error(sdmk2::error::category::invalid_sdmk2_object));
    }
    impl* p = static_cast<impl*>(p_);
    if (hid_set_nonblocking(p->h, 0) != 0) {
        return hid_failure(sdmk2::error::category::hid_set_nonblocking_error, p->h);
    }
    return {};
}


static std::expected<const hid_device_info*,sdmk2::error> get_hid_info(impl* p) {
    if (!p) {
        return std::unexpected(sdmk2::error(sdmk2::error::category::invalid_sdmk2_object));
    }
    if (!p->info) {
        p->info = hid_get_device_info(p->h);
        if (!p->info) {
            return hid_failure(sdmk2::error::category::hid_get_info_error, p->h);
        }
    }
    return p->info;
}


std::expected<std::string,sdmk2::error> sdmk2::get_device_path() {
    std::expected<const hid_device_info*,sdmk2::error> info = get_hid_info(static_cast<impl*>(p_));
    if (!info) {
        return std::unexpected(std::move(info.error()));
    }
    if (!(*info)->path) {
        return std::unexpected(sdmk2::error(sdmk2::error::category::missing_device_info));
    }
    return (*info)->path;
}


std::expected<std::string,sdmk2::error> sdmk2::get_manufacturer() {
    std::expected<const hid_device_info*,sdmk2::error> info = get_hid_info(static_cast<impl*>(p_));
    if (!info) {
        return std::unexpected(std::move(info.error()));
    }
    if (!(*info)->manufacturer_string) {
        return std::unexpected(sdmk2::error(sdmk2::error::category::missing_device_info));
    }
    return wstr_to_utf8((*info)->manufacturer_string);
}


std::expected<std::string,sdmk2::error> sdmk2::get_product_string() {
    std::expected<const hid_device_info*,sdmk2::error> info = get_hid_info(static_cast<impl*>(p_));
    if (!info) {
        return std::unexpected(std::move(info.error()));
    }
    if (!(*info)->product_string) {
        return std::unexpected(sdmk2::error(sdmk2::error::category::missing_device_info));
    }
    return wstr_to_utf8((*info)->product_string);
}


std::expected<std::string,sdmk2::error> sdmk2::get_serial_number() {
    std::expected<const hid_device_info*,sdmk2::error> info = get_hid_info(static_cast<impl*>(p_));
    if (!info) {
        return std::unexpected(std::move(info.error()));
    }
    if (!(*info)->serial_number) {
        return std::unexpected(sdmk2::error(sdmk2::error::category::missing_device_info));
    }
    return wstr_to_utf8((*info)->serial_number);
}


std::expected<sdmk2::input_report,sdmk2::error> sdmk2::read() {
    if (!p_) {
        return std::unexpected(sdmk2::error(sdmk2::error::category::invalid_sdmk2_object));
    }

    impl* p = static_cast<impl*>(p_);
    std::vector<uint8_t> data {};
    data.resize(impl::max_input_report_sz);
    int res = hid_read(p->h, reinterpret_cast<unsigned char*>(data.data()), data.size());
    if (res < 0) {
        return hid_failure(sdmk2::error::category::hid_read_error, p->h);
    }
    if (res == 0) {
        return std::unexpected(sdmk2::error(sdmk2::error::category::no_data));
    }
    data.resize(res);
    return sdmk2::input_report::create(std::move(data));
}


std::expected<sdmk2::firmware_ver,sdmk2::error> sdmk2::get_firmware_ver_ld() {
    if (!p_) {
        return std::unexpected(sdmk2::error(sdmk2::error::category::invalid_sdmk2_object));
    }

    impl* p = static_cast<impl*>(p_);
    std::array<uint8_t,impl::feature_report_max_length> data {};
    data[0] = static_cast<uint8_t>(impl::get_feature::firmware_ver_ld);
    int count = hid_get_feature_report(p->h, data.data(), data.size());
    if (count < 0) {
        return hid_failure(sdmk2::error::category::hid_get_feature_report_error, p->h);
    }
    if (count != impl::feature_report_max_length) {
        return std::unexpected(sdmk2::error(sdmk2::error::category::invalid_report_size));
    }

    if (data[1] != impl::getter_feature_report_firmware_ver_data_len) {
        return std::unexpected(sdmk2::error(sdmk2::error::category::invalid_report_size));
    }
    sdmk2::firmware_ver result {};
    result.checksum = data[2] + (data[3]<<8) + (data[4]<<16) + (data[5]<<24);
    result.ver = std::string(data.data()+6,data.data()+6+8);
    return result;
}


std::expected<sdmk2::firmware_ver,sdmk2::error> sdmk2::get_firmware_ver_ap2() {
    if (!p_) {
        return std::unexpected(sdmk2::error(sdmk2::error::category::invalid_sdmk2_object));
    }

    impl* p = static_cast<impl*>(p_);
    std::array<uint8_t,impl::feature_report_max_length> data {};
    data[0] = static_cast<uint8_t>(impl::get_feature::firmware_ver_ap2);
    int count = hid_get_feature_report(p->h, data.data(), data.size());
    if (count < 0) {
        return hid_failure(sdmk2::error::category::hid_get_feature_report_error, p->h);
    }
    if (count != impl::feature_report_max_length) {
        return std::unexpected(sdmk2::error(sdmk2::error::category::invalid_report_size));
    }

    if (data[1] != impl::getter_feature_report_firmware_ver_data_len) {
        return std::unexpected(sdmk2::error(sdmk2::error::category::invalid_report_size));
    }
    sdmk2::firmware_ver result {};
    result.checksum = data[2] + (data[3]<<8) + (data[4]<<16) + (data[5]<<24);
    result.ver = std::string(data.data()+6,data.data()+6+8);
    return result;
}


std::expected<sdmk2::firmware_ver,sdmk2::error> sdmk2::get_firmware_ver_ap1() {
    if (!p_) {
        return std::unexpected(sdmk2::error(sdmk2::error::category::invalid_sdmk2_object));
    }

    impl* p = static_cast<impl*>(p_);
    std::array<uint8_t,impl::feature_report_max_length> data {};
    data[0] = static_cast<uint8_t>(impl::get_feature::firmware_ver_ap1);
    int count = hid_get_feature_report(p->h, data.data(), data.size());
    if (count < 0) {
        return hid_failure(sdmk2::error::category::hid_get_feature_report_error, p->h);
    }
    if (count != impl::feature_report_max_length) {
        return std::unexpected(sdmk2::error(sdmk2::error::category::invalid_report_size));
    }

    if (data[1] != impl::getter_feature_report_firmware_ver_data_len) {
        return std::unexpected(sdmk2::error(sdmk2::error::category::invalid_report_size));
    }
    sdmk2::firmware_ver result {};
    result.checksum = data[2] + (data[3]<<8) + (data[4]<<16) + (data[5]<<24);
    result.ver = std::string(data.data()+6,data.data()+6+8);
    return result;
}


std::expected<std::string,sdmk2::error> sdmk2::get_serial_num() {
    if (!p_) {
        return std::unexpected(sdmk2::error(sdmk2::error::category::invalid_sdmk2_object));
    }

    impl* p = static_cast<impl*>(p_);
    std::array<uint8_t,impl::feature_report_max_length> data {};
    data[0] = static_cast<uint8_t>(impl::get_feature::serial_num);
    int count = hid_get_feature_report(p->h, data.data(), data.size());
    if (count < 0) {
        return hid_failure(sdmk2::error::category::hid_get_feature_report_error, p->h);
    }
    if (count != impl::feature_report_max_length) {
        return std::unexpected(sdmk2::error(sdmk2::error::category::invalid_report_size));
    }

    uint8_t len = data[1];
    if ((len != impl::serial_num_len_1 && len != impl::serial_num_len_2) || len + 2u > data.size()) {
        return std::unexpected(sdmk2::error(sdmk2::error::category::invalid_report_size));
    }
    return std::string(data.data()+2, data.data()+2+len);
}


// TODO:  Units are seconds
std::expected<int32_t,sdmk2::error> sdmk2::get_sleep_mode_duration() {
    if (!p_) {
        return std::unexpected(sdmk2::error(sdmk2::error::category::invalid_sdmk2_object));
    }

    impl* p = static_cast<impl*>(p_);
    std::array<uint8_t,impl::feature_report_max_length> data {};
    data[0] = static_cast<uint8_t>(impl::get_feature::sleep_mode_duration);
    int count = hid_get_feature_report(p->h, data.data(), data.size());
    if (count < 0) {
        return hid_failure(sdmk2::error::category::hid_get_feature_report_error, p->h);
    }
    if (count != impl::feature_report_max_length) {
        return std::unexpected(sdmk2::error(sdmk2::error::category::invalid_report_size));
    }

    if (data[1] != 4) {
        return std::unexpected(sdmk2::error(sdmk2::error::category::invalid_report_size));
    }

    int32_t duration = data[2] + (data[3]<<8) + (data[4]<<16) + (data[5]<<24);
    return duration;
}


std::expected<sdmk2::info,sdmk2::error> sdmk2::get_device_info() {
    if (!p_) {
        return std::unexpected(sdmk2::error(sdmk2::error::category::invalid_sdmk2_object));
    }

    impl* p = static_cast<impl*>(p_);
    std::array<uint8_t,impl::feature_report_max_length> data {};
    data[0] = static_cast<uint8_t>(impl::get_feature::unit_info);
    int count = hid_get_feature_report(p->h, data.data(), data.size());
    if (count < 0) {
        return hid_failure(sdmk2::error::category::hid_get_feature_report_error, p->h);
    }
    if (count != impl::feature_report_max_length) {
        return std::unexpected(sdmk2::error(sdmk2::error::category::invalid_report_size));
    }

    sdmk2::info result {
        .nrows = data[1],
        .ncols = data[2],
        .button_w = static_cast<uint16_t>(data[3] + (data[4]<<8)),
        .button_h = static_cast<uint16_t>(data[5] + (data[6]<<8)),
        .lcd_w = static_cast<uint16_t>(data[7] + (data[8]<<8)),
        .lcd_h = static_cast<uint16_t>(data[9] + (data[10]<<8)),
        .image_bpp = data[11],
        .image_color_scheme = data[12],
        .num_button_imgs = data[13],
        .num_lcd_imgs = data[14],
        .num_frames_demo = data[15],
    };

    return result;
}


std::expected<void,sdmk2::error> sdmk2::show_logo() {
    if (!p_) {
        return std::unexpected(sdmk2::error(sdmk2::error::category::invalid_sdmk2_object));
    }

    impl* p = static_cast<impl*>(p_);
    std::array<uint8_t,impl::feature_report_max_length> data {};
    data[0] = impl::setter_feature_report_id;
    data[1] = static_cast<uint8_t>(impl::set_feature::show_logo);
    return p->send_feature_report(data);
}


std::expected<void,sdmk2::error> sdmk2::fill_lcd(sdmk2::color c) {
    if (!p_) {
        return std::unexpected(sdmk2::error(sdmk2::error::category::invalid_sdmk2_object));
    }

    impl* p = static_cast<impl*>(p_);
    std::array<uint8_t,impl::feature_report_max_length> data {};
    data[0] = impl::setter_feature_report_id;
    data[1] = static_cast<uint8_t>(impl::set_feature::fill_lcd);
    data[2] = c.r;
    data[3] = c.g;
    data[4] = c.b;
    return p->send_feature_report(data);
}


std::expected<void,sdmk2::error> sdmk2::fill_key(int k, sdmk2::color c) {
    if (!p_) {
        return std::unexpected(sdmk2::error(sdmk2::error::category::invalid_sdmk2_object));
    }

    if (k<0 || k>14) {
        return std::unexpected(sdmk2::error(sdmk2::error::category::invalid_key_index));
    }
    impl* p = static_cast<impl*>(p_);
    std::array<uint8_t,impl::feature_report_max_length> data {};
    data[0] = impl::setter_feature_report_id;
    data[1] = static_cast<uint8_t>(impl::set_feature::fill_key);
    data[2] = static_cast<uint8_t>(k);
    data[3] = c.r;
    data[4] = c.g;
    data[5] = c.b;
    return p->send_feature_report(data);
}


std::expected<void,sdmk2::error> sdmk2::set_backlight_brightness(int b) {
    if (!p_) {
        return std::unexpected(sdmk2::error(sdmk2::error::category::invalid_sdmk2_object));
    }

    if (b<0 || b>0x64) {  // 0x64==100
        return std::unexpected(sdmk2::error(sdmk2::error::category::invalid_brightness));
    }
    impl* p = static_cast<impl*>(p_);
    std::array<uint8_t,impl::feature_report_max_length> data {};
    data[0] = impl::setter_feature_report_id;
    data[1] = static_cast<uint8_t>(impl::set_feature::backlight_brightness);
    data[2] = static_cast<uint8_t>(b);
    return p->send_feature_report(data);
}


std::expected<void,sdmk2::error> sdmk2::set_sleep_mode_duration(int32_t seconds) {
    if (!p_) {
        return std::unexpected(sdmk2::error(sdmk2::error::category::invalid_sdmk2_object));
    }

    if (seconds<0) {
        return std::unexpected(sdmk2::error(sdmk2::error::category::invalid_sleep_duration));
    }
    impl* p = static_cast<impl*>(p_);
    std::array<uint8_t,impl::feature_report_max_length> data {};
    data[0] = impl::setter_feature_report_id;
    data[1] = static_cast<uint8_t>(impl::set_feature::sleep_mode_duration);
    data[2] = seconds & (0x00'00'00'FFu);
    data[3] = (seconds & (0x00'00'FF'00u))>>8;
    data[4] = (seconds & (0x00'FF'00'00u))>>16;
    data[5] = (seconds & (0xFF'00'00'00u))>>24;
    return p->send_feature_report(data);
}


//
// Output reports
//
std::expected<void,sdmk2::error> sdmk2::set_full_screen_image(const full_screen_jpeg& image) {
    if (!p_) {
        return std::unexpected(sdmk2::error(sdmk2::error::category::invalid_sdmk2_object));
    }
    impl* p = static_cast<impl*>(p_);
    return p->write_image(impl::output_report::update_full_screen_image, 0, image.data());
}


std::expected<void,sdmk2::error> sdmk2::set_key_image(int k, const button_jpeg& image) {
    if (!p_) {
        return std::unexpected(sdmk2::error(sdmk2::error::category::invalid_sdmk2_object));
    }
    if (k<0 || k>14) {
        return std::unexpected(sdmk2::error(sdmk2::error::category::invalid_key_index));
    }
    impl* p = static_cast<impl*>(p_);
    return p->write_image(impl::output_report::update_key_image, static_cast<uint8_t>(k), image.data());
}


std::expected<void,sdmk2::error> sdmk2::set_background(int index, const full_screen_jpeg& image) {
    if (!p_) {
        return std::unexpected(sdmk2::error(sdmk2::error::category::invalid_sdmk2_object));
    }
    if (index<0 || index>0xFF) {
        return std::unexpected(sdmk2::error(sdmk2::error::category::invalid_background_index));
    }
    impl* p = static_cast<impl*>(p_);
    return p->write_image(impl::output_report::update_background, static_cast<uint8_t>(index), image.data());
}


//
// sdmk2::full_button_state
//
bool sdmk2::full_button_state::is_down(uint16_t state, int btn_num) {
    if (btn_num < 0 || btn_num > 14) {
        return false;
    }
    uint16_t btn = 0b0000'0000'0000'0001u << btn_num;
    return static_cast<bool>(state & btn);
}

bool sdmk2::full_button_state::is_up(uint16_t state, int btn_num) {
    if (btn_num < 0 || btn_num > 14) {
        return false;
    }
    uint16_t btn = 0b0000'0000'0000'0001u << btn_num;
    return !static_cast<bool>(state & btn);
}

std::expected<sdmk2::full_button_state,sdmk2::error> sdmk2::full_button_state::create(const input_report& r) {
    std::span<const uint8_t> payload = r.payload();
    if (r.report_id() != impl::input_report_report_id) {
        return std::unexpected(sdmk2::error(sdmk2::error::category::invalid_report_id));
    }
    if (r.command_id() != impl::input_report_command_id) {
        return std::unexpected(sdmk2::error(sdmk2::error::category::invalid_command_id));
    }
    if (payload.size() != 15) {
        return std::unexpected(sdmk2::error(sdmk2::error::category::invalid_report_size));
    }

    sdmk2::full_button_state bs {};
    for (const uint8_t btn : payload) {
        bs.s_ >>= 1;
        if (btn == 1) {
            bs.s_ |= 0b0100'0000'0000'0000u;
        } else if (btn != 0) {
            // The only documented valid values are 1 (down) or 0 (up).  Treat anything else as corrupted
            // and bail.
            return std::unexpected(sdmk2::error(sdmk2::error::category::invalid_button_state));
        }
    }
    return bs;
}

int sdmk2::full_button_state::num_down() const {
    return std::popcount(s_);
}

int sdmk2::full_button_state::num_up() const {
    return 15-num_down();
}

int sdmk2::full_button_state::is_down(int btn_num) const {
    return sdmk2::full_button_state::is_down(s_,btn_num);
}

int sdmk2::full_button_state::is_up(int btn_num) const {
    return sdmk2::full_button_state::is_up(s_,btn_num);
}

bool sdmk2::full_button_state::down_pred::operator()(int i) const {
    return full_button_state::is_down(state, i);
}

bool sdmk2::full_button_state::up_pred::operator()(int i) const {
    return full_button_state::is_up(state, i);
}

sdmk2::full_button_state::down_button_view sdmk2::full_button_state::down_buttons() const
{
    return sdmk2::full_button_state::down_button_view{std::views::iota(0, 15), sdmk2::full_button_state::down_pred{s_}};
}

sdmk2::full_button_state::up_button_view sdmk2::full_button_state::up_buttons() const
{
    return sdmk2::full_button_state::up_button_view{std::views::iota(0, 15), sdmk2::full_button_state::up_pred{s_}};
}










