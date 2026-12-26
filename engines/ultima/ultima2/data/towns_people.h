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

#ifndef ULTIMA_ULTIMA2_DATA_TOWNS_PEOPLE_H
#define ULTIMA_ULTIMA2_DATA_TOWNS_PEOPLE_H

#include "common/scummsys.h"

namespace Ultima {
namespace Ultima2 {
namespace Data {

constexpr int TOWNS_MAX_PEOPLE = 32;
constexpr int TOWNS_PEOPLE_LISTS = 16;
constexpr int TOWNS_LEGENDS_MONSTERS = 24;
constexpr int TOWNS_DUNGEON_MONSTERS = 25;

/** Monsters and people, with the numbers of the original */
enum TownsMonsterType {
	TMONSTER_NONE = 0,
	TMONSTER_SEA_SERPENT = 0x2c,
	TMONSTER_ORC = 0x30,
	TMONSTER_DEVIL = 0x34,
	TMONSTER_DAEMON = 0x38,
	TMONSTER_BALRON = 0x3c,
	TMONSTER_MINAX = 0x40,
	TMONSTER_PIRATES = 0x48,
	TMONSTER_GUARD = 0x60,
	TMONSTER_JESTER = 0x64,
	TMONSTER_MERCHANT = 0x68,
	TMONSTER_KING = 0x6c,
	TMONSTER_DRAGON = 0xe0,
	TMONSTER_FIGHTER = 0xf0,
	TMONSTER_CLERIC = 0xf4,
	TMONSTER_WIZARD = 0xf8,
	TMONSTER_THIEF = 0xfc
};

enum TownsMonsterState {
	TSTATE_STANDS = 0,
	TSTATE_FOLLOWS = 1,
	TSTATE_ATTACKS = 2,
	TSTATE_WANDERS = 3,
	TSTATE_DIALOG = 0x80	// Plus the number of the text, stands still
};

struct TownsPerson {
	byte _type;
	byte _x;
	byte _y;
	byte _state;
};

struct TownsMonsterInfo {
	byte _type;
	byte _hits;
	byte _tile;
	byte _tile2;			// The other picture, in 1 of 6 cases. Often the same.
	const char *_typeKey;	// Name that is the same for both, or nullptr
};

/** Kind of monster that comes up in the worlds */
struct TownsSpawn {
	byte _type;
	byte _terrain;			// Tile that it needs
	byte _tile;
	byte _chance;			// Out of 101
};

/** People of the villages, townes and castles, in the order of the places */
extern const TownsPerson TOWNS_PEOPLE[TOWNS_PEOPLE_LISTS][TOWNS_MAX_PEOPLE];

/** Monsters that wait in the Time of Legends. The other worlds start empty. */
extern const TownsPerson TOWNS_LEGENDS[TOWNS_LEGENDS_MONSTERS];

class TownsMonsters {
public:
	/** Returns nullptr for an unknown type */
	static const TownsMonsterInfo *getInfo(int type);
	/** String key of the name that belongs to a picture, or nullptr */
	static const char *getNameKey(int tile);

	/** Kind to put in a world, for a random number from 0 to 100 */
	static const TownsSpawn &getSpawn(int random);

	/** String key of the name of a dungeon monster (0 to 24) */
	static const char *getDungeonNameKey(int type);
};

} // namespace Data
} // namespace Ultima2
} // namespace Ultima

#endif
