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

#ifndef ULTIMA_ULTIMA2_GFX_FMT_TOWNS_TILES_H
#define ULTIMA_ULTIMA2_GFX_FMT_TOWNS_TILES_H

#include "common/array.h"

namespace Ultima {
namespace Ultima2 {
namespace Gfx {

/** Map tiles and sprites of the FM Towns version */
class TownsTiles {
public:
	static const int kTileSize = 32;
	static const int kTilePixels = kTileSize * kTileSize;
	static const int kTilesPerSet = 64;
	static const int kPlayerSprites = 44;

	bool load();
	/** Read a set of map tiles (0 to 2), see TownsWorld::getTileSet() */
	bool loadMapTiles(int set);

	/** Advance the water and the flags of the townes and castles */
	void animate();
	/** Switch between the two images of a sprite */
	void swapSprite(int sprite);

	/** Draw to an 8-bit buffer. The pitch is in pixels. */
	void drawTile(byte *dest, int pitch, int tile) const;
	/** Draw the image of a player or a person (0 to 43) */
	void drawSprite(byte *dest, int pitch, int sprite) const;

private:
	static const int kWaterFrames = 16;

	Common::Array<byte> _mapTiles;
	Common::Array<byte> _shoreTiles;	// The same for all worlds
	Common::Array<byte> _sprites;
	Common::Array<byte> _extraTiles;
	bool _swapped[kPlayerSprites / 2] = {};
	int _waterFrame = 0;
	int _towneFrame = 0;
	int _towneCounter = 3;
	int _castleFrame = 0;
	int _castleCounter = 4;

	static bool advanceFlag(int &counter, int restart);
	static void drawMasked(byte *dest, int pitch, const byte *src);
};

} // namespace Gfx
} // namespace Ultima2
} // namespace Ultima

#endif
