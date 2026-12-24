#include "utils.h"
#include <algorithm>
#include <cstdint>
#include <print>
#include <string>
#include <string_view>
#include <vector>
#include <filesystem>
#include <fstream>
#include <limits>
#include <optional>


std::string wstr_to_utf8(std::wstring_view wstr) {
    if (wstr.empty()) {
        return {};
    }

    std::string result;
    result.reserve(wstr.size()); // Minimum 1 byte per code unit
    if constexpr (sizeof(wchar_t) == 2) {
        // Windows (UTF-16)
        for (std::size_t i = 0; i < wstr.size(); ++i) {
            uint32_t cp = static_cast<uint16_t>(wstr[i]);
            if (cp >= 0xD800 && cp <= 0xDBFF && i+1 < wstr.size()) {
                auto low = static_cast<uint16_t>(wstr[i+1]);
                if (low >= 0xDC00 && low <= 0xDFFF) {
                    cp = 0x10000 + ((cp - 0xD800) << 10) + (low - 0xDC00);
                    ++i;
                }
            }

            if (cp <= 0x7F) {
                result.push_back(static_cast<char>(cp));
            } else if (cp <= 0x7FF) {
                result.push_back(static_cast<char>(0xC0 | ((cp >> 6) & 0x1F)));
                result.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
            } else if (cp <= 0xFFFF) {
                // Replace unpaired UTF-16 surrogates with U+FFFD
                if (cp >= 0xD800 && cp <= 0xDFFF) {
                    cp = 0xFFFD;
                }
                result.push_back(static_cast<char>(0xE0 | ((cp >> 12) & 0x0F)));
                result.push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3F)));
                result.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
            } else {
                result.push_back(static_cast<char>(0xF0 | ((cp >> 18) & 0x07)));
                result.push_back(static_cast<char>(0x80 | ((cp >> 12) & 0x3F)));
                result.push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3F)));
                result.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
            }
        }
    } else if constexpr (sizeof(wchar_t) == 4) {
        // Linux & macOS (UTF-32)
        for (wchar_t wc : wstr) {
            auto cp = static_cast<uint32_t>(wc);
            if (cp <= 0x7F) {
                result.push_back(static_cast<char>(cp));
            } else if (cp <= 0x7FF) {
                result.push_back(static_cast<char>(0xC0 | ((cp >> 6) & 0x1F)));
                result.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
            } else if (cp <= 0xFFFF) {
                // Replace invalid UTF-16 surrogates if present with U+FFFD
                if (cp >= 0xD800 && cp <= 0xDFFF) {
                    cp = 0xFFFD;
                }
                result.push_back(static_cast<char>(0xE0 | ((cp >> 12) & 0x0F)));
                result.push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3F)));
                result.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
            } else if (cp <= 0x10FFFF) {
                result.push_back(static_cast<char>(0xF0 | ((cp >> 18) & 0x07)));
                result.push_back(static_cast<char>(0x80 | ((cp >> 12) & 0x3F)));
                result.push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3F)));
                result.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
            } else {
                // Invalid code point -> U+FFFD replacement character
                result.append("\xEF\xBF\xBD");
            }
        }
    }
    
    return result;
}


std::optional<std::vector<uint8_t>> read_file(const std::filesystem::path& f) {
    std::error_code ec {};
    if (!std::filesystem::is_regular_file(f,ec)) {
        return {};
    }
    std::ifstream file(f, std::ios::binary | std::ios::ate);
    if (!file) {
        return {};
    }

    std::streamoff size = file.tellg();
    std::vector<uint8_t> dest;
    if (size < 0 || static_cast<uintmax_t>(size) > dest.max_size()
            || size > std::numeric_limits<std::streamsize>::max()) {
        return {};
    }
    dest.resize(static_cast<std::size_t>(size));
    file.seekg(0);
    if (size && !file.read(reinterpret_cast<char*>(dest.data()), size)) {
        return {};
    }
    return dest;
}


