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

#ifndef WIZARDRY_GFX_PSX_FONT_H
#define WIZARDRY_GFX_PSX_FONT_H

#include "common/array.h"
#include "wizardry/gfx/wide_font.h"

namespace Wizardry {

/**
 * The text font of the PlayStation Llylgamyn Saga: the first image of
 * FONT.MTM, placed in video memory at x 768. Each 12x12 cell holds four
 * glyphs as the four bits of its 4-bit pixels, and the colour table picks
 * the bit. A byte below 0x80 is a 6-pixel wide character; one from 0x80
 * starts a two-byte, 12-pixel wide one (SLPS stringLoad).
 */
class PsxFont : public WideFont {
public:
	enum {
		kCellSize = 12,
		kNarrowWidth = 6
	};

private:
	Common::Array<uint16> _words;   ///< 16-bit pixels, 256 to a row
	uint _rows = 0;

	bool pixel(uint page, uint x, uint y, uint plane) const;
	bool drawCell(uint u, uint v, uint w, uint page, uint plane, byte *dst, uint pitch,
		uint width, uint height, uint left) const;

public:
	bool open(const char *name);

	/** @param code  A two-byte character, its first byte above */
	bool drawChar(uint16 code, byte *dst, uint pitch, uint width, uint height) const override;

	/** Draws a one-byte character, centred in the width */
	bool drawNarrow(byte c, byte *dst, uint pitch, uint width, uint height) const override;
};

} // End of namespace Wizardry

#endif
