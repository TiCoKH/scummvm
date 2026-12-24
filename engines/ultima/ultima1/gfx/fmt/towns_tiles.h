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

#ifndef ULTIMA_ULTIMA1_GFX_FMT_TOWNS_TILES_H
#define ULTIMA_ULTIMA1_GFX_FMT_TOWNS_TILES_H

#include "common/array.h"

namespace Ultima {
namespace Ultima1 {
namespace Gfx {

/**
 * Map tiles and sprites of the FM Towns version, with their animation
 */
class TownsTiles {
public:
	static const int kTileSize = 32;
	static const int kTilePixels = kTileSize * kTileSize;
	static const int kTilesPerSet = 64;

	bool load();

	/** Advance the water and the flags of the cities and castles */
	void animate();
	/** Switch between the two images of a sprite */
	void swapSprite(int sprite);

	/** Draw to an 8-bit buffer. The pitch is in pixels. */
	void drawTile(byte *dest, int pitch, int tile) const;
	void drawSprite(byte *dest, int pitch, int sprite) const;

	/** Read an image with a set of tiles or sprites, one byte per pixel */
	static bool loadSet(const char *fileName, byte *dest,
		int pixels = kTilesPerSet * kTilePixels);

private:
	static const int kWaterFrames = 16;

	Common::Array<byte> _mapTiles;
	Common::Array<byte> _sprites;		// Both sprite sets
	bool _swapped[kTilesPerSet] = {};
	int _waterFrame = 0;
	int _cityFrame = 0;
	int _cityCounter = 3;
	int _castleFrame = 0;
	int _castleCounter = 4;

	static bool advanceFlag(int &counter, int restart);
	void drawMasked(byte *dest, int pitch, int image) const;
};

} // namespace Gfx
} // namespace Ultima1
} // namespace Ultima

#endif
