#pragma once
#include <string>
#include <string_view>
#include <concepts>
#include <type_traits>
#include <ranges>
#include <vector>
#include <optional>
#include <filesystem>

std::string wstr_to_utf8(std::wstring_view wstr);


inline constexpr std::array<char,16> int2hex {'0', '1', '2', '3', '4', '5', '6', '7', '8', '9',
                                              'A', 'B', 'C', 'D', 'E', 'F'};

extern int a;




/*
template<std::ranges::range R>
concept RangeHas8BitValueType = requires(R r) {
    //using ValueType = decltype(std::ranges::begin(r))::value_type;
    sizeof(decltype(std::ranges::begin(r))::value_type) == 1
    && std::is_integral_v<typename decltype(std::ranges::begin(r))::value_type>;
};
*/

template<typename OIt, std::ranges::range R>
    //requires(R r) {std::ranges::begin(r)}
OIt to_hex(OIt out, R r, char sep) {
    bool first {true};
    for (auto v : r) {
        if (!first) {
            *out = sep;
            ++out;
        } else {
            first = false;
        }
        int low = (0x0Fu & v);
        int high = ((0xF0u & v)>>4);
        *out = int2hex[high];
        ++out;
        *out = int2hex[low];
        ++out;
    }
    return out;
}



std::optional<std::vector<uint8_t>> read_file(std::filesystem::path f);


