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

#ifndef ULTIMA_ULTIMA2_DATA_TOWNS_WORLD_H
#define ULTIMA_ULTIMA2_DATA_TOWNS_WORLD_H

#include "common/scummsys.h"
#include "ultima/ultima2/data/towns_people.h"

namespace Ultima {
namespace Ultima2 {
namespace Data {

constexpr int TOWNS_MAP_SIZE = 64;
constexpr int TOWNS_WORLD_COUNT = 14;

enum TownsTile {
	TTILE_BLANK = 0,
	TTILE_WATER = 1,
	TTILE_GRASS = 2,
	TTILE_BUSH = 3,
	TTILE_WOODS = 4,
	TTILE_MOUNTAIN = 5,
	TTILE_DUNGEON = 6,
	TTILE_TOWNE = 7,
	TTILE_CASTLE = 8,
	TTILE_FLOOR = 9,
	TTILE_SEA = 10,
	TTILE_CLOSED_GATE = 11,
	TTILE_DOOR = 12,
	TTILE_VILLAGE = 13,
	TTILE_TOWER = 14,
	TTILE_SIGN = 15,
	TTILE_TIME_GATE = 16,
	TTILE_FIRST_SHORE = 18,
	TTILE_LAST_SHORE = 32,
	TTILE_FLOOR_2 = 33,
	TTILE_FORCE_FIELD = 34,
	TTILE_MARSH = 35,
	TTILE_WALL = 36,
	TTILE_COUNTER = 37,
	TTILE_LETTER_A = 38,
	TTILE_LETTER_Z = 63
};

/** Things on a map. These are numbers of images. */
enum TownsObjectType {
	TOBJECT_NONE = 0,
	TOBJECT_HORSE_1 = 0x6f,
	TOBJECT_HORSE_2 = 0x71,
	TOBJECT_FRIGATE_1 = 0x73,
	TOBJECT_FRIGATE_2 = 0x75,
	TOBJECT_PIRATES = 0x78,
	TOBJECT_NOT_ANIMATED = 0x100,	// Flag, missing in the files of the worlds
	TOBJECT_PLANE = 0x194,
	TOBJECT_ROCKET = 0x196,
	TOBJECT_WEAPON = 0x198,
	TOBJECT_ARMOUR = 0x199
};

enum TownsWorldNumber {
	TWORLD_NONE = -1,
	TWORLD_LEGENDS = 0,
	TWORLD_PANGEA = 1,		// 9,000,000 B.C.
	TWORLD_1423_BC = 2,		// A new character starts here
	TWORLD_2008_AD = 3,
	TWORLD_2111_AD = 4,
	TWORLD_MERCURY = 5,
	TWORLD_VENUS = 6,
	TWORLD_MARS = 7,
	TWORLD_JUPITER = 8,
	TWORLD_SATURN = 9,
	TWORLD_URANUS = 10,
	TWORLD_NEPTUNE = 11,
	TWORLD_PLUTO = 12,
	TWORLD_PLANET_X = 13,
	TWORLD_SUN = 100		// Only as the goal of a jump in space
};

enum TownsMapKind {
	TMAP_WORLD = 0,
	TMAP_VILLAGE = 1,
	TMAP_TOWNE = 2,
	TMAP_CASTLE = 3,
	TMAP_TOWER = 4,
	TMAP_DUNGEON = 5
};

enum TownsShopType {
	TSHOP_NONE,
	TSHOP_ORACLE,
	TSHOP_FOOD,
	TSHOP_WIZARD,
	TSHOP_CLERIC,
	TSHOP_WEAPONS,
	TSHOP_ARMOUR,
	TSHOP_PUB,
	TSHOP_TRANSPORT
};

struct TownsObject {
	uint16 _type;
	byte _x;
	byte _y;
};

/** Village, towne, castle, tower or dungeon */
struct TownsPlace {
	int _world;
	TownsMapKind _kind;
	int _x;						// In the world, or -1 if it isn't there
	int _y;
	int _map;					// Number in MAP.MP2, from 1
	const char *_nameKey;		// String key, nullptr for towers and dungeons
	const char *_dialogKey;		// The same without the number of the person
	const TownsPerson *_people;	// TOWNS_MAX_PEOPLE entries, or nullptr
	const TownsObject *_objects;	// Up to one with type TOBJECT_NONE, or nullptr
};

struct TownsSign {
	int _world;
	int _x;
	int _y;
	const char *_key;			// String key, nullptr for the credits
};

struct TownsPosition {
	int _world;
	int _x;
	int _y;
};

/** The 14 worlds of the FM Towns version and what is in them */
class TownsWorld {
public:
	static const int kEras = 5;			// Worlds 0 to 4
	static const int kGatePhases = 4;
	static const int kGateMoves = 6;	// Until the time gate moves on
	static const int kPlaceStartX = 31;
	static const int kPlaceStartY = 62;

	/** Number of the world's map in MAP.MP2, from 1 */
	static int getMap(int world) { return world + 28; }
	/** Set of map images (0 to 2) */
	static int getTileSet(int world);
	/** String key of the name in space. The eras are all the Earth. */
	static const char *getPlanetKey(int world);

	/** Returns nullptr if there is none */
	static const TownsPlace *getPlace(int world, TownsMapKind kind);
	static const TownsPlace *findPlace(int world, int x, int y);
	static const TownsSign *findSign(int world, int x, int y);

	/** String key of a tile's name, or nullptr */
	static const char *getTileKey(int tile);

	/** Shop in the quarter of the place where the position is. Castles are like villages. */
	static TownsShopType getShop(TownsMapKind kind, int x, int y);

	/** Where the time gate of an era stands */
	static TownsPosition getTimeGate(int era, int phase);
	/** Where one gets to by entering it */
	static TownsPosition getGateGoal(int era, int phase);

	/**
	 * World at the coordinates of a jump in space, TWORLD_SUN, or
	 * TWORLD_NONE if nothing is there
	 */
	static int findPlanet(int x, int y, int z);
};

} // namespace Data
} // namespace Ultima2
} // namespace Ultima

#endif
