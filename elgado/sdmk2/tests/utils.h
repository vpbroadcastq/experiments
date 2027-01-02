#pragma once
#include <cstddef>
#include <cstdint>
#include <vector>

namespace testutils {

// A solid gray 480 x 272 baseline JPEG small enough for a single HID report.
std::vector<uint8_t> gray_screen_jpeg();

// A solid gray 72 x 72 baseline JPEG for a single key.
std::vector<uint8_t> gray_button_jpeg();

// Pad with JPEG comments. Padding requires at least four bytes.
std::vector<uint8_t> gray_screen_jpeg(std::size_t size);
std::vector<uint8_t> gray_button_jpeg(std::size_t size);

} // namespace testutils
