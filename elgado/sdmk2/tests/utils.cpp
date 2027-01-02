#include "utils.h"
#include <algorithm>
#include <stdexcept>

namespace testutils {

static std::vector<uint8_t> gray_jpeg(uint16_t width, uint16_t height) {
    std::vector<uint8_t> bytes {0xFF, 0xD8, 0xFF, 0xDB, 0, 67, 0};
    bytes.insert(bytes.end(), 64, 1); // Quantization table
    bytes.insert(bytes.end(), {
        0xFF, 0xC0, 0, 11, 8, // Grayscale frame
        static_cast<uint8_t>(height >> 8), static_cast<uint8_t>(height),
        static_cast<uint8_t>(width >> 8), static_cast<uint8_t>(width),
        1, 1, 0x11, 0,
        0xFF, 0xC4, 0, 38, 0, 1  // DC table with a single one-bit code
    });
    bytes.insert(bytes.end(), 16, 0);
    bytes.insert(bytes.end(), {0x10, 1}); // AC table with a single one-bit code
    bytes.insert(bytes.end(), 16, 0);
    bytes.insert(bytes.end(), {0xFF, 0xDA, 0, 8, 1, 1, 0, 0, 63, 0});
    // Each 8 x 8 block uses two zero bits. Fill unused bits in the last byte with ones.
    const std::size_t num_blocks = ((width + 7) / 8) * ((height + 7) / 8);
    bytes.insert(bytes.end(), num_blocks / 4, 0);
    if (num_blocks % 4 != 0) {
        bytes.push_back(static_cast<uint8_t>(0xFFu >> (2 * (num_blocks % 4))));
    }
    bytes.insert(bytes.end(), {0xFF, 0xD9});
    return bytes;
}

std::vector<uint8_t> gray_screen_jpeg() {
    return gray_jpeg(480, 272);
}

std::vector<uint8_t> gray_button_jpeg() {
    return gray_jpeg(72, 72);
}

// Insert JPEG comments after the start marker to reach a specific transfer size
// without changing the image. Each comment includes a marker and a 16-bit length.
static std::vector<uint8_t> pad_jpeg(const std::vector<uint8_t>& jpeg, std::size_t size) {
    if (size == jpeg.size()) {
        return jpeg;
    }
    if (size < jpeg.size() + 4) {
        throw std::invalid_argument("Requested size cannot hold a JPEG comment");
    }
    std::vector<uint8_t> bytes;
    bytes.reserve(size);
    bytes.insert(bytes.end(), jpeg.begin(), jpeg.begin()+2);
    std::size_t extra = size - jpeg.size();
    while (extra > 0) {
        std::size_t segment = std::min<std::size_t>(extra, 65537);
        if (extra > segment && extra - segment < 4) {
            segment = extra - 4;
        }
        const uint16_t length = static_cast<uint16_t>(segment - 2);
        bytes.insert(bytes.end(), {0xFF, 0xFE, static_cast<uint8_t>(length >> 8), static_cast<uint8_t>(length)});
        bytes.insert(bytes.end(), segment - 4, ' ');
        extra -= segment;
    }
    bytes.insert(bytes.end(), jpeg.begin()+2, jpeg.end());
    return bytes;
}

std::vector<uint8_t> gray_screen_jpeg(std::size_t size) {
    return pad_jpeg(gray_screen_jpeg(), size);
}

std::vector<uint8_t> gray_button_jpeg(std::size_t size) {
    return pad_jpeg(gray_button_jpeg(), size);
}

} // namespace testutils
