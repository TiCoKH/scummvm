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

#ifndef ULTIMA_ULTIMA2_DATA_TOWNS_DUNGEON_H
#define ULTIMA_ULTIMA2_DATA_TOWNS_DUNGEON_H

#include "common/array.h"
#include "ultima/shared/fmt/towns_dungeon_view.h"
#include "ultima/ultima2/data/towns_world.h"

namespace Ultima {
namespace Ultima2 {
namespace Data {

/** Monsters of the dungeons that do more than hit */
enum TownsDungeonMonster {
	TDMONSTER_NONE = -1,
	TDMONSTER_THIEF = 2,
	TDMONSTER_GELATINOUS_CUBE = 9,
	TDMONSTER_GREMLIN = 16,
	TDMONSTER_MIND_WHIPPER = 21
};

enum TownsDirection {
	TDIR_NORTH,
	TDIR_EAST,
	TDIR_SOUTH,
	TDIR_WEST
};

struct TownsDungeonSquare {
	byte _tile = Shared::TDUNGEON_FLOOR;
	int _monster = TDMONSTER_NONE;
	int _hits = 0;
	bool _hasMoved = false;		// The monster did, in this turn
};

/** The tower or dungeon that the player is in, with its 16 levels */
class TownsDungeon {
public:
	static const int kSize = 16;
	static const int kLevels = 16;
	static const int kMapBytes = kLevels * kSize * kSize;

	/** Start on the first level of the map. A level has 16 rows of 16 tiles. */
	void enter(const TownsPlace &place, const byte *map);
	void leave() { _place = nullptr; }
	bool isActive() const { return _place != nullptr; }
	/** The levels of a tower go up */
	bool isTower() const { return _place && _place->_kind == TMAP_TOWER; }

	int level() const { return _level; }
	int x() const { return _x; }
	int y() const { return _y; }
	TownsDirection direction() const { return _direction; }

	/** Go to another level and stay at the same position */
	void changeLevel(int level);
	/** Go to a random free square. The level starts anew. */
	void teleport();

	/** Turn to the right by a number of quarter turns */
	void turn(int quarters);
	void stepForward(int squares);

	/** Coordinates wrap around */
	TownsDungeonSquare &square(int x, int y);
	/** Square straight ahead of the player */
	TownsDungeonSquare &squareAhead(int distance);
	/** Tile relative to the player, in the direction the player looks */
	byte getTile(int ahead, int right) const;
	/** A chest, else the number of the monster, else the tile */
	static int getContent(const TownsDungeonSquare &square);

	/** Distance of the nearest monster in the range of a weapon, or 0 */
	int findTarget(int range) const;
	/** Distance of the nearest monster that can be seen, or 0 */
	int findVisibleMonster() const;

	/** Move a monster to the next square. Returns false if it can't go there. */
	bool moveMonster(int x, int y, int deltaX, int deltaY);
	/** Remove a killed monster. Another one appears somewhere on the level. */
	void killMonster(TownsDungeonSquare &square);

private:
	static const int kSight = 3;

	const TownsPlace *_place = nullptr;
	Common::Array<byte> _map;		// As the player left the levels
	TownsDungeonSquare _squares[kSize][kSize];	// Column and row
	int _level = 1;
	int _x = 0;
	int _y = 0;
	TownsDirection _direction = TDIR_SOUTH;
	int _monsterCount = 0;

	static int wrap(int pos) { return pos & (kSize - 1); }
	const TownsDungeonSquare *getSquareInside(int ahead) const;
	void loadLevel();
	void spawnMonster();
};

} // namespace Data
} // namespace Ultima2
} // namespace Ultima

#endif