namespace {
uint16_t read_be16(std::span<const uint8_t> data) {
    return static_cast<uint16_t>((data[0] << 8) | data[1]);
}

struct jpeg_frame {
    jpeg_dimensions dimensions {};
    std::array<uint8_t,256> quant_id {};
    std::array<int,256> sampling {};
    int max_h {};
    int max_v {};
};

struct jpeg_parse_state {
    std::array<bool,4> quant {};
    std::array<bool,2> dc {};
    std::array<bool,2> ac {};
    std::array<bool,256> pending {};
    int num_components_remaining {};
    uint16_t restart_interval {};
};

class jpeg_parser {
    std::optional<const jpeg_frame> frame_;
    jpeg_parse_state state {};

public:
    is_jpeg_result parse(std::span<const uint8_t> image);

private:
    std::optional<std::span<const uint8_t>> skip_scan_data(
            std::span<const uint8_t> data, std::size_t min_bytes) const;
    bool read_quant_tables(std::span<const uint8_t> data);
    bool read_huffman_tables(std::span<const uint8_t> data);
    bool read_frame(std::span<const uint8_t> data);
    std::optional<std::size_t> read_scan(std::span<const uint8_t> data);
};


bool jpeg_parser::read_quant_tables(std::span<const uint8_t> data) {
    if (data.empty() || data.size()%65 != 0) {
        return false;
    }
    while (!data.empty()) {
        // One selector and 64 nonzero 8-bit coefficients per table.
        if (data[0] >= state.quant.size() || std::ranges::contains(data.subspan(1,64), 0)) {
            return false;
        }
        state.quant[data[0]] = true;
        data = data.subspan(65);
    }
    return true;
}


bool jpeg_parser::read_huffman_tables(std::span<const uint8_t> data) {
    if (data.empty()) {
        return false;
    }
    while (!data.empty()) {
        if (data.size() < 17 || (data[0] & 0xEE) != 0) {
            return false;
        }
        bool is_ac = (data[0] & 0x10) != 0;
        int id = data[0] & 1;
        std::size_t count {};
        int available = 1;
        for (uint8_t n : data.subspan(1,16)) {
            // JPEG reserves the all-ones code at each bit length.
            available = 2*available - n;
            if (available <= 0) {
                return false;
            }
            count += n;
        }
        data = data.subspan(17);
        if (count == 0 || count > 256 || count > data.size()) {
            return false;
        }
        for (uint8_t symbol : data.first(count)) {
            if (!is_ac && symbol > 11) {
                return false;
            }
            if (is_ac && ((symbol & 0x0F) > 10
                    || ((symbol & 0x0F) == 0 && symbol != 0 && symbol != 0xF0))) {
                return false;
            }
        }
        if (is_ac) {
            state.ac[id] = true;
        } else {
            state.dc[id] = true;
        }
        data = data.subspan(count);
    }
    return true;
}


bool jpeg_parser::read_frame(std::span<const uint8_t> data) {
    if (frame_ || data.size() < 6 || data[0] != 8
            || data[5] == 0 || data.size() != 6u + 3u*data[5]) {
        return false;
    }
    jpeg_frame parsed {};
    parsed.dimensions.height = read_be16(data.subspan(1));
    parsed.dimensions.width = read_be16(data.subspan(3));
    if (!parsed.dimensions.width || !parsed.dimensions.height) {
        return false;
    }
    state.num_components_remaining = data[5];
    for (data = data.subspan(6); !data.empty(); data = data.subspan(3)) {
        uint8_t id = data[0];
        int h = data[1] >> 4;
        int v = data[1] & 0x0F;
        if (state.pending[id] || h<1 || h>4 || v<1 || v>4 || data[2] >= state.quant.size()) {
            return false;
        }
        state.pending[id] = true;
        parsed.quant_id[id] = data[2];
        parsed.sampling[id] = data[1];
        parsed.max_h = std::max(parsed.max_h,h);
        parsed.max_v = std::max(parsed.max_v,v);
    }
    frame_.emplace(parsed);
    return true;
}


std::optional<std::size_t> jpeg_parser::read_scan(std::span<const uint8_t> data) {
    if (!frame_ || data.empty() || data[0] == 0 || data[0] > 4 || data.size() != 4u + 2u*data[0]) {
        return {};
    }
    int blocks = 0;
    for (int i = 0; i < data[0]; ++i) {
        uint8_t id = data[1+2*i];
        int d = data[2+2*i] >> 4;
        int a = data[2+2*i] & 0x0F;
        if (!state.pending[id] || !state.quant[frame_->quant_id[id]]
                || d>1 || a>1 || !state.dc[d] || !state.ac[a]) {
            return {};
        }
        state.pending[id] = false;
        blocks += (frame_->sampling[id] >> 4) * (frame_->sampling[id] & 0x0F);
        --state.num_components_remaining;
    }
    // Each 8x8 block needs at least one DC bit and one AC bit.
    // A non-interleaved scan has just one block per coded unit.
    int width = frame_->dimensions.width;
    int height = frame_->dimensions.height;
    if (data[0] == 1) {
        width *= frame_->sampling[data[1]] >> 4;
        height *= frame_->sampling[data[1]] & 0x0F;
        blocks = 1;
    } else if (blocks > 10) {
        return {};
    }
    int columns = (width + 8*frame_->max_h - 1)/(8*frame_->max_h);
    int rows = (height + 8*frame_->max_v - 1)/(8*frame_->max_v);
    // Baseline scans cover all 64 coefficients in a single pass.
    std::span<const uint8_t> params = data.last(3);
    if (params[0] != 0 || params[1] != 63 || params[2] != 0) {
        return {};
    }
    return (columns*rows*blocks + 3)/4;
}


// Leave the next marker for the outer segment loop.
std::optional<std::span<const uint8_t>> jpeg_parser::skip_scan_data(std::span<const uint8_t> data, std::size_t min_bytes) const {
    bool has_data = false;
    std::size_t count {};
    int restart = 0;
    while (!data.empty()) {
        if (data[0] != 0xFF) {
            has_data = true;
            ++count;
            data = data.subspan(1);
            continue;
        }
        if (data.size() < 2) {
            return {};
        }
        if (data[1] == 0x00) { // Stuffed 0xFF byte
            has_data = true;
            ++count;
        } else if (data[1] == 0xFF) { // Marker padding
            if (data.size() < 3 || data[2] == 0x00) {
                return {};
            }
            data = data.subspan(1);
            continue;
        } else if (data[1] >= 0xD0 && data[1] <= 0xD7) {
            if (!state.restart_interval || !has_data || data[1] != 0xD0 + restart) {
                return {};
            }
            restart = (restart+1)%8;
            has_data = false;
        } else {
            if (!has_data || count < min_bytes) {
                return {};
            }
            return data;
        }
        data = data.subspan(2);
    }
    return {};
}


is_jpeg_result jpeg_parser::parse(std::span<const uint8_t> image) {
    if (image.size() < 4 || image[0] != 0xFF || image[1] != 0xD8) {
        return {};
    }
    image = image.subspan(2);
    while (image.size() >= 2 && image[0] == 0xFF) {
        if (image[1] == 0xFF) {
            image = image.subspan(1);
            continue;
        }
        uint8_t marker = image[1];
        image = image.subspan(2);
        if (marker == 0xD9) { // EOI
            if (!image.empty() || !frame_ || state.num_components_remaining != 0) {
                return {};
            }
            return {.is_valid=true, .dimensions=frame_->dimensions};
        }

        // The length includes its own two bytes but excludes the marker.
        if (image.size() < 2) {
            return {};
        }
        uint16_t length = read_be16(image);
        if (length < 2 || length > image.size()) {
            return {};
        }
        std::span<const uint8_t> data = image.subspan(2, length-2);
        image = image.subspan(length);
        switch (marker) {
        case 0xDB: // DQT
            if (!read_quant_tables(data)) return {};
            break;
        case 0xC4: // DHT
            if (!read_huffman_tables(data)) return {};
            break;
        case 0xC0: // SOF0
            if (!read_frame(data)) return {};
            break;
        case 0xDD: // DRI
            if (data.size() != 2) return {};
            state.restart_interval = read_be16(data);
            break;
        case 0xDA: { // SOS
            std::optional<std::size_t> min_bytes = read_scan(data);
            if (!min_bytes) {
                return {};
            }
            std::optional<std::span<const uint8_t>> remaining = skip_scan_data(image, *min_bytes);
            if (!remaining) {
                return {};
            }
            image = *remaining;
            break;
        }
        default:
            // Skip application-specific metadata and comments only.
            if ((marker < 0xE0 || marker > 0xEF) && marker != 0xFE) {
                return {};
            }
        }
    }
    return {};
}
}


is_jpeg_result is_valid_jpeg(std::span<const uint8_t> image) {
    return jpeg_parser{}.parse(image);
}





