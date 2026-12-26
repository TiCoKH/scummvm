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

#include "ultima/ultima2/data/towns_world.h"

#include "common/util.h"

namespace Ultima {
namespace Ultima2 {
namespace Data {

struct TileName {
	int _tile;
	const char *_key;
};

struct Planet {
	byte _x, _y, _z;
	int _world;
};

// The game has 0xeb here for the closed gate
static const TileName TILE_NAMES[] = {
	{ 0, "tile.blank" },
	{ 1, "tile.water" },
	{ 2, "tile.grass" },
	{ 3, "tile.bush" },
	{ 4, "tile.woods" },
	{ 5, "tile.mountain" },
	{ 6, "tile.dungeon" },
	{ 7, "tile.towne" },
	{ 8, "tile.castle" },
	{ 9, "tile.floor" },
	{ 10, "tile.sea" },
	{ 11, "tile.time_door" },
	{ 12, "tile.door" },
	{ 13, "tile.village" },
	{ 14, "tile.tower" },
	{ 15, "tile.sign" },
	{ 18, "tile.sea_shore" },
	{ 33, "tile.floor" },
	{ 34, "tile.lava" },
	{ 35, "tile.marsh" },
	{ 36, "tile.wall" },
	{ 37, "tile.space" },
	{ 38, "tile.letter_a" },
	{ 46, "tile.letter_i" },
	{ 63, "tile.letter_z" }
};

static const TownsObject OBJECTS_PORT_BONIFICE[] = {
	{ TOBJECT_FRIGATE_1, 14, 23 },
	{ TOBJECT_FRIGATE_1, 14, 25 },
	{ TOBJECT_FRIGATE_1, 14, 27 },
	{ TOBJECT_NONE, 0, 0 }
};

static const TownsObject OBJECTS_PIRATES_HARBOUR[] = {
	{ TOBJECT_PLANE, 4, 9 },
	{ TOBJECT_PLANE, 3, 11 },
	{ TOBJECT_PLANE, 4, 11 },
	{ TOBJECT_PLANE, 5, 11 },
	{ TOBJECT_PLANE, 9, 9 },
	{ TOBJECT_PLANE, 10, 9 },
	{ TOBJECT_PLANE, 11, 9 },
	{ TOBJECT_PLANE, 9, 11 },
	{ TOBJECT_PLANE, 10, 11 },
	{ TOBJECT_PLANE, 11, 11 },
	{ TOBJECT_ROCKET, 33, 3 },
	{ TOBJECT_ROCKET, 38, 3 },
	{ TOBJECT_ROCKET, 43, 3 },
	{ TOBJECT_FRIGATE_2, 34, 12 },
	{ TOBJECT_FRIGATE_2, 34, 14 },
	{ TOBJECT_FRIGATE_2, 34, 16 },
	{ TOBJECT_WEAPON, 32, 30 },
	{ TOBJECT_WEAPON, 31, 31 },
	{ TOBJECT_WEAPON, 33, 31 },
	{ TOBJECT_WEAPON, 30, 32 },
	{ TOBJECT_WEAPON, 32, 32 },
	{ TOBJECT_WEAPON, 31, 33 },
	{ TOBJECT_ARMOUR, 31, 30 },
	{ TOBJECT_ARMOUR, 30, 31 },
	{ TOBJECT_ARMOUR, 32, 31 },
	{ TOBJECT_ARMOUR, 31, 32 },
	{ TOBJECT_ARMOUR, 33, 32 },
	{ TOBJECT_ARMOUR, 32, 33 },
	{ TOBJECT_NONE, 0, 0 }
};

static const TownsObject OBJECTS_JUPITER_VILLAGE[] = {
	{ TOBJECT_FRIGATE_2, 42, 36 },
	{ TOBJECT_FRIGATE_2, 42, 38 },
	{ TOBJECT_FRIGATE_2, 42, 40 },
	{ TOBJECT_NONE, 0, 0 }
};

static const TownsObject OBJECTS_NEW_SAN_ANTONIO[] = {
	{ TOBJECT_PLANE, 4, 11 },
	{ TOBJECT_HORSE_2, 58, 50 },
	{ TOBJECT_HORSE_2, 58, 52 },
	{ TOBJECT_HORSE_2, 58, 54 },
	{ TOBJECT_HORSE_2, 58, 56 },
	{ TOBJECT_HORSE_2, 58, 58 },
	{ TOBJECT_NONE, 0, 0 }
};

static const TownsObject OBJECTS_TOWNE_MAKLER[] = {
	{ TOBJECT_HORSE_1, 48, 54 },
	{ TOBJECT_HORSE_1, 48, 56 },
	{ TOBJECT_HORSE_1, 48, 58 },
	{ TOBJECT_NONE, 0, 0 }
};

static const TownsObject OBJECTS_TOWNE_BASKO[] = {
	{ TOBJECT_FRIGATE_1, 55, 51 },
	{ TOBJECT_FRIGATE_1, 55, 53 },
	{ TOBJECT_HORSE_1, 60, 47 },
	{ TOBJECT_HORSE_1, 60, 49 },
	{ TOBJECT_HORSE_1, 60, 51 },
	{ TOBJECT_NONE, 0, 0 }
};

static const TownsObject OBJECTS_CASTLE_OF_MINAX[] = {
	{ 0x13c, 43, 14 },
	{ 0x160, 43, 16 },
	{ 0x154, 43, 18 },
	{ 0x162, 43, 20 },
	{ 0x13c, 45, 14 },
	{ 0x160, 45, 16 },
	{ 0x154, 45, 18 },
	{ 0x162, 45, 20 },
	{ 0x13a, 43, 25 },
	{ 0x138, 45, 25 },
	{ 0x16a, 47, 25 },
	{ 0x136, 49, 25 },
	{ 0x12e, 43, 27 },
	{ 0x110, 45, 27 },
	{ 0x132, 47, 27 },
	{ 0x12c, 49, 27 },
	{ 0x16f, 36, 24 },
	{ 0x18c, 37, 24 },
	{ TOBJECT_PLANE, 38, 24 },
	{ TOBJECT_ROCKET, 39, 24 },
	{ TOBJECT_ARMOUR, 41, 27 },
	{ TOBJECT_WEAPON, 36, 27 },
	{ 0x177, 15, 25 },
	{ 0x177, 20, 25 },
	{ 0x177, 21, 25 },
	{ 0x177, 26, 25 },
	{ TOBJECT_NONE, 0, 0 }
};

static const TownsObject OBJECTS_CASTLE_OF_BRITISH_1423[] = {
	{ TOBJECT_WEAPON, 15, 11 },
	{ TOBJECT_ARMOUR, 16, 11 },
	{ TOBJECT_WEAPON, 17, 11 },
	{ TOBJECT_ARMOUR, 20, 11 },
	{ TOBJECT_WEAPON, 21, 12 },
	{ TOBJECT_ARMOUR, 15, 12 },
	{ TOBJECT_WEAPON, 16, 12 },
	{ TOBJECT_ARMOUR, 15, 14 },
	{ TOBJECT_WEAPON, 19, 15 },
	{ TOBJECT_NONE, 0, 0 }
};

// Entering Jupiter Village isn't possible in the original: the map file has it
// at 8, 8 but the game doesn't put it on the map
static const TownsPlace PLACES[] = {
	{ TWORLD_PANGEA, TMAP_VILLAGE, 20, 55, 1, "place.baradins_towne",
		"dialog.baradins_towne", TOWNS_PEOPLE[0], nullptr },
	{ TWORLD_1423_BC, TMAP_VILLAGE, 38, 46, 2, "place.le_jester",
		"dialog.le_jester", TOWNS_PEOPLE[1], nullptr },
	{ TWORLD_2008_AD, TMAP_VILLAGE, 34, 20, 3, "place.port_bonifice",
		"dialog.port_bonifice", TOWNS_PEOPLE[2], OBJECTS_PORT_BONIFICE },
	{ TWORLD_2111_AD, TMAP_VILLAGE, 44, 14, 4, "place.pirates_harbour",
		"dialog.pirates_harbour", TOWNS_PEOPLE[3], OBJECTS_PIRATES_HARBOUR },
	{ TWORLD_JUPITER, TMAP_VILLAGE, -1, -1, 5, "place.jupiter_village",
		"dialog.jupiter_village", TOWNS_PEOPLE[4], OBJECTS_JUPITER_VILLAGE },
	{ TWORLD_URANUS, TMAP_VILLAGE, 27, 39, 6, "place.new_jester",
		"dialog.new_jester", TOWNS_PEOPLE[5], nullptr },
	{ TWORLD_NEPTUNE, TMAP_VILLAGE, 31, 31, 7, "place.computer_camp",
		"dialog.computer_camp", TOWNS_PEOPLE[6], nullptr },
	{ TWORLD_1423_BC, TMAP_TOWNE, 36, 29, 9, "place.towne_linda",
		"dialog.towne_linda", TOWNS_PEOPLE[7], nullptr },
	{ TWORLD_2008_AD, TMAP_TOWNE, 15, 26, 10, "place.new_san_antonio",
		"dialog.new_san_antonio", TOWNS_PEOPLE[8], OBJECTS_NEW_SAN_ANTONIO },
	{ TWORLD_MARS, TMAP_TOWNE, 32, 31, 11, "place.mars_towne",
		"dialog.mars_towne", TOWNS_PEOPLE[9], nullptr },
	{ TWORLD_PLUTO, TMAP_TOWNE, 38, 32, 12, "place.towne_makler",
		"dialog.towne_makler", TOWNS_PEOPLE[10], OBJECTS_TOWNE_MAKLER },
	{ TWORLD_PLANET_X, TMAP_TOWNE, 8, 31, 13, "place.towne_basko",
		"dialog.towne_basko", TOWNS_PEOPLE[11], OBJECTS_TOWNE_BASKO },
	{ TWORLD_LEGENDS, TMAP_CASTLE, 32, 32, 14, "place.castle_of_minax",
		"dialog.castle_of_minax", TOWNS_PEOPLE[12], OBJECTS_CASTLE_OF_MINAX },
	{ TWORLD_1423_BC, TMAP_CASTLE, 35, 22, 15, "place.castle_of_british",
		"dialog.castle_of_british_1423", TOWNS_PEOPLE[13], OBJECTS_CASTLE_OF_BRITISH_1423 },
	{ TWORLD_2008_AD, TMAP_CASTLE, 35, 22, 16, "place.castle_of_british",
		"dialog.castle_of_british_2008", TOWNS_PEOPLE[14], nullptr },
	{ TWORLD_PLANET_X, TMAP_CASTLE, 12, 12, 17, "place.ozys_place",
		"dialog.ozys_place", TOWNS_PEOPLE[15], nullptr },
	{ TWORLD_1423_BC, TMAP_TOWER, 24, 40, 18, nullptr,
		nullptr, nullptr, nullptr },
	{ TWORLD_2008_AD, TMAP_TOWER, 38, 31, 19, nullptr,
		nullptr, nullptr, nullptr },
	{ TWORLD_JUPITER, TMAP_TOWER, 50, 25, 20, nullptr,
		nullptr, nullptr, nullptr },
	{ TWORLD_1423_BC, TMAP_DUNGEON, 25, 5, 21, nullptr,
		nullptr, nullptr, nullptr },
	{ TWORLD_2008_AD, TMAP_DUNGEON, 25, 5, 22, nullptr,
		nullptr, nullptr, nullptr },
	{ TWORLD_2111_AD, TMAP_DUNGEON, 25, 5, 23, nullptr,
		nullptr, nullptr, nullptr },
	{ TWORLD_MERCURY, TMAP_DUNGEON, 42, 11, 25, nullptr,
		nullptr, nullptr, nullptr },
	{ TWORLD_JUPITER, TMAP_DUNGEON, 14, 40, 26, nullptr,
		nullptr, nullptr, nullptr },
	{ TWORLD_PLUTO, TMAP_DUNGEON, 29, 33, 27, nullptr,
		nullptr, nullptr, nullptr }
};

static const TownsSign SIGNS[] = {
	{ TWORLD_LEGENDS, 32, 55, "sign.anos_legends" },
	{ TWORLD_PANGEA, 33, 58, "sign.anos_9000000_bc" },
	{ TWORLD_1423_BC, 57, 51, "sign.anos_1423_bc" },
	{ TWORLD_1423_BC, 59, 29, nullptr },
	{ TWORLD_2008_AD, 57, 51, "sign.anos_2008_ad" },
	{ TWORLD_2111_AD, 57, 51, "sign.anos_2111_ad" }
};

static const byte TIME_GATES[TownsWorld::kEras][TownsWorld::kGatePhases][2] = {
	{ { 29, 56 }, { 31, 56 }, { 33, 56 }, { 35, 56 } },
	{ { 34, 8 }, { 47, 28 }, { 36, 56 }, { 20, 37 } },
	{ { 16, 16 }, { 48, 24 }, { 42, 24 }, { 19, 52 } },
	{ { 56, 52 }, { 28, 12 }, { 33, 23 }, { 20, 52 } },
	{ { 18, 23 }, { 50, 34 }, { 52, 24 }, { 8, 11 } }
};

static const byte GATE_GOALS[TownsWorld::kEras][TownsWorld::kGatePhases] = {
	{ 1, 2, 3, 4 },
	{ 0, 2, 3, 4 },
	{ 0, 1, 3, 4 },
	{ 0, 1, 2, 0 },
	{ 0, 1, 2, 3 }
};

static const Planet PLANETS[] = {
	{ 5, 4, 5, TWORLD_MERCURY },
	{ 3, 3, 4, TWORLD_VENUS },
	{ 6, 6, 6, TWORLD_2111_AD },
	{ 6, 2, 3, TWORLD_MARS },
	{ 1, 3, 4, TWORLD_JUPITER },
	{ 2, 8, 5, TWORLD_SATURN },
	{ 9, 4, 6, TWORLD_URANUS },
	{ 4, 0, 5, TWORLD_NEPTUNE },
	{ 0, 1, 4, TWORLD_PLUTO },
	{ 9, 9, 9, TWORLD_PLANET_X },
	{ 4, 4, 4, TWORLD_SUN }
};

static const char *const PLANET_KEYS[TOWNS_WORLD_COUNT - TownsWorld::kEras] = {
	"planet.mercury",
	"planet.venus",
	"planet.mars",
	"planet.jupiter",
	"planet.saturn",
	"planet.uranos",
	"planet.neptune",
	"planet.plute",
	"planet.planet_x"
};

int TownsWorld::getTileSet(int world) {
	if (world < TWORLD_MERCURY)
		return 0;
	return world < TWORLD_JUPITER ? 1 : 2;
}

const char *TownsWorld::getPlanetKey(int world) {
	if (world < kEras || world >= TOWNS_WORLD_COUNT)
		return "planet.the_earth";
	return PLANET_KEYS[world - kEras];
}

const TownsPlace *TownsWorld::getPlace(int world, TownsMapKind kind) {
	for (const TownsPlace &place : PLACES) {
		if (place._world == world && place._kind == kind)
			return &place;
	}
	return nullptr;
}

const TownsPlace *TownsWorld::findPlace(int world, int x, int y) {
	if (x < 0 || y < 0)
		return nullptr;

	for (const TownsPlace &place : PLACES) {
		if (place._world == world && place._x == x && place._y == y)
			return &place;
	}
	return nullptr;
}

const TownsSign *TownsWorld::findSign(int world, int x, int y) {
	for (const TownsSign &sign : SIGNS) {
		if (sign._world == world && sign._x == x && sign._y == y)
			return &sign;
	}
	return nullptr;
}

const char *TownsWorld::getTileKey(int tile) {
	for (const TileName &name : TILE_NAMES) {
		if (name._tile == tile)
			return name._key;
	}
	return nullptr;
}

TownsShopType TownsWorld::getShop(TownsMapKind kind, int x, int y) {
	static const TownsShopType VILLAGE_SHOPS[] = {
		TSHOP_ORACLE, TSHOP_FOOD, TSHOP_WIZARD, TSHOP_CLERIC
	};
	static const TownsShopType TOWNE_SHOPS[] = {
		TSHOP_WEAPONS, TSHOP_ARMOUR, TSHOP_PUB, TSHOP_TRANSPORT
	};
	const int quarter = (y < TOWNS_MAP_SIZE / 2 ? 0 : 2) + (x < TOWNS_MAP_SIZE / 2 ? 0 : 1);

	switch (kind) {
	case TMAP_VILLAGE:
	case TMAP_CASTLE:
		return VILLAGE_SHOPS[quarter];
	case TMAP_TOWNE:
		return TOWNE_SHOPS[quarter];
	default:
		return TSHOP_NONE;
	}
}

TownsPosition TownsWorld::getTimeGate(int era, int phase) {
	assert(era >= 0 && era < kEras && phase >= 0 && phase < kGatePhases);
	const TownsPosition pos = { era, TIME_GATES[era][phase][0], TIME_GATES[era][phase][1] };
	return pos;
}

TownsPosition TownsWorld::getGateGoal(int era, int phase) {
	assert(era >= 0 && era < kEras && phase >= 0 && phase < kGatePhases);
	// The last gate of 2008 A.D. is the odd one out, it leads to the first
	// place of the Time of Legends
	const int goal = GATE_GOALS[era][phase];
	return getTimeGate(goal, goal == TWORLD_LEGENDS ? 0 : phase);
}

int TownsWorld::findPlanet(int x, int y, int z) {
	for (const Planet &planet : PLANETS) {
		if (planet._x == x && planet._y == y && planet._z == z)
			return planet._world;
	}
	return TWORLD_NONE;
}

} // namespace Data
} // namespace Ultima2
} // namespace Ultima
