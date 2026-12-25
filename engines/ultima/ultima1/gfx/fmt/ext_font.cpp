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

#include "ultima/ultima1/gfx/fmt/ext_font.h"

#include "common/endian.h"
#include "common/file.h"
#include "common/textconsole.h"

namespace Ultima {
namespace Ultima1 {
namespace Gfx {

// Characters shown by the glyphs, starting at 0xEB40. Spaces are symbols
// (moon phases, wait cursor) and '1'..'3' after '0' are Roman numerals.
static const char GLYPH_ASCII[] =
	"ABCDEFGHIJKLMNOPQRSTUVWXYZ"
	"abcdefghijklmnopqrstuvwxyz"
	"!?1234567890"
	"123"
	"            "
	"\".,()&";

ExtFont::ExtFont() : _glyphs(), _loaded(false) {
}

bool ExtFont::load(const Common::Path &fileName) {
	// Record: 00 00 35, JIS code (big-endian), glyph, padding
	const uint kRecordSize = 48;
	const uint kCodeOffset = 3;
	const uint kGlyphOffset = 5;

	_loaded = false;
	Common::File f;
	if (!f.open(fileName))
		return false;

	for (uint i = 0; i < kGlyphCount; ++i) {
		byte record[kRecordSize];
		const uint16 jis = ((0x75 + i / 94) << 8) | (0x21 + i % 94);
		if (f.read(record, kRecordSize) != kRecordSize ||
				READ_BE_UINT24(record) != 0x35 ||
				READ_BE_UINT16(record + kCodeOffset) != jis) {
			warning("ExtFont::load(): Invalid record %u in '%s'", i,
				fileName.toString().c_str());
			return false;
		}
		memcpy(_glyphs[i], record + kGlyphOffset, kGlyphBytes);
	}

	_loaded = true;
	return true;
}

const byte *ExtFont::getGlyph(uint16 code) const {
	const int index = glyphIndex(code);
	return (_loaded && index >= 0) ? _glyphs[index] : nullptr;
}

uint16 ExtFont::fromAscii(char ch) {
	if (ch >= 'A' && ch <= 'Z')
		return 0xeb40 + (ch - 'A');
	if (ch >= '1' && ch <= '9')
		return 0xeb76 + (ch - '1');

	switch (ch) {
	case '0':
		return 0xeb80;
	case '!':
		return 0xeb74;
	case '?':
		return 0xeb75;
	// Standard full-width characters
	case ' ':
		return 0x8140;
	case ':':
		return 0x8146;
	case '/':
		return 0x815e;
	default:
		return 0;
	}
}

uint16 ExtFont::fromUnicode(uint32 ch) {
	const uint ROMAN_ONE = 0x2160;

	if (ch >= ROMAN_ONE && ch < ROMAN_ONE + 3)
		return 0xeb81 + (ch - ROMAN_ONE);
	if (ch <= ' ' || ch >= 0x7f)
		return 0;

	// The digits come before the Roman numerals
	const char *pos = strchr(GLYPH_ASCII, (char)ch);
	if (!pos)
		return 0;
	const uint index = pos - GLYPH_ASCII;
	return 0xeb40 + index + (index >= 0x3f ? 1 : 0);
}

char ExtFont::toAscii(uint16 code) {
	const int index = glyphIndex(code);
	if (index < 0 || index >= (int)sizeof(GLYPH_ASCII) - 1 ||
			GLYPH_ASCII[index] == ' ')
		return 0;
	return GLYPH_ASCII[index];
}

int ExtFont::glyphIndex(uint16 code) {
	const byte trail = code & 0xff;
	if ((code >> 8) != 0xeb || trail < 0x40 || trail == 0x7f || trail > 0xfc)
		return -1;
	return trail - (trail > 0x7f ? 0x41 : 0x40);
}

} // namespace Gfx
} // namespace Ultima1
} // namespace Ultima
