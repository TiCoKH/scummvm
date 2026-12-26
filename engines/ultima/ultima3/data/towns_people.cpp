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

#include "ultima/ultima3/data/towns_people.h"

#include "common/util.h"

namespace Ultima {
namespace Ultima3 {
namespace Data {

struct CombatName {
	byte _tile;
	const char *_key;
};

// In combat the pirates look like thieves (0x2e). The original forgot to give
// a number for their experience.
static const TownsMonsterInfo MONSTERS[] = {
	{ TMONSTER_HORSE, 112, 6, 0x71, 1 },
	{ TMONSTER_SERPENT, 224, 15, 0x68, 1 },
	{ TMONSTER_MON_WAR, 240, 20, 0x66, 1 },
	{ TMONSTER_PIRATE, 128, 0, 0x7c, 1 },
	{ TMONSTER_MERCHANT, 32, 1, 0x38, 1 },
	{ TMONSTER_JESTER, 32, 2, 0x3a, 1 },
	{ TMONSTER_GUARD, 300, 15, 0x36, 1 },
	{ TMONSTER_BRITISH, 240, 0, 0x6a, 1 },
	{ TMONSTER_FIGHTER, 192, 8, 0x2c, 1 },
	{ TMONSTER_CLERIC, 96, 6, 0x32, 1 },
	{ TMONSTER_WIZARD, 160, 10, 0x30, 1 },
	{ TMONSTER_THIEF, 128, 5, 0x2e, 1 },
	{ TMONSTER_ORC, 48, 3, 0x3c, 3 },
	{ TMONSTER_SKELETON, 80, 4, 0x42, 3 },
	{ TMONSTER_GIANT, 112, 6, 0x48, 3 },
	{ TMONSTER_MANE, 180, 8, 0x54, 3 },
	{ TMONSTER_PINCHER, 192, 10, 0x4e, 3 },
	{ TMONSTER_DRAGON, 300, 15, 0x5a, 3 },
	{ TMONSTER_BALRON, 320, 20, 0x60, 3 },
	{ TMONSTER_GRASS, 32, 2, 0x94, 1 },
	{ TMONSTER_FLOOR, 48, 3, 0x94, 1 },
	{ TMONSTER_MIMIC, 80, 4, 0x94, 1 }
};

static const CombatName COMBAT_NAMES[] = {
	{ 0x2c, "fighter.fighter" },
	{ 0x2e, "fighter.thief" },
	{ 0x30, "fighter.wizard" },
	{ 0x32, "fighter.cleric" },
	{ 0x34, "fighter.ranger" },
	{ 0x36, "fighter.guard" },
	{ 0x38, "fighter.merchant" },
	{ 0x3a, "fighter.jester" },
	{ 0x3c, "fighter.orc" },
	{ 0x3e, "fighter.goblin" },
	{ 0x40, "fighter.troll" },
	{ 0x42, "fighter.skeleton" },
	{ 0x44, "fighter.ghoul" },
	{ 0x46, "fighter.zombie" },
	{ 0x48, "fighter.giant" },
	{ 0x4a, "fighter.golem" },
	{ 0x4c, "fighter.titan" },
	{ 0x4e, "fighter.pincher" },
	{ 0x50, "fighter.bradle" },
	{ 0x52, "fighter.snatch" },
	{ 0x54, "fighter.mane" },
	{ 0x56, "fighter.gargyle" },
	{ 0x58, "fighter.daemon" },
	{ 0x5a, "fighter.dragon" },
	{ 0x5c, "fighter.griffin" },
	{ 0x5e, "fighter.wyvern" },
	{ 0x60, "fighter.balron" },
	{ 0x62, "fighter.devil" },
	{ 0x64, "fighter.orcus" },
	{ 0x66, "fighter.mon_o_war" },
	{ 0x68, "fighter.sea_serpent" },
	{ 0x6a, "fighter.british" }
};

static const TownsSpawn SPAWNS[TOWNS_SPAWN_COUNT] = {
	{ TMONSTER_ORC, 2, 0x3c },
	{ TMONSTER_THIEF, 2, 0x2e },
	{ TMONSTER_SKELETON, 2, 0x42 },
	{ TMONSTER_FIGHTER, 2, 0x2c },
	{ TMONSTER_GIANT, 2, 0x48 },
	{ TMONSTER_MANE, 2, 0x54 },
	{ TMONSTER_SERPENT, 1, 0x68 },
	{ TMONSTER_PINCHER, 2, 0x4e },
	{ TMONSTER_WIZARD, 2, 0x30 },
	{ TMONSTER_MON_WAR, 1, 0x66 },
	{ TMONSTER_PIRATE, 1, 0x7c },
	{ TMONSTER_DRAGON, 2, 0x5a },
	{ TMONSTER_BALRON, 2, 0x60 }
};

static const TownsPerson WORLD_START[] = {
	{ TMONSTER_SNAKE_1, 10, 57, TMODE_STANDS, 0x81, 0 },
	{ TMONSTER_SNAKE_2, 10, 58, TMODE_STANDS, 0x83, 0 },
	{ TMONSTER_PIRATE, 54, 28, TMODE_COMES, 0x7c, 0 },
	{ TMONSTER_NONE, 0, 0, TMODE_STANDS, 0, 0 }
};

static const byte DUNGEON_TYPES[TOWNS_DUNGEON_MONSTERS] = {
	TMONSTER_SKELETON,
	TMONSTER_ORC,
	TMONSTER_GIANT,
	TMONSTER_PINCHER,
	TMONSTER_MANE,
	TMONSTER_DRAGON,
	TMONSTER_BALRON,
	TMONSTER_BALRON
};

const TownsMonsterInfo *TownsMonsters::getInfo(int type) {
	for (const TownsMonsterInfo &info : MONSTERS) {
		if (info._type == type)
			return &info;
	}
	return nullptr;
}

const char *TownsMonsters::getCombatNameKey(int type, int tile) {
	switch (type) {
	case TMONSTER_PIRATE:
		return "fighter.pirates";
	case TMONSTER_GRASS:
		return "fighter.grass";
	case TMONSTER_FLOOR:
		return "fighter.floor";
	case TMONSTER_MIMIC:
		return "fighter.chest";
	default:
		break;
	}

	for (const CombatName &name : COMBAT_NAMES) {
		if (name._tile == tile)
			return name._key;
	}
	return nullptr;
}

const TownsSpawn &TownsMonsters::getSpawn(int number) {
	assert(number >= 0 && number < TOWNS_SPAWN_COUNT);
	return SPAWNS[number];
}

const TownsPerson *TownsMonsters::getWorldStart() {
	return WORLD_START;
}

byte TownsMonsters::getDungeonMonster(int number) {
	assert(number >= 0 && number < TOWNS_DUNGEON_MONSTERS);
	return DUNGEON_TYPES[number];
}

Common::String TownsMonsters::getDialogKey(int dialog) {
	return Common::String::format("dialog.dialog%d", dialog);
}

} // namespace Data
} // namespace Ultima3
} // namespace Ultima
