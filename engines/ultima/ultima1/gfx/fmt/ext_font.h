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

#ifndef ULTIMA_ULTIMA1_GFX_FMT_EXT_FONT_H
#define ULTIMA_ULTIMA1_GFX_FMT_EXT_FONT_H

#include "common/path.h"

namespace Ultima {
namespace Ultima1 {
namespace Gfx {

/**
 * The games' own 16x16 characters (UTFONT.FNT), which GAIJI2.COM registers
 * as the user-defined Shift-JIS characters 0xEB40..0xEBFC.
 * Character codes have the lead byte in the high byte.
 */
class ExtFont {
public:
	enum {
		kGlyphWidth = 16,
		kGlyphHeight = 16,
		kGlyphBytes = 32,
		kGlyphCount = 188
	};

	ExtFont();

	/** Load the glyphs. On failure the font stays empty. */
	bool load(const Common::Path &fileName);
	bool isLoaded() const { return _loaded; }

	/** Get a glyph as 16 big-endian rows, or nullptr if it isn't available. */
	const byte *getGlyph(uint16 code) const;

	static bool isExtChar(uint16 code) { return glyphIndex(code) >= 0; }

	/**
	 * Convert ASCII with the table of TXT_asciiToExtFont. Like the original,
	 * it has no lower-case letters. Returns 0 for characters not in the table.
	 */
	static uint16 fromAscii(char ch);

	/**
	 * Get the glyph that shows a character. Unlike fromAscii() it has all of
	 * the letters, and the Roman numerals U+2160 to U+2162. 0 if there is none.
	 */
	static uint16 fromUnicode(uint32 ch);

	/** Get the ASCII character a glyph shows, or 0 if there is none. */
	static char toAscii(uint16 code);

private:
	static int glyphIndex(uint16 code);

	byte _glyphs[kGlyphCount][kGlyphBytes];
	bool _loaded;
};

} // namespace Gfx
} // namespace Ultima1
} // namespace Ultima

#endif
