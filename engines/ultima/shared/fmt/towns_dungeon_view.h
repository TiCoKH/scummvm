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

#ifndef ULTIMA_SHARED_FMT_TOWNS_DUNGEON_VIEW_H
#define ULTIMA_SHARED_FMT_TOWNS_DUNGEON_VIEW_H

#include "common/array.h"

namespace Ultima {
namespace Shared {

/** Squares of the dungeons as they are drawn, with the numbers of the games */
enum TownsDungeonTile {
	TDUNGEON_FLOOR = 0,
	TDUNGEON_DOOR = 1,
	TDUNGEON_WALL = 2,
	TDUNGEON_SECRET_DOOR = 3,
	TDUNGEON_CHEST = 4,
	TDUNGEON_LADDER_BOTH = 10,
	TDUNGEON_LADDER_DOWN = 14,
	TDUNGEON_LADDER_UP = 15
};

/** What the player sees in a dungeon */
struct TownsDungeonScene {
	static const int kRows = 4;			// From far to near, the last is the player's
	static const int kColumns = 5;		// The player is in the middle

	byte _tiles[kRows][kColumns] = {};
	int _monsterType = 0;
	int _monsterDistance = 0;			// 1 to 3, or 0 without a monster
};

/**
 * First person view of the FM Towns dungeons, which is the same in all games.
 * It is put together from tiles, with the walls in one layer and the objects
 * in several layers over it. The monster is drawn between these layers.
 */
class TownsDungeonView {
public:
	bool load();

	/** Ultima I draws the chests on the far right in a different place */
	void setChestsLikeUltima1() { _hasUltima1Chests = true; }

	/** Draw to an 8-bit buffer. The pitch is in pixels. */
	void draw(byte *dest, int pitch, const TownsDungeonScene &scene) const;

private:
	static const int kTileSize = 32;
	static const int kTilePixels = kTileSize * kTileSize;
	static const int kTilesPerSet = 64;
	static const int kWindowTiles = 11;
	static const int kWindowSize = kWindowTiles * kWindowTiles;
	static const int kRows = TownsDungeonScene::kRows;
	static const int kColumns = TownsDungeonScene::kColumns;
	static const int kObjectLayers = 4;
	static const int kMonsterTypes = 25;
	static const int kMonsterDistances = 3;

	struct Window {
		byte _walls[kWindowSize];
		byte _objects[kObjectLayers][kWindowSize];
	};

	Common::Array<byte> _wallTiles;
	Common::Array<byte> _objectTiles;
	Common::Array<byte> _monsters[kMonsterDistances];	// From near to far
	bool _hasUltima1Chests = false;

	void drawMonster(byte *dest, int pitch, int type, int distance) const;
	static byte getFarTile(byte left, byte right);
	void addObject(Window &window, byte tile, int place) const;
	static void addWall(Window &window, byte tile, int row, int column);
};

} // namespace Shared
} // namespace Ultima

#endif
