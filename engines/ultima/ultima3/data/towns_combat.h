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

#ifndef ULTIMA_ULTIMA3_DATA_TOWNS_COMBAT_H
#define ULTIMA_ULTIMA3_DATA_TOWNS_COMBAT_H

#include "ultima/ultima3/data/towns_people.h"

namespace Ultima {
namespace Ultima3 {
namespace Data {

constexpr int TOWNS_ARENA_SIZE = 11;
constexpr int TOWNS_PARTY_SIZE = 4;
constexpr int TOWNS_COMBAT_MONSTERS = 8;

/** In the order of CNFLCT.MP3, which has five in each row */
enum TownsArena {
	TARENA_GRASS = 0,
	TARENA_BUSH = 1,
	TARENA_FOREST = 2,
	TARENA_SEA_MONSTER = 3,
	TARENA_PIRATES = 4,
	TARENA_SHIP_SEA_MONSTER = 5,
	TARENA_SHIP_PIRATES = 6,
	TARENA_FLOOR = 7,
	TARENA_LAVA = 8,
	TARENA_SHIP_LAND = 9
};

/** Arenas of the combat in the FM Towns version */
class TownsCombat {
public:
	/** From the monster's type and the tile where the party is */
	static TownsArena getArena(int monsterType, int tile, bool isOnShip, bool isInDungeon);

	/** Where the party and the monsters start */
	static const TownsPosition *getPartyPlaces(TownsArena arena);
	static const TownsPosition *getMonsterPlaces(TownsArena arena);

	/** Whether there is just one of them, who starts at the fifth place */
	static bool isAlone(int monsterType);
};

} // namespace Data
} // namespace Ultima3
} // namespace Ultima

#endif
