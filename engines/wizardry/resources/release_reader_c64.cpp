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

#include "wizardry/resources/release_reader.h"
#include "wizardry/resources/charset.h"
#include "wizardry/resources/files.h"
#include "wizardry/resources/tile_image.h"

namespace Wizardry {

static void drawBits(byte bits, byte colour, byte *dst) {
	for (uint x = 0; x < 8; ++x)
		dst[x] = ((bits >> (7 - x)) & 1) ? colour : 0;
}

bool C64Reader::openCharSet(const GfxSet &gfx, CharSet &charset) const {
	Common::Array<byte> data;
	charset.create(gfx.tileW, gfx.tileH, 0);
	if (!gfx.charset || !readFile(gfx.charset, data))
		return false;

	// A byte for each row of a glyph
	const uint count = data.size() / gfx.tileH;
	charset.create(gfx.tileW, gfx.tileH, count);
	for (uint i = 0; i < count; ++i) {
		for (uint y = 0; y < gfx.tileH; ++y)
			drawBits(data[i * gfx.tileH + y], 1, charset.glyphPixels(i) + y * gfx.tileW);
	}

	return count != 0;
}

bool C64Reader::openTitle(const GfxSet &gfx, TileImage &image) const {
	// The same part of the logo as on the IBM-PC
	const uint kStride = 40, kFirstCol = 2, kCols = 35, kLogoRows = 7;
	// The file has no colour; red as on the MSX2
	const byte kRed = 2;
	Common::Array<byte> data;

	if (!gfx.title || !readFile(gfx.title, data) || data.size() < kStride * kLogoRows * gfx.tileH)
		return false;

	image.create(kCols, kLogoRows, gfx.tileW, gfx.tileH);
	for (uint y = 0; y < image.height(); ++y) {
		for (uint col = 0; col < kCols; ++col) {
			// The halves of each byte are swapped
			const byte b = data[y * kStride + kFirstCol + col];
			drawBits((b << 4) | (b >> 4), kRed, image.getBasePtr(col * gfx.tileW, y));
		}
	}

	return true;
}

} // End of namespace Wizardry
