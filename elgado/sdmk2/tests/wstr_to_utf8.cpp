#include <gtest/gtest.h>
#include <sdmk2/utils.h>
#include <string>
#include <string_view>


TEST(WstrToUtf8, EmptyInput) {
    EXPECT_TRUE(wstr_to_utf8(std::wstring_view{}).empty());
}


TEST(WstrToUtf8, PreservesAscii) {
    EXPECT_EQ(wstr_to_utf8(L"Stream Deck MK.2\n"), "Stream Deck MK.2\n");
}


TEST(WstrToUtf8, PreservesEmbeddedNullAndRespectsViewLength) {
    std::wstring_view input(L"A\0Bextra", 3);
    EXPECT_EQ(wstr_to_utf8(input), std::string("A\0B", 3));
}


TEST(WstrToUtf8, EncodesUtf8LengthBoundaries) {
    EXPECT_EQ(wstr_to_utf8(L"\x7F\x80"), "\x7F\xC2\x80");
    EXPECT_EQ(wstr_to_utf8(L"\x7FF\x800"), "\xDF\xBF\xE0\xA0\x80");
    EXPECT_EQ(wstr_to_utf8(L"\xFFFF\U00010000"), "\xEF\xBF\xBF\xF0\x90\x80\x80");
    EXPECT_EQ(wstr_to_utf8(L"\U0010FFFF"), "\xF4\x8F\xBF\xBF");
}


TEST(WstrToUtf8, EncodesMixedCharacterWidths) {
    EXPECT_EQ(wstr_to_utf8(L"A\u00E9\u20AC\U0001F600!"),
              "A\xC3\xA9\xE2\x82\xAC\xF0\x9F\x98\x80!");
}


TEST(WstrToUtf8, PreservesValuesAdjacentToSurrogateRange) {
    EXPECT_EQ(wstr_to_utf8(L"\xD7FF\xE000"), "\xED\x9F\xBF\xEE\x80\x80");
}


TEST(WstrToUtf8, ReplacesIsolatedSurrogatesAndKeepsFollowingText) {
    EXPECT_EQ(wstr_to_utf8(L"\xDC00-A-\xD800!\xDBFF"),
              "\xEF\xBF\xBD-A-\xEF\xBF\xBD!\xEF\xBF\xBD");
}


TEST(WstrToUtf8, CombinesSurrogatesOnlyInUtf16) {
    std::wstring_view input = L"\xD83D\xDE00";
    if constexpr (sizeof(wchar_t) == 2) {
        EXPECT_EQ(wstr_to_utf8(input), "\xF0\x9F\x98\x80");
    } else {
        EXPECT_EQ(wstr_to_utf8(input), "\xEF\xBF\xBD\xEF\xBF\xBD");
    }
}


TEST(WstrToUtf8, ReplacesValuesAboveUnicodeMaximum) {
    if constexpr (sizeof(wchar_t) != 4) {
        GTEST_SKIP() << "Requires 32-bit wchar_t";
    }
    std::wstring input {static_cast<wchar_t>(0x110000), L'!', static_cast<wchar_t>(-1)};
    EXPECT_EQ(wstr_to_utf8(input), "\xEF\xBF\xBD!\xEF\xBF\xBD");
}


