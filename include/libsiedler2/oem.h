// Copyright (C) 2005 - 2021 Settlers Freaks (sf-team at siedler25.org)
//
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include <string>

namespace libsiedler2 {
/// Convert a string from ANSI (Windows-1252) to OEM (CP437).
/// Characters that don't exist in OEM become a similar one or '\0'
std::string AnsiToOem(const std::string& from);

/// Convert a string from OEM (CP437) to ANSI (Windows-1252).
/// Characters that don't exist in ANSI become '\0'
std::string OemToAnsi(const std::string& from);

/// Convert a string from OEM (CP437) to UTF-8. All characters are kept
std::string OemToUtf8(const std::string& from);

/// Convert a string from UTF-8 to OEM (CP437).
/// Characters that don't exist in OEM become a similar one or '?'.
/// Invalid UTF-8 becomes '?' too, sometimes together with the next character
std::string Utf8ToOem(const std::string& from);
} // namespace libsiedler2
