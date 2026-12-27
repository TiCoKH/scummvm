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

#include "common/algorithm.h"
#include "common/textconsole.h"
#include "common/util.h"
#include "ultima/ultima3/data/towns_map.h"
#include "ultima/ultima3/ultima3.h"

namespace Ultima {
namespace Ultima3 {
namespace Data {

static const char *const WORLD_FILE = "WORLD.UT3";
static const char *const WORLD_TITLE = "World data:ULTIMA III for FM-TOWNS";

static const int CHEST_TILE = TownsWorld::kChestTile;
static const int HORSE_TILE = 0x71;
static const int SHIP_TILE = 0x75;
static const int PIRATE_SHIP_TILE = 0x77;
static const int SUNK_SHIP_TILE = 0x7b;
static const int DIM_LIGHT_TILE = 0x94;
static const int BROKEN_STATUE_TILE = 0x98;

// Turns until something vanishes
static const int REMAINS_TIME = 128;
static const int OLD_VEHICLE_TIME = 8;

static const int HORSE_DIALOG = 81;

static const int AMBROSIA_WHIRLPOOL_X = 32;
static const int AMBROSIA_WHIRLPOOL_Y = 58;
// Where the one in Sosaria is after that
static const int NEXT_WHIRLPOOL_X = 3;
static const int NEXT_WHIRLPOOL_MIN_Y = 7;
static const int NEXT_WHIRLPOOL_MAX_Y = 61;

static const int WHIRLPOOL_TURNS = 4;	// Until it moves, on average
static const int WHIRLPOOL_STEPS_X[] = { 0, 1, 1, 1, 0, -1, -1, -1 };
static const int WHIRLPOOL_STEPS_Y[] = { 1, 1, 0, -1, -1, -1, 0, 1 };

bool TownsMonster::isMoving() const {
	return (_mode == TMODE_WANDERS || _mode == TMODE_COMES) &&
		_type != TMONSTER_NONE && _type != TMONSTER_CHEST &&
		_type != TMONSTER_HORSE && _type != TMONSTER_SUNK_SHIP;
}

bool TownsMonster::isAnimated() const {
	return _type != TMONSTER_NONE && _type != TMONSTER_CHEST && _type != TMONSTER_SHIP &&
		_type != TMONSTER_PIRATE && _type != TMONSTER_SUNK_SHIP &&
		_tile != BROKEN_STATUE_TILE;
}

bool TownsWorldState::create() {
	const int TRIES = 65;

	// The original doesn't load the map. After its start the world stays
	// without the random monsters, later it uses the last map.
	TownsMap map;
	if (!map.enterWorld())
		return false;

	*this = TownsWorldState();
	const int count = addPeople(TownsMonsters::getWorldStart());

	assert(count + kRandomMonsters <= TOWNS_MONSTER_SLOTS);
	for (int i = 0; i < kRandomMonsters; ++i)
		addRandomMonster(map, _monsters[count + i], TownsWorld::kStartX, TownsWorld::kStartY,
			TRIES);
	return true;
}

Shared::TownsLoadResult TownsWorldState::load() {
	*this = TownsWorldState();

	Shared::TownsTextFile file;
	Shared::TownsLoadResult result = file.load(WORLD_FILE, WORLD_TITLE);
	if (result == Shared::TLOAD_OK) {
		synchronize(file);
		if (file.isDamaged())
			result = Shared::TLOAD_DAMAGED;
	}

	if (result != Shared::TLOAD_OK)
		*this = TownsWorldState();
	const bool isComplete = result == Shared::TLOAD_OK && cleanUp();
	if (!isComplete && result != Shared::TLOAD_MISSING) {
		warning("TownsWorldState: '%s' is damaged", WORLD_FILE);
		Shared::TownsTextFile::backUp(WORLD_FILE);
	}
	return result;
}

bool TownsWorldState::save() {
	assert(!_isInPlace);
	Shared::TownsTextFile file;
	file.create(WORLD_TITLE);
	synchronize(file);
	return file.save(WORLD_FILE);
}

void TownsWorldState::enterPlace(int place) {
	const TownsPlace &info = TownsWorld::getPlace(place);

	if (!_isInPlace)
		Common::copy(_monsters, _monsters + TOWNS_MONSTER_SLOTS, _storedMonsters);
	_isInPlace = true;
	_isInAmbrosia = info._kind == TMAP_AMBROSIA;
	if (_isInAmbrosia) {
		_storedWhirlpoolX = NEXT_WHIRLPOOL_X;
		_storedWhirlpoolY = g_engine->getRandomNumber(NEXT_WHIRLPOOL_MAX_Y -
			NEXT_WHIRLPOOL_MIN_Y) + NEXT_WHIRLPOOL_MIN_Y;
		_whirlpoolX = AMBROSIA_WHIRLPOOL_X;
		_whirlpoolY = AMBROSIA_WHIRLPOOL_Y;
	}

	int count = addPeople(info._people);
	for (const TownsPosition *chest = info._chests; chest && chest->_x >= 0; ++chest) {
		assert(count < TOWNS_MONSTER_SLOTS);
		TownsMonster &monster = _monsters[count++];
		monster._type = TMONSTER_CHEST;
		monster._tile = CHEST_TILE;
		monster._x = chest->_x;
		monster._y = chest->_y;
	}
}

void TownsWorldState::leavePlace() {
	if (_isInPlace)
		Common::copy(_storedMonsters, _storedMonsters + TOWNS_MONSTER_SLOTS, _monsters);
	if (_isInAmbrosia) {
		_whirlpoolX = _storedWhirlpoolX;
		_whirlpoolY = _storedWhirlpoolY;
	}
	_isInPlace = false;
	_isInAmbrosia = false;
}

TownsMonster *TownsWorldState::findMonster(int x, int y) {
	for (TownsMonster &monster : _monsters) {
		if (monster._type != TMONSTER_NONE && monster._x == x && monster._y == y)
			return &monster;
	}
	return nullptr;
}

const TownsMonster *TownsWorldState::findMonster(int x, int y) const {
	for (const TownsMonster &monster : _monsters) {
		if (monster._type != TMONSTER_NONE && monster._x == x && monster._y == y)
			return &monster;
	}
	return nullptr;
}

bool TownsWorldState::isGate(int x, int y) const {
	const TownsPosition gate = _moons.getGate();
	return x == gate._x && y == gate._y;
}

int TownsWorldState::getObject(const TownsMap &map, int x, int y) const {
	if (isWhirlpool(x, y))
		return TMONSTER_WHIRLPOOL;

	const TownsMonster *monster = findMonster(x, y);
	if (monster)
		return monster->_type;
	return !_isInPlace && isGate(x, y) ? (int)TTILE_MOON_GATE : map.getTerrain(x, y);
}

void TownsWorldState::passTurn() {
	for (TownsMonster &monster : _monsters) {
		const bool canVanish = monster._type == TMONSTER_CHEST || monster._type == TMONSTER_HORSE ||
			monster._type == TMONSTER_SHIP || monster._type == TMONSTER_SUNK_SHIP;
		if (canVanish && monster._time > 0 && --monster._time == 0)
			monster._type = TMONSTER_NONE;
	}
}

bool TownsWorldState::moveMonster(const TownsMap &map, TownsMonster &monster,
		int partyX, int partyY) {
	int x;
	int y;

	if (_isInPlace && monster._mode == TMODE_WANDERS) {
		if (g_engine->getRandomNumber(9) <= 4)
			return true;
		x = monster._x + g_engine->getRandomNumber(2) - 1;
		y = monster._y + g_engine->getRandomNumber(2) - 1;
		// People don't leave
		if (x <= 0 || x >= TOWNS_MAP_SIZE - 1 || y <= 0 || y >= TOWNS_MAP_SIZE - 1)
			return true;
	} else {
		// It doesn't know that the world goes around
		x = monster._x + (partyX > monster._x) - (partyX < monster._x);
		y = monster._y + (partyY > monster._y) - (partyY < monster._y);
		if (x == partyX && y == partyY)
			return false;
	}

	if (!canStay(map, monster, x, y, partyX, partyY)) {
		if (canStay(map, monster, monster._x, y, partyX, partyY))
			x = monster._x;
		else if (canStay(map, monster, x, monster._y, partyX, partyY))
			y = monster._y;
		else
			return true;
	}

	if (g_engine->getRandomNumber(9) >= 3) {
		monster._x = x;
		monster._y = y;
	}
	return true;
}

void TownsWorldState::spawnMonsters(const TownsMap &map, int partyX, int partyY) {
	if (g_engine->getRandomNumber(0x87) >= 0x80)
		return;

	for (int i = 0; i < kNewMonsters; ++i) {
		if (_monsters[i]._type == TMONSTER_NONE)
			addRandomMonster(map, _monsters[i], partyX, partyY);
	}
}

void TownsWorldState::leaveRemains(const TownsMap &map, TownsMonster &monster,
		bool isPartyOnShip) {
	const bool isPirate = monster._type == TMONSTER_PIRATE;
	monster._type = TMONSTER_NONE;
	monster._mode = TMODE_STANDS;
	monster._time = REMAINS_TIME;

	if (isPirate) {
		monster._type = isPartyOnShip ? TMONSTER_SUNK_SHIP : TMONSTER_SHIP;
		monster._tile = isPartyOnShip ? SUNK_SHIP_TILE : PIRATE_SHIP_TILE;
		// The party needs one to leave Ambrosia
		if (_isInAmbrosia)
			monster._time = -1;
	} else if (getObject(map, monster._x, monster._y) != TTILE_WATER) {
		monster._type = TMONSTER_CHEST;
		monster._tile = CHEST_TILE;
	}
}

void TownsWorldState::leaveVehicle(int type, int x, int y) {
	TownsMonster *vehicle = nullptr;
	for (TownsMonster &monster : _monsters) {
		if (monster._type == TMONSTER_NONE) {
			vehicle = &monster;
			break;
		}
	}
	// It is lost if there are too many monsters
	if (!vehicle)
		return;

	for (TownsMonster &monster : _monsters) {
		if (monster._type == type && !_isInPlace)
			monster._time = OLD_VEHICLE_TIME;
	}
	*vehicle = TownsMonster();
	vehicle->_type = type;
	vehicle->_tile = type == TMONSTER_HORSE ? HORSE_TILE : SHIP_TILE;
	vehicle->_x = x;
	vehicle->_y = y;
	vehicle->_dialog = HORSE_DIALOG;
}

void TownsWorldState::callGuards(bool withKing) {
	for (TownsMonster &monster : _monsters) {
		if (monster._type == TMONSTER_GUARD || (withKing && monster._type == TMONSTER_BRITISH))
			monster._mode = TMODE_COMES;
	}
}

bool TownsWorldState::moveWhirlpool(const TownsMap &map, int partyX, int partyY) {
	const int TRIES = 100;

	if (g_engine->getRandomNumber(WHIRLPOOL_TURNS - 1) != 0)
		return false;

	bool isNewStep = g_engine->getRandomNumber(7) <= 1;
	for (int i = 0; i < TRIES; ++i) {
		if (isNewStep) {
			const int step = g_engine->getRandomNumber(ARRAYSIZE(WHIRLPOOL_STEPS_X) - 1);
			_whirlpoolStepX = WHIRLPOOL_STEPS_X[step];
			_whirlpoolStepY = WHIRLPOOL_STEPS_Y[step];
		}
		isNewStep = true;

		const int x = TownsMap::wrap(_whirlpoolX + _whirlpoolStepX);
		const int y = TownsMap::wrap(_whirlpoolY + _whirlpoolStepY);
		const int object = getObject(map, x, y);
		if ((x == partyX && y == partyY) ||
				(object != TTILE_WATER && object != TMONSTER_SHIP))
			continue;

		_whirlpoolX = x;
		_whirlpoolY = y;
		if (object == TMONSTER_SHIP)
			findMonster(x, y)->_type = TMONSTER_NONE;
		return object == TMONSTER_SHIP;
	}
	return false;
}

void TownsWorldState::breakStatue(int number) {
	for (TownsMonster &monster : _monsters) {
		if (monster._type == TMONSTER_EXODUS && number-- == 0)
			monster._tile = BROKEN_STATUE_TILE;
	}
}

void TownsWorldState::dimLight() {
	for (TownsMonster &monster : _monsters) {
		if (monster._type == TMONSTER_MAGIC)
			monster._tile = DIM_LIGHT_TILE;
	}
}

int TownsWorldState::addPeople(const TownsPerson *people) {
	int count = 0;

	Common::fill(_monsters, _monsters + TOWNS_MONSTER_SLOTS, TownsMonster());
	for (const TownsPerson *p = people; p && p->_type != TMONSTER_NONE; ++p) {
		assert(count < TOWNS_MONSTER_SLOTS);
		TownsMonster &monster = _monsters[count++];
		monster._type = p->_type;
		monster._tile = p->_tile;
		monster._x = p->_x;
		monster._y = p->_y;
		monster._mode = p->_mode;
		monster._dialog = p->_dialog;
	}
	return count;
}

void TownsWorldState::addRandomMonster(const TownsMap &map, TownsMonster &monster,
		int partyX, int partyY, int tries) {
	const int kind = MIN(g_engine->getRandomNumber(TOWNS_SPAWN_COUNT - 1),
		g_engine->getRandomNumber(TOWNS_SPAWN_COUNT - 1));
	const TownsSpawn &spawn = TownsMonsters::getSpawn(kind);

	while (tries < 0 || tries-- > 0) {
		const int x = g_engine->getRandomNumber(TOWNS_MAP_SIZE - 1);
		const int y = g_engine->getRandomNumber(TOWNS_MAP_SIZE - 1);
		if (getObject(map, x, y) != spawn._terrain || (x == partyX && y == partyY))
			continue;

		// Nothing starts in line with the party
		if (x != partyX && y != partyY) {
			monster = TownsMonster();
			monster._type = spawn._type;
			monster._tile = spawn._tile;
			monster._x = x;
			monster._y = y;
			monster._mode = TMODE_COMES;
		}
		return;
	}
}

bool TownsWorldState::canStay(const TownsMap &map, const TownsMonster &monster, int x, int y,
		int partyX, int partyY) const {
	if ((x == partyX && y == partyY) || isWhirlpool(x, y))
		return false;

	const TownsMonster *other = findMonster(x, y);
	if (other && other != &monster)
		return false;

	const int terrain = map.getTerrain(x, y);
	if (monster._type == TMONSTER_GRASS)
		return terrain == TTILE_GRASS;
	if (monster._type >= TMONSTER_SERPENT && monster._type <= TMONSTER_PIRATE)
		return terrain == TTILE_WATER;

	switch (terrain) {
	case TTILE_GRASS:
	case TTILE_BUSH:
	case TTILE_FOREST:
	case TTILE_TILE:
	case TTILE_CARPET:
	case TTILE_CARPET_2:
	case TTILE_FLOOR:
	case TTILE_FLOOR_2:
		return true;
	default:
		return false;
	}
}

void TownsWorldState::synchronize(Shared::TownsTextFile &file) {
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
		// Not in the file
		if (monster._type == TMONSTER_HORSE)
			monster._dialog = HORSE_DIALOG;
	}
	_whirlpoolX = TownsMap::wrap(_whirlpoolX);
	_whirlpoolY = TownsMap::wrap(_whirlpoolY);
	return isClean;
}

} // namespace Data
} // namespace Ultima3
} // namespace Ultima
