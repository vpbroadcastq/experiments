#include "utils.h"
#include <algorithm>
#include <stdexcept>

namespace testutils {

std::vector<uint8_t> gray_screen_jpeg() {
    std::vector<uint8_t> bytes {0xFF, 0xD8, 0xFF, 0xDB, 0, 67, 0};
    bytes.insert(bytes.end(), 64, 1); // Quantization table
    bytes.insert(bytes.end(), {
        0xFF, 0xC0, 0, 11, 8, 1, 16, 1, 224, 1, 1, 0x11, 0, // Grayscale frame
        0xFF, 0xC4, 0, 38, 0, 1  // DC table with a single one-bit code
    });
    bytes.insert(bytes.end(), 16, 0);
    bytes.insert(bytes.end(), {0x10, 1}); // AC table with a single one-bit code
    bytes.insert(bytes.end(), 16, 0);
    bytes.insert(bytes.end(), {0xFF, 0xDA, 0, 8, 1, 1, 0, 0, 63, 0});
    bytes.insert(bytes.end(), 510, 0); // 60 x 34 blocks, two zero bits per block
    bytes.insert(bytes.end(), {0xFF, 0xD9});
    return bytes;
}

// Insert JPEG comments after the start marker to reach a specific transfer size
// without changing the image. Each comment includes a marker and a 16-bit length.
std::vector<uint8_t> gray_screen_jpeg(std::size_t size) {
    const std::vector<uint8_t> jpeg = gray_screen_jpeg();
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

} // namespace testutils
