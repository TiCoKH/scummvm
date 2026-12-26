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

#ifndef ULTIMA_ULTIMA3_DATA_TOWNS_WORLD_H
#define ULTIMA_ULTIMA3_DATA_TOWNS_WORLD_H

#include "common/scummsys.h"
#include "common/str.h"
#include "ultima/ultima3/data/towns_people.h"

namespace Ultima {
namespace Ultima3 {
namespace Data {

constexpr int TOWNS_MAP_SIZE = 64;
constexpr int TOWNS_MOON_PHASES = 8;
constexpr int TOWNS_DUNGEON_LEVELS = 8;

enum TownsTile {
	TTILE_SHRINE = 0,
	TTILE_WATER = 1,
	TTILE_GRASS = 2,
	TTILE_BUSH = 3,
	TTILE_FOREST = 4,
	TTILE_MOUNTAIN = 5,
	TTILE_DUNGEON = 6,
	TTILE_TOWN = 7,
	TTILE_CASTLE = 8,
	TTILE_TILE = 9,
	TTILE_SEA = 10,
	TTILE_MOON_GATE = 11,
	TTILE_DOOR = 12,
	TTILE_CARPET = 13,
	TTILE_CARPET_2 = 14,
	TTILE_FLOOR = 15,
	TTILE_FLOOR_2 = 16,
	TTILE_FLOOR_3 = 17,
	TTILE_FIRST_SHORE = 18,
	TTILE_LAST_SHORE = 32,
	TTILE_FORCE_FIELD = 33,
	TTILE_LAVA = 34,
	TTILE_MARBLE_FLOOR = 35,
	TTILE_WALL = 36,
	TTILE_FIRST_COUNTER = 37,
	TTILE_LAST_COUNTER = 63
};

enum TownsPlaceNumber {
	TPLACE_NONE = -1,
	TPLACE_CASTLE_OF_BRITISH = 0,
	TPLACE_CASTLE_OF_EXODUS = 1,
	TPLACE_BRITIAN = 2,
	TPLACE_MOON = 3,
	TPLACE_YEW = 4,
	TPLACE_MONTOR_WEST = 5,
	TPLACE_MONTOR_EAST = 6,
	TPLACE_GREY = 7,
	TPLACE_DAWN = 8,
	TPLACE_DEVIL_GUARD = 9,
	TPLACE_DEATH_GULCH = 10,
	TPLACE_FAWN = 11,
	TPLACE_DUNGEON_M = 12,
	TPLACE_DUNGEON_FIRE = 13,
	TPLACE_DUNGEON_TIME = 14,
	TPLACE_DUNGEON_P = 15,
	TPLACE_DUNGEON_PERINIAN = 16,
	TPLACE_DUNGEON_MINE = 17,
	TPLACE_DUNGEON_DARDIN = 18,
	TPLACE_AMBROSIA = 19,
	TPLACE_COUNT = 20
};

enum TownsMapKind {
	TMAP_WORLD = 0,
	TMAP_DUNGEON = 1,
	TMAP_TOWN = 2,		// And the castle of British
	TMAP_EXODUS = 3,
	TMAP_PICTURE = 4,	// Fountains and shrines
	TMAP_COMBAT = 0x80,
	TMAP_AMBROSIA = 0xff
};

/** Cells in the files of the dungeons */
enum TownsDungeonCell {
	TCELL_FLOOR = 0,
	TCELL_DOOR = 1,
	TCELL_WALL = 2,
	TCELL_SECRET_DOOR = 3,
	TCELL_CHEST = 4,
	TCELL_WIND = 5,
	TCELL_GREMLINS = 6,
	TCELL_PIT = 7,
	TCELL_FOUNTAIN_HEAL = 8,
	TCELL_FOUNTAIN_CURE = 9,
	TCELL_FOUNTAIN_HURT = 10,
	TCELL_FOUNTAIN_POISON = 11,
	TCELL_WRITING = 12,
	TCELL_TIME_LORD = 13,
	TCELL_LADDER_DOWN = 14,
	TCELL_LADDER_UP = 15,
	TCELL_LADDER_BOTH = 16,
	TCELL_MARK_KINGS = 17,
	TCELL_MARK_FIRE = 18,
	TCELL_MARK_SNAKE = 19,
	TCELL_MARK_FORCE = 20
};

/** In the order of the rows of a town */
enum TownsShopType {
	TSHOP_PUB = 0,
	TSHOP_GROCER = 1,
	TSHOP_HEALER = 2,
	TSHOP_WEAPONS = 3,
	TSHOP_ARMOUR = 4,
	TSHOP_GUILD = 5,
	TSHOP_ORACLE = 6,
	TSHOP_STABLE = 7
};

struct TownsPlace {
	TownsMapKind _kind;
	int8 _x;					// In the world, -1 for Ambrosia
	int8 _y;
	byte _startX;				// Where the party arrives
	byte _startY;
	const char *_file;
	const char *_textKey;		// Name, or start of the writings of a dungeon
	const TownsPerson *_people;	// Up to one of type TMONSTER_NONE, or nullptr
	const TownsPosition *_chests;	// Up to one at -1, or nullptr
};

/** Sosaria and the places in it, in the FM Towns version */
class TownsWorld {
public:
	static const int kStartX = 44;
	static const int kStartY = 20;
	static const int kWhirlpoolX = 2;
	static const int kWhirlpoolY = 62;
	static const int kChestTile = 0x70;

	static const TownsPlace &getPlace(int place);
	/**
	 * Number of the place there, or TPLACE_NONE. Dawn is only there while
	 * both moons are in phase 0, the caller has to check that.
	 */
	static int findPlace(int x, int y);

	/** String key of the name of a tile or of a monster type */
	static const char *getTileKey(int tile);

	/** Place of the moon gate, for the phase of the first moon */
	static TownsPosition getGate(int phase);

	/**
	 * Shop of the merchant that the party talks to, from the party's row.
	 * It is always the stable for somebody to the west.
	 */
	static TownsShopType getShop(int y, bool isWest);

	/** String key of a writing in a dungeon, with the level from 1 */
	static Common::String getWritingKey(int place, int level);
};

} // namespace Data
} // namespace Ultima3
} // namespace Ultima

#endif
