#include <cstdint>
#include <print>
#include <string>
#include <string_view>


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










