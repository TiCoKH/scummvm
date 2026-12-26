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

#include "ultima/ultima3/data/towns_world_state.h"

#include "common/textconsole.h"
#include "common/util.h"
#include "ultima/ultima3/data/towns_map.h"
#include "ultima/ultima3/ultima3.h"

namespace Ultima {
namespace Ultima3 {
namespace Data {

static const char *const WORLD_FILE = "WORLD.UT3";
static const char *const WORLD_TITLE = "World data";

bool TownsWorldState::create() {
	// The original doesn't load the map. After its start the world stays
	// without the random monsters, later it uses the last map.
	TownsMap map;
	if (!map.enterWorld())
		return false;

	*this = TownsWorldState();
	int count = 0;
	for (const TownsPerson *p = TownsMonsters::getWorldStart(); p->_type != TMONSTER_NONE; ++p) {
		TownsMonster &monster = _monsters[count++];
		monster._type = p->_type;
		monster._tile = p->_tile;
		monster._x = p->_x;
		monster._y = p->_y;
		monster._mode = p->_mode;
	}

	assert(count + kRandomMonsters <= TOWNS_MONSTER_SLOTS);
	for (int i = 0; i < kRandomMonsters; ++i)
		addRandomMonster(map, _monsters[count + i]);
	return true;
}

TownsLoadResult TownsWorldState::load() {
	*this = TownsWorldState();

	TownsTextFile file;
	TownsLoadResult result = file.load(WORLD_FILE, WORLD_TITLE);
	if (result == TLOAD_OK) {
		synchronize(file);
		if (file.isDamaged())
			result = TLOAD_DAMAGED;
	}

	if (result != TLOAD_OK)
		*this = TownsWorldState();
	const bool isComplete = result == TLOAD_OK && cleanUp();
	if (!isComplete && result != TLOAD_MISSING) {
		warning("TownsWorldState: '%s' is damaged", WORLD_FILE);
		TownsTextFile::backUp(WORLD_FILE);
	}
	return result;
}

bool TownsWorldState::save() {
	TownsTextFile file;
	file.create(WORLD_TITLE);
	synchronize(file);
	return file.save(WORLD_FILE);
}

const TownsMonster *TownsWorldState::findMonster(int x, int y) const {
	for (const TownsMonster &monster : _monsters) {
		if (monster._type != TMONSTER_NONE && monster._x == x && monster._y == y)
			return &monster;
	}
	return nullptr;
}

void TownsWorldState::addRandomMonster(const TownsMap &map, TownsMonster &monster) const {
	const int TRIES = 65;
	const int kind = MIN(g_engine->getRandomNumber(TOWNS_SPAWN_COUNT - 1),
		g_engine->getRandomNumber(TOWNS_SPAWN_COUNT - 1));
	const TownsSpawn &spawn = TownsMonsters::getSpawn(kind);
	const TownsPosition gate = _moons.getGate();

	for (int i = 0; i < TRIES; ++i) {
		const int x = g_engine->getRandomNumber(TOWNS_MAP_SIZE - 1);
		const int y = g_engine->getRandomNumber(TOWNS_MAP_SIZE - 1);
		if (map.getTerrain(x, y) != spawn._terrain || findMonster(x, y) ||
				(x == gate._x && y == gate._y) || (x == _whirlpoolX && y == _whirlpoolY))
			continue;

		// Nothing starts in line with the party
		if (x != TownsWorld::kStartX && y != TownsWorld::kStartY) {
			monster._type = spawn._type;
			monster._tile = spawn._tile;
			monster._x = x;
			monster._y = y;
			monster._mode = TMODE_COMES;
		}
		return;
	}
}

void TownsWorldState::synchronize(TownsTextFile &file) {
	const struct {
		const char *_name;
		int TownsMonster::*_value;
	} FIELDS[] = {
		{ "MonsterToken%02d", &TownsMonster::_type },
		{ "MonsterSpid%02d", &TownsMonster::_tile },
		{ "MonsterX%02d", &TownsMonster::_x },
		{ "MonsterY%02d", &TownsMonster::_y },
		{ "MonsterMode%02d", &TownsMonster::_mode },
		{ "ChestTime%02d", &TownsMonster::_time }
	};
	for (const auto &field : FIELDS) {
		for (int i = 0; i < TOWNS_MONSTER_SLOTS; ++i)
			file.syncNumber(Common::String::format(field._name, i), _monsters[i].*field._value);
	}

	file.syncNumber("Whirl_X", _whirlpoolX);
	file.syncNumber("Whirl_Y", _whirlpoolY);
	file.syncNumber("Whirl_d_X", _whirlpoolStepX);
	file.syncNumber("Whirl_d_Y", _whirlpoolStepY);
	_moons.synchronize(file);
}

bool TownsWorldState::cleanUp() {
	bool isClean = true;
	for (TownsMonster &monster : _monsters) {
		if (monster._type == TMONSTER_NONE)
			continue;
		if (monster._type < TMONSTER_CHEST || monster._type > TMONSTER_SUNK_SHIP ||
				monster._tile < 0 || monster._tile > 0xff ||
				monster._x != TownsMap::wrap(monster._x) ||
				monster._y != TownsMap::wrap(monster._y)) {
			monster = TownsMonster();
			isClean = false;
		}
	}
	_whirlpoolX = TownsMap::wrap(_whirlpoolX);
	_whirlpoolY = TownsMap::wrap(_whirlpoolY);
	return isClean;
}

} // namespace Data
} // namespace Ultima3
} // namespace Ultima
