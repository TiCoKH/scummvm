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

#ifndef ULTIMA_SHARED_FMT_TOWNS_MAP_TILES_H
#define ULTIMA_SHARED_FMT_TOWNS_MAP_TILES_H

#include "common/array.h"

namespace Ultima {
namespace Shared {

/**
 * Base class for the map tiles and sprites of the three games, with their
 * animation. All images are drawn to 8-bit buffers, with a pitch in pixels.
 */
class TownsMapTiles {
public:
	static const int kTileSize = 32;
	static const int kTilePixels = kTileSize * kTileSize;
	static const int kTilesPerSet = 64;

	virtual ~TownsMapTiles() {}

	/** Read an image with a set of tiles or sprites, one byte per pixel */
	static bool loadSet(const char *fileName, byte *dest);

	/** Advance the water and the flags of the towns and castles */
	void animate();
	/** Switch between the two images of a sprite */
	void swapSprite(int sprite);

	/** Draw a character, person, monster, vehicle or shot */
	void drawSprite(byte *dest, int pitch, int sprite, bool isAnimated = true) const;

protected:
	int _townFrame = 0;
	int _castleFrame = 0;

	/**
	 * With pairs, the two images belong to an even sprite number and the one
	 * after it. Otherwise every sprite can switch to the one after it.
	 */
	TownsMapTiles(int spriteCount, bool hasPairs);

	/** Pixels of a valid sprite, or nullptr if there is no image */
	virtual const byte *getSpriteImage(int sprite) const = 0;

	/** Draw a tile. A shore is laid over the image of the water. */
	void drawGround(byte *dest, int pitch, const byte *src, bool scrolls,
		const byte *water = nullptr) const;
	/** Draw an image without its pixels of color 0 */
	static void drawMasked(byte *dest, int pitch, const byte *src);

private:
	static const int kWaterFrames = 16;

	Common::Array<bool> _swapped;
	bool _hasPairs;
	int _waterFrame = 0;
	int _townCounter = 3;
	int _castleCounter = 4;

	static bool advanceFlag(int &counter, int restart);
};

} // namespace Shared
} // namespace Ultima

#endif
