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

#ifndef WIZARDRY_RESOURCES_TILE_IMAGE_H
#define WIZARDRY_RESOURCES_TILE_IMAGE_H

#include "common/array.h"
#include "common/scummsys.h"

namespace Wizardry {

/** An image measured in screen tiles; pixels are colour numbers, one byte each */
struct TileImage {
	uint16 cols = 0, rows = 0;
	uint8 tileW = 0, tileH = 0;
	Common::Array<byte> pixels;

	void create(uint16 cols_, uint16 rows_, uint8 tileW_, uint8 tileH_);

	uint width() const { return cols * tileW; }
	uint height() const { return rows * tileH; }
	bool empty() const { return pixels.empty(); }

	bool isTileBlank(uint col, uint row) const {
		for (uint y = 0; y < tileH; ++y) {
			const byte *p = getBasePtr(col * tileW, row * tileH + y);
			for (uint x = 0; x < tileW; ++x) {
				if (p[x])
					return false;
			}
		}
		return true;
	}

	byte *getBasePtr(uint x, uint y) { return &pixels[y * width() + x]; }
	const byte *getBasePtr(uint x, uint y) const { return &pixels[y * width() + x]; }
};

inline uint tileDataSize(uint8 tileH, uint8 planes) {
	return 2 * tileH * planes;
}

/**
 * Rows are big-endian words: two bits a pixel for @p tileW 8, one bit for 16.
 * Planes come in the order blue, red, green
 */
extern void decodeTile(const byte *src, uint srcSize, byte *dst, uint pitch,
	uint8 tileW, uint8 tileH, uint8 planes);

/** Decodes 8 bytes of two bits per pixel, each pixel twice as wide */
extern void decodeTileWide(const byte *src, const byte *colours, byte *dst, uint pitch);

/** Decodes a C64 picture tile of 8 bytes; @p colour is 0 to 7, plus 8 for two bits per pixel */
extern void decodeTileC64(const byte *src, uint8 colour, byte *dst, uint pitch);

} // End of namespace Wizardry

#endif
