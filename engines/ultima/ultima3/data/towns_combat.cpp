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

#include "ultima/ultima3/data/towns_combat.h"

#include "ultima/ultima3/data/towns_party.h"
#include "ultima/ultima3/data/towns_world.h"

namespace Ultima {
namespace Ultima3 {
namespace Data {

static const TownsPosition PARTY_PLACES[TOWNS_PARTY_SIZE] = {
	{ 4, 7 }, { 6, 7 }, { 3, 9 }, { 7, 9 }
};
static const TownsPosition PARTY_PLACES_SHIP[TOWNS_PARTY_SIZE] = {
	{ 3, 7 }, { 6, 7 }, { 2, 9 }, { 7, 9 }
};
static const TownsPosition PARTY_PLACES_SEA[TOWNS_PARTY_SIZE] = {
	{ 3, 4 }, { 6, 4 }, { 2, 5 }, { 7, 5 }
};

static const TownsPosition MONSTER_PLACES[TOWNS_COMBAT_MONSTERS] = {
	{ 6, 3 }, { 4, 3 }, { 7, 1 }, { 3, 1 }, { 5, 2 }, { 5, 0 }, { 8, 2 }, { 2, 2 }
};
static const TownsPosition MONSTER_PLACES_SHIP[TOWNS_COMBAT_MONSTERS] = {
	{ 6, 3 }, { 2, 2 }, { 3, 3 }, { 7, 2 }, { 5, 1 }, { 3, 1 }, { 4, 3 }, { 5, 3 }
};
static const TownsPosition MONSTER_PLACES_SEA[TOWNS_COMBAT_MONSTERS] = {
	{ 9, 1 }, { 9, 9 }, { 7, 0 }, { 4, 1 }, { 2, 0 }, { 5, 9 }, { 8, 9 }, { 2, 10 }
};

TownsArena TownsCombat::getArena(int monsterType, int tile, bool isOnShip, bool isInDungeon) {
	if (isInDungeon)
		return TARENA_FLOOR;
	if (monsterType == TMONSTER_PIRATE)
		return isOnShip ? TARENA_SHIP_PIRATES : TARENA_PIRATES;
	if (monsterType < TMONSTER_PIRATE)
		return isOnShip ? TARENA_SHIP_SEA_MONSTER : TARENA_SEA_MONSTER;
	if (isOnShip)
		return TARENA_SHIP_LAND;

	switch (tile) {
	case TTILE_BUSH:
		return TARENA_BUSH;
	case TTILE_FOREST:
		return TARENA_FOREST;
	case TTILE_TILE:
	case TTILE_CARPET:
	case TTILE_CARPET_2:
	case TTILE_FLOOR:
	case TTILE_FLOOR_2:
	case TTILE_FORCE_FIELD:
		return TARENA_FLOOR;
	case TTILE_LAVA:
		return TARENA_LAVA;
	default:
		return TARENA_GRASS;
	}
}

const TownsPosition *TownsCombat::getPartyPlaces(TownsArena arena) {
	switch (arena) {
	case TARENA_SHIP_SEA_MONSTER:
		return PARTY_PLACES_SEA;
	case TARENA_SHIP_PIRATES:
	case TARENA_SHIP_LAND:
		return PARTY_PLACES_SHIP;
	default:
		return PARTY_PLACES;
	}
}

const TownsPosition *TownsCombat::getMonsterPlaces(TownsArena arena) {
	switch (arena) {
	case TARENA_SEA_MONSTER:
	case TARENA_PIRATES:
	case TARENA_SHIP_PIRATES:
		return MONSTER_PLACES_SHIP;
	case TARENA_SHIP_SEA_MONSTER:
		return MONSTER_PLACES_SEA;
	default:
		return MONSTER_PLACES;
	}
}

bool TownsCombat::isAlone(int monsterType) {
	return monsterType == TMONSTER_BRITISH || monsterType == TMONSTER_MERCHANT ||
		monsterType == TMONSTER_HORSE;
}

} // namespace Data
} // namespace Ultima3
} // namespace Ultima
