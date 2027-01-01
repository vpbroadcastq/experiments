#pragma once
#include <cstddef>
#include <cstdint>
#include <vector>

namespace testutils {

// A solid gray 480 x 272 baseline JPEG small enough for a single HID report.
std::vector<uint8_t> gray_screen_jpeg();

// Pad with JPEG comments. Padding requires at least four bytes.
std::vector<uint8_t> gray_screen_jpeg(std::size_t size);

} // namespace testutils
