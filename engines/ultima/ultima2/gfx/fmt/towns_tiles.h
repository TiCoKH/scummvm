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
#include "ultima/shared/fmt/towns_map_tiles.h"

namespace Ultima {
namespace Ultima2 {
namespace Gfx {

/** Map tiles and sprites of the FM Towns version */
class TownsTiles : public Shared::TownsMapTiles {
public:
	static const int kSpriteCount = 0x9c;

	TownsTiles() : TownsMapTiles(kSpriteCount, false) {}

	bool load();
	/** Read a set of map tiles (0 to 2), see TownsWorld::getTileSet() */
	bool loadMapTiles(int set);

	void drawTile(byte *dest, int pitch, int tile) const;

protected:
	const byte *getSpriteImage(int sprite) const override;

private:
	// The first sprites are in PLAYER.TIF, then come ENEMY2.TIF and EXTRA.TIF
	static const int kFirstEnemySprite = 0x2c;
	static const int kFirstExtraSprite = 0x6c;

	Common::Array<byte> _mapTiles;
	Common::Array<byte> _shoreTiles;	// The same for all worlds
	Common::Array<byte> _playerSprites;
	Common::Array<byte> _enemySprites;
	Common::Array<byte> _extraTiles;
};

} // namespace Gfx
} // namespace Ultima2
} // namespace Ultima

#endif
