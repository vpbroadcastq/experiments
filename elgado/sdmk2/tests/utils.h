#pragma once
#include <cstdint>
#include <vector>

namespace testutils {

// A solid gray 480 x 272 baseline JPEG small enough for a single HID report.
std::vector<uint8_t> gray_screen_jpeg();

} // namespace testutils
