/*
 * font-test.cpp
 *
 *  Created on: 21 jun 2015
 *      Author: Mattias Larsson Sköld
 */

#include "matgui/bitmapfont.h"
#include "mls-unit-test/unittest.h"
#include <iostream>
#include <map>
#include <string>

using namespace matgui;

namespace matgui {
extern std::map<char, BitmapFontData> fontBitmap;
extern std::map<std::string, BitmapFontData> multiCharacterFontBitmap;
} // namespace matgui

namespace {

BitmapFontData apData("xx\nxx\n");
BitmapFontData bepData("xx\nxx\n");

} // namespace

TEST_SUIT_BEGIN(MatguiFont)

TEST_CASE("concat chars") {
    auto a = getFontDataVector("a");
    auto b = getFontDataVector("b");
    auto ab = getFontDataVector("ab");

    ASSERT_GT(a.width, 0);
    ASSERT_GT(b.width, 0);
    ASSERT_GT(ab.width, 0);
    ASSERT_EQ(a.width + b.width, ab.width);

    ASSERT_GT(a.height, 1);

    auto abcd = getFontDataVector("abcdefg");
}

TEST_CASE("utf-8 chars") {
    auto ae = getFontDataVector("ö");
}

TEST_CASE("unknown characters are not stored") {
    auto singleCount = fontBitmap.size();
    auto multiCount = multiCharacterFontBitmap.size();

    // Text from the user, for example typed in a TextEntry
    auto text = std::string{"\x01\x02\x7f"};
    for (int i = 0; i < 100; ++i) {
        text += "\xe4\xb8";
        text += static_cast<char>(0x80 + i % 64);
        text += std::string(static_cast<size_t>(i / 64 + 1), '\x80');
    }
    auto data = getFontDataVector(text);

    ASSERT_EQ(fontBitmap.size(), singleCount);
    ASSERT_EQ(multiCharacterFontBitmap.size(), multiCount);
}

TEST_SUIT_END
