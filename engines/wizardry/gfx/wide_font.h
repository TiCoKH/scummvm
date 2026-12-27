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

#ifndef WIZARDRY_GFX_WIDE_FONT_H
#define WIZARDRY_GFX_WIDE_FONT_H

#include "common/scummsys.h"

namespace Graphics {
class FontSJIS;
}

namespace Wizardry {

/** Kanji and full-width symbols, which the PC-98 takes from its kanji ROM */
class WideFont {
private:
	Graphics::FontSJIS *_font;

	explicit WideFont(Graphics::FontSJIS *font) : _font(font) {}

public:
	~WideFont();

	/** FONT.BMP, FONT.ROM or SJIS.FNT; nullptr if there is none */
	static WideFont *create();

	/** @p code is Shift-JIS, lead byte above */
	bool drawChar(uint16 code, byte *dst, uint pitch, uint width, uint height) const;
};

} // End of namespace Wizardry

#endif
