#include "utils.h"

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

} // namespace testutils
