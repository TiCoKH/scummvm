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

#ifndef ULTIMA_ULTIMA3_GFX_FMT_TOWNS_TILES_H
#define ULTIMA_ULTIMA3_GFX_FMT_TOWNS_TILES_H

#include "common/array.h"

namespace Ultima {
namespace Ultima3 {
namespace Gfx {

/** Map tiles and sprites of the FM Towns version */
class TownsTiles {
public:
	static const int kTileSize = 32;
	static const int kTilePixels = kTileSize * kTileSize;
	static const int kTilesPerSet = 64;
	static const int kSpriteCount = 0xa2;

	bool load();

	/** Advance the water and the flags of the towns and castles */
	void animate();
	/** Ambrosia has red water, grass and so on */
	void setRed(bool isRed) { _isRed = isRed; }
	/** Switch between an image of the sprites and the one after it */
	void swapSprite(int sprite);

	/**
	 * Draw to an 8-bit buffer. The pitch is in pixels. In Sosaria the towns
	 * and castles are animated.
	 */
	void drawTile(byte *dest, int pitch, int tile, bool isWorld) const;
	/** Draw a character, person, monster, vehicle or shot */
	void drawSprite(byte *dest, int pitch, int sprite, bool isAnimated = true) const;
	/** Draw the moon gate, with a size from 0 to 3 */
	void drawGate(byte *dest, int pitch, int size) const;

private:
	static const int kWaterFrames = 16;
	// The first sprites are in PLAYER.TIF, then come ENEMY.TIF and EXTRA.TIF
	static const int kFirstEnemySprite = 0x2c;
	static const int kFirstExtraSprite = 0x6c;

	Common::Array<byte> _mapTiles;
	Common::Array<byte> _redTiles;
	Common::Array<byte> _playerSprites;
	Common::Array<byte> _enemySprites;
	Common::Array<byte> _extraTiles;
	bool _isRed = false;
	bool _swapped[kSpriteCount] = {};
	int _waterFrame = 0;
	int _townFrame = 0;
	int _townCounter = 3;
	int _castleFrame = 0;
	int _castleCounter = 4;

	/** Pixels of an image, or nullptr if there is none */
	const byte *getSpriteImage(int sprite) const;
	static bool advanceFlag(int &counter, int restart);
	static void drawMasked(byte *dest, int pitch, const byte *src);
};

} // namespace Gfx
} // namespace Ultima3
} // namespace Ultima

#endif
