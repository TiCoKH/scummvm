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

#ifndef ULTIMA_ULTIMA1_DATA_TOWNS_DUNGEON_H
#define ULTIMA_ULTIMA1_DATA_TOWNS_DUNGEON_H

#include "common/scummsys.h"

namespace Ultima {
namespace Ultima1 {
namespace Data {

enum TownsDungeonTile {
	TDUNGEON_FLOOR = 0,
	TDUNGEON_DOOR = 1,
	TDUNGEON_WALL = 2,
	TDUNGEON_SECRET_DOOR = 3,
	TDUNGEON_CONTAINER = 4,		// Chest or coffin
	TDUNGEON_FORCE_FIELD = 8,	// Can't be seen
	TDUNGEON_LADDER_DOWN = 14,
	TDUNGEON_LADDER_UP = 15
};

enum TownsDungeonItem {
	TITEM_NONE = 0,
	TITEM_CHEST = 4,
	TITEM_COFFIN = 5
};

enum TownsDirection {
	TDIR_NORTH,
	TDIR_EAST,
	TDIR_SOUTH,
	TDIR_WEST
};

/**
 * Dungeon of the FM Towns version with the player in it. The layout of a level
 * is random, but always the same for a character.
 */
class TownsDungeon {
public:
	static const int kSize = 11;
	static const int kLevels = 10;

	/** The position in the world and the character's seed select the layout */
	void enter(int worldX, int worldY, int randomSeed);
	void leave() { _level = 0; }
	bool isActive() const { return _level != 0; }

	int level() const { return _level; }
	TownsDirection direction() const { return _direction; }

	/** Tile relative to the player, in the direction the player looks */
	byte getTile(int ahead, int right) const;
	int getItem(int ahead, int right) const;

	/** Turn to the right by a number of quarter turns */
	void turn(int quarters);
	/** Step forward. Returns false if the way is blocked. */
	bool stepForward();
	/** Climb the ladder there. The dungeon is left above the first level. */
	void climb();

private:
	uint32 _randomState = 0;
	uint32 _seed = 0;
	int _level = 0;
	int _x = 1;
	int _y = 1;
	TownsDirection _direction = TDIR_SOUTH;
	byte _tiles[kSize][kSize] = {};		// Column and row
	byte _items[kSize][kSize] = {};

	void createLevel();
	/** Convert a relative position. Returns false if it is outside of the map. */
	bool getPosition(int ahead, int right, int &x, int &y) const;
	/** Same generator as the original, as the layouts depend on it */
	int getRandomNumber(int min, int max);
};

} // namespace Data
} // namespace Ultima1
} // namespace Ultima

#endif
