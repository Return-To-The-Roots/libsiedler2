// Copyright (C) 2005 - 2026 Settlers Freaks (sf-team at siedler25.org)
//
// SPDX-License-Identifier: GPL-2.0-or-later

#include "libsiedler2/oem.h"
#include "s25util/utf8.h"
#include <boost/test/unit_test.hpp>
#include <string>

BOOST_AUTO_TEST_SUITE(OemConversion)

BOOST_AUTO_TEST_CASE(ConvertsAsciiUnchanged)
{
    const std::string input = "Hello World 123!";
    BOOST_TEST(libsiedler2::AnsiToOem(input) == input);
    BOOST_TEST(libsiedler2::OemToAnsi(input) == input);
    BOOST_TEST(libsiedler2::OemToUtf8(input) == input);
    BOOST_TEST(libsiedler2::Utf8ToOem(input) == input);
}

BOOST_AUTO_TEST_CASE(ConvertsEmptyString)
{
    BOOST_TEST(libsiedler2::AnsiToOem("").empty());
    BOOST_TEST(libsiedler2::OemToAnsi("").empty());
    BOOST_TEST(libsiedler2::OemToUtf8("").empty());
    BOOST_TEST(libsiedler2::Utf8ToOem("").empty());
}

BOOST_AUTO_TEST_CASE(ConvertsHighAnsiChars)
{
    std::string input;
    for(int c = 128; c < 256; ++c)
        input.push_back(static_cast<char>(c));

    const std::string oem = libsiedler2::AnsiToOem(input);
    BOOST_TEST_REQUIRE(oem.size() == input.size());

    const std::string back = libsiedler2::OemToAnsi(oem);
    BOOST_TEST_REQUIRE(back.size() == input.size());

    for(size_t i = 0; i < input.size(); ++i)
    {
        // chars mapped to <128 don't round-trip - lossy table
        if(static_cast<uint8_t>(oem[i]) >= 128)
            BOOST_TEST(back[i] == input[i]);
    }
}

BOOST_AUTO_TEST_CASE(ConvertsMixedString)
{
    const std::string input = "Test \xC4\xD6\xDC\xDF chars";
    const std::string oem = libsiedler2::AnsiToOem(input);
    BOOST_TEST_REQUIRE(oem.size() == input.size());

    const std::string back = libsiedler2::OemToAnsi(oem);
    BOOST_TEST(back == input);
}

BOOST_AUTO_TEST_CASE(ConvertsSpecificChars)
{
    BOOST_TEST(static_cast<uint8_t>(libsiedler2::AnsiToOem("\xC4")[0]) == 0x8E);
    BOOST_TEST(static_cast<uint8_t>(libsiedler2::AnsiToOem("\xD6")[0]) == 0x99);
    BOOST_TEST(static_cast<uint8_t>(libsiedler2::AnsiToOem("\xDC")[0]) == 0x9A);
    BOOST_TEST(static_cast<uint8_t>(libsiedler2::AnsiToOem("\xDF")[0]) == 0xE1);
    BOOST_TEST(static_cast<uint8_t>(libsiedler2::OemToAnsi("\x80")[0]) == 0xC7);
    // The euro sign doesn't exist in OEM
    BOOST_TEST(static_cast<uint8_t>(libsiedler2::AnsiToOem("\x80")[0]) == 0);
    // The block character doesn't exist in ANSI
    BOOST_TEST(static_cast<uint8_t>(libsiedler2::OemToAnsi("\xDB")[0]) == 0);
}

BOOST_AUTO_TEST_CASE(ConvertsAllOemCharsToUtf8AndBack)
{
    std::string input;
    for(int c = 0; c < 256; ++c)
        input.push_back(static_cast<char>(c));

    const std::string utf8 = libsiedler2::OemToUtf8(input);
    BOOST_TEST(s25util::isValidUTF8(utf8));
    BOOST_TEST(s25util::utf8to32(utf8).size() == input.size());
    BOOST_TEST(libsiedler2::Utf8ToOem(utf8) == input);
}

BOOST_AUTO_TEST_CASE(ConvertsSpecificCharsToUtf8)
{
    // A, O and U umlaut and sharp s
    BOOST_TEST(libsiedler2::OemToUtf8("\x8E\x99\x9A\xE1") == "\xC3\x84\xC3\x96\xC3\x9C\xC3\x9F");
    // The Greek alpha and the block character don't exist in ANSI
    BOOST_TEST(libsiedler2::OemToUtf8("\xE0\xDB") == "\xCE\xB1\xE2\x96\x88");
}

BOOST_AUTO_TEST_CASE(ReplacesMissingAndInvalidChars)
{
    // A with tilde becomes A, as with AnsiToOem
    BOOST_TEST(libsiedler2::Utf8ToOem("\xC3\x83") == "A");
    BOOST_TEST(libsiedler2::AnsiToOem("\xC3") == "A");
    // The letter thorn, the euro sign and an emoji have no similar character
    BOOST_TEST(libsiedler2::Utf8ToOem("1\xC3\x9E 2\xE2\x82\xAC 3\xF0\x9F\x98\x80") == "1? 2? 3?");
    // 0x80 to 0x9F are control characters in UTF-32, but mostly printable ones in ANSI
    BOOST_TEST(libsiedler2::Utf8ToOem("\xC2\x91") == "?");
    // AnsiToOem turns the section sign into a control character
    BOOST_TEST(libsiedler2::Utf8ToOem("\xC2\xA7") == "?");
    // Invalid UTF-8, here an ANSI umlaut
    BOOST_TEST(libsiedler2::Utf8ToOem("Test\xC4") == "Test?");
}

BOOST_AUTO_TEST_SUITE_END()
