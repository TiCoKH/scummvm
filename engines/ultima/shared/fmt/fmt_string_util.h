/* ScummVM - Graphic Adventure Engine
 *
 * ScummVM is the legal property of its developers, whose names
 * are too numerous to list here. Please refer to the COPYRIGHT
 * file distributed with this source distribution.
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 *
 */


#ifndef ULTIMA_SHARED_FMT_FMT_STRING_UTIL_H
#define ULTIMA_SHARED_FMT_FMT_STRING_UTIL_H

#include "common/str.h"

namespace Ultima {
namespace Shared {

/**
 * Convert a UTF-8 string from FMTownsResources to the raw byte sequence
 * expected by the text renderer of the games.
 *
 * Encoding rules:
 *   - ASCII bytes (0x00-0x7F) pass through unchanged.
 *   - Standard UTF-8 multibyte sequences are converted to Shift-JIS.
 *   - PUA codepoints U+E000..U+E0FF (UTF-8: EE 80 80 .. EE 83 BF) are
 *     emitted as the two-byte custom-font sequence 0xEB 0xNN, where NN is
 *     the low byte of the codepoint (U+E01A -> 0xEB 0x1A).
 */
Common::String fmtUtf8ToSjis(const char *utf8);

/**
 * Put new lines between the words of an English text. The original breaks
 * lines after any character, which only suits Japanese.
 * @param column	Where the text starts. Returns where it ends.
 */
Common::String wrapWords(const Common::String &text, int columns, int &column);

} // End of namespace Shared
} // End of namespace Ultima

#endif
