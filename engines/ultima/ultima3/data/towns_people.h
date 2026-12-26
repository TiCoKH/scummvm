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

#ifndef ULTIMA_ULTIMA3_DATA_TOWNS_PEOPLE_H
#define ULTIMA_ULTIMA3_DATA_TOWNS_PEOPLE_H

#include "common/scummsys.h"
#include "common/str.h"

namespace Ultima {
namespace Ultima3 {
namespace Data {

constexpr int TOWNS_MONSTER_SLOTS = 48;
constexpr int TOWNS_SPAWN_COUNT = 13;
constexpr int TOWNS_DUNGEON_MONSTERS = 8;

/** Monsters, people and things on a map, with the numbers of the original */
enum TownsMonsterType {
	TMONSTER_NONE = 0,
	TMONSTER_CHEST = 0x80,
	TMONSTER_HORSE = 0x81,
	TMONSTER_SHIP = 0x82,
	TMONSTER_WHIRLPOOL = 0x83,
	TMONSTER_SERPENT = 0x84,
	TMONSTER_MON_WAR = 0x85,
	TMONSTER_PIRATE = 0x86,
	TMONSTER_MERCHANT = 0x87,
	TMONSTER_JESTER = 0x88,
	TMONSTER_GUARD = 0x89,
	TMONSTER_BRITISH = 0x8a,
	TMONSTER_FIGHTER = 0x8b,
	TMONSTER_CLERIC = 0x8c,
	TMONSTER_WIZARD = 0x8d,
	TMONSTER_THIEF = 0x8e,
	TMONSTER_RANGER = 0x8f,
	TMONSTER_ORC = 0x90,
	TMONSTER_SKELETON = 0x91,
	TMONSTER_GIANT = 0x92,
	TMONSTER_MANE = 0x93,
	TMONSTER_PINCHER = 0x94,
	TMONSTER_DRAGON = 0x95,
	TMONSTER_BALRON = 0x96,
	TMONSTER_EXODUS = 0x97,
	TMONSTER_GATE = 0x98,
	TMONSTER_SNAKE_1 = 0x99,
	TMONSTER_SNAKE_2 = 0x9a,
	TMONSTER_MAGIC = 0x9b,
	TMONSTER_ATTACK = 0x9c,
	TMONSTER_PARTY = 0x9d,
	TMONSTER_GRASS = 0x9e,
	TMONSTER_FLOOR = 0x9f,
	TMONSTER_MIMIC = 0xa0,
	TMONSTER_SUNK_SHIP = 0xa1
};

enum TownsMonsterMode {
	TMODE_STANDS = 0,
	TMODE_WANDERS = 1,
	TMODE_STANDS_2 = 2,	// The original loses these in a corner of the map
	TMODE_COMES = 3		// At the party. Doesn't talk, but the merchants trade.
};

struct TownsPosition {
	int8 _x;
	int8 _y;
};

struct TownsPerson {
	byte _type;
	byte _x;
	byte _y;
	byte _mode;
	byte _tile;
	byte _dialog;
};

struct TownsMonsterInfo {
	byte _type;
	uint16 _hits;		// Has (this + random number up to 15) / 3
	byte _experience;	// Gives this + (random number up to this) / 3
	byte _tile;
	byte _variants;		// Combat pictures, two tiles for each. The first in 3 of 4 cases.
};

/** Kind of monster that comes up in the world */
struct TownsSpawn {
	byte _type;
	byte _terrain;		// Tile that it needs
	byte _tile;
};

class TownsMonsters {
public:
	/** Returns nullptr for an unknown type */
	static const TownsMonsterInfo *getInfo(int type);

	/**
	 * String key of the name in combat, for the type and the picture (its
	 * first tile). Returns nullptr if there is none. The original calls some
	 * of the thieves cutpurse or brigand.
	 */
	static const char *getCombatNameKey(int type, int tile);

	/** The smaller one of two random numbers from 0 to 12 is used here */
	static const TownsSpawn &getSpawn(int number);

	/** What is in a new world, besides 25 more from getSpawn */
	static const TownsPerson *getWorldStart();

	/** Type of a monster in a dungeon. Up to the level (from 1) less one. */
	static byte getDungeonMonster(int number);

	/** String key of what somebody says (0 to 82) */
	static Common::String getDialogKey(int dialog);
};

} // namespace Data
} // namespace Ultima3
} // namespace Ultima

#endif
