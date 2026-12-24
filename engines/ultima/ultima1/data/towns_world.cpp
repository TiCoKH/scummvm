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

#include "ultima/ultima1/data/towns_world.h"

#include "common/file.h"
#include "common/textconsole.h"
#include "common/util.h"
#include "ultima/ultima1/ultima1.h"
#include "ultima/ultima1/data/map.h"

namespace Ultima {
namespace Ultima1 {
namespace Data {

static const int MONSTER_TYPES = TTILE_LAST_MONSTER - TTILE_FIRST_MONSTER + 1;
static const int FIRST_MONSTER_SPRITE = 22;

// The first four live in the water, and the next five in the woods
static const int SEA_MONSTERS = 4;
static const int LAST_WOODS_MONSTER = 8;
static const int HIDDEN_ARCHER = 6;
static const int EVIL_TRENT = 8;

static const byte MONSTER_HITS[MONSTER_TYPES] = {
	4, 6, 8, 10, 1, 2, 4, 6, 8, 2, 4, 6, 8, 9, 10
};

static const byte MONSTER_POWERS[MONSTER_TYPES] = {
	10, 5, 4, 3, 2, 1, 4, 6, 8, 10, 1, 2, 4, 6, 8
};

// From the horse to the time machine
static const byte VEHICLE_POWERS[] = { 4, 4, 4, 5, 5, 5, 6 };

// Of 255, for each 1000 points of experience
static const byte SPAWN_CHANCES[] = { 35, 55, 75, 95, 115, 135, 155, 175, 195, 205 };

// Percentage of the turns that a monster can move, for each vehicle
static const byte MOVE_CHANCES[] = { 100, 50, 33, 100, 50, 25, 10, 10 };

static int getRandomNumber(int min, int max) {
	return g_engine->getRandomNumber(min, max);
}

bool TownsWorld::load(const TownsCharacter &character) {
	_entities.clear();
	_map.resize(OVERWORLD_SIZE);

	Common::File f;
	if (!f.open("MAP1.MP1") || f.read(&_map[0], OVERWORLD_SIZE) != OVERWORLD_SIZE) {
		warning("TownsWorld: Could not read MAP1.MP1");
		_map.clear();
		return false;
	}

	int count = 0;
	for (int i = TVEHICLE_HORSE; i <= TVEHICLE_TIME_MACHINE; ++i)
		count += MAX(character._vehicles[i], 0);

	for (int i = 0; i < MIN(count, TOWNS_SAVED_VEHICLES); ++i) {
		const int tile = character._vehicleTiles[i];
		const int x = character._vehicleX[i];
		const int y = character._vehicleY[i];

		if (!isVehicle(tile) || x < 0 || x >= OVERWORLD_WIDTH ||
				y < 0 || y >= OVERWORLD_HEIGHT) {
			warning("TownsWorld: Skipped invalid vehicle %d", i);
			continue;
		}
		addVehicle(tile - TTILE_FIRST_VEHICLE + TVEHICLE_HORSE, x, y, character._hits);
	}

	return true;
}

void TownsWorld::storeVehicles(TownsCharacter &character) const {
	for (int i = TVEHICLE_HORSE; i <= TVEHICLE_TIME_MACHINE; ++i)
		character._vehicles[i] = 0;
	for (int i = 0; i < TOWNS_SAVED_VEHICLES; ++i) {
		character._vehicleTiles[i] = 0;
		character._vehicleX[i] = -1;
		character._vehicleY[i] = -1;
	}

	int count = 0;
	if (character._vehicle != TVEHICLE_FOOT) {
		storeVehicle(character, count++,
			character._vehicle - TVEHICLE_HORSE + TTILE_FIRST_VEHICLE,
			character._mapX, character._mapY);
	}
	for (const TownsEntity &entity : _entities) {
		if (isVehicle(entity._tile) && count < TOWNS_SAVED_VEHICLES)
			storeVehicle(character, count++, entity._tile, entity._x, entity._y);
	}
	character._entityCount = _entities.size();
}

byte TownsWorld::getTerrain(int x, int y) const {
	return _map[wrapY(y) * OVERWORLD_WIDTH + wrapX(x)];
}

int TownsWorld::getTile(int x, int y) const {
	x = wrapX(x);
	y = wrapY(y);
	for (const TownsEntity &entity : _entities) {
		if (entity._x == x && entity._y == y)
			return entity._tile;
	}
	return getTerrain(x, y);
}

TownsEntity *TownsWorld::findEntity(int x, int y) {
	for (TownsEntity &entity : _entities) {
		if (entity._x == wrapX(x) && entity._y == wrapY(y))
			return &entity;
	}
	return nullptr;
}

void TownsWorld::removeEntity(int x, int y) {
	for (uint i = 0; i < _entities.size(); ++i) {
		if (_entities[i]._x == wrapX(x) && _entities[i]._y == wrapY(y)) {
			_entities.remove_at(i);
			return;
		}
	}
}

bool TownsWorld::boardVehicle(TownsCharacter &character) {
	for (uint i = 0; i < _entities.size(); ++i) {
		const TownsEntity &entity = _entities[i];
		if (entity._x == character._mapX && entity._y == character._mapY &&
				isVehicle(entity._tile)) {
			character._vehicle = entity._tile - TTILE_FIRST_VEHICLE + TVEHICLE_HORSE;
			_entities.remove_at(i);
			return true;
		}
	}
	return false;
}

bool TownsWorld::leaveVehicle(TownsCharacter &character) {
	const int tile = getTile(character._mapX, character._mapY);
	if ((tile >= TTILE_MOUNTAINS && tile <= TTILE_CASTLE) ||
			tile == TTILE_LANDMARK || isVehicle(tile))
		return false;

	// There must be land within two steps
	bool land = false;
	for (int y = -2; y <= 2; ++y) {
		for (int x = -2; x <= 2; ++x) {
			if (!isWater(getTerrain(character._mapX + x, character._mapY + y)))
				land = true;
		}
	}
	if (!land)
		return false;

	addVehicle(character._vehicle, character._mapX, character._mapY);
	character._vehicle = TVEHICLE_FOOT;
	return true;
}

Common::Array<int> TownsWorld::getVehicleGoods(int cityX, int cityY, int turnCount) const {
	const int MAX_VEHICLES = 15;
	const int ADVANCED_TURNS = 3000;

	int count = 0;
	bool hasShuttle = false;
	for (const TownsEntity &entity : _entities) {
		// The time machine doesn't count
		if (isVehicle(entity._tile) && entity._tile != TTILE_LAST_VEHICLE)
			++count;
		if (entity._tile == TTILE_FIRST_VEHICLE + TVEHICLE_SHUTTLE - TVEHICLE_HORSE)
			hasShuttle = true;
	}

	Common::Array<int> goods;
	for (int i = TVEHICLE_HORSE; i <= TVEHICLE_SHUTTLE; ++i) {
		const bool allowed = i == TVEHICLE_SHUTTLE ? !hasShuttle : count < MAX_VEHICLES;
		int x, y;
		if (allowed && (i < TVEHICLE_AIRCAR || turnCount > ADVANCED_TURNS) &&
				findParkingPlace(i, cityX, cityY, x, y))
			goods.push_back(i);
	}
	return goods;
}

void TownsWorld::deliverVehicle(int vehicle, int cityX, int cityY) {
	int x, y;
	if (findParkingPlace(vehicle, cityX, cityY, x, y))
		addVehicle(vehicle, x, y);
}

void TownsWorld::deliverTimeMachine() {
	// The original takes random positions until it finds woods, but on the map
	// of the castle that is still loaded. These are the only two possible ones.
	static const byte PLACES[][2] = { { 17, 18 }, { 17, 20 } };

	const int first = getRandomNumber(0, 1);
	for (int i = 0; i < ARRAYSIZE(PLACES); ++i) {
		const byte *place = PLACES[(first + i) % ARRAYSIZE(PLACES)];
		if (!findEntity(place[0], place[1])) {
			addVehicle(TVEHICLE_TIME_MACHINE, place[0], place[1]);
			return;
		}
	}
}

int TownsWorld::countVehicles(int vehicle, const TownsCharacter &character) const {
	int count = character._vehicle == vehicle ? 1 : 0;
	for (const TownsEntity &entity : _entities) {
		if (entity._tile == vehicle - TVEHICLE_HORSE + TTILE_FIRST_VEHICLE)
			++count;
	}
	return count;
}

TownsMoveResult TownsWorld::checkMove(int x, int y, int vehicle) const {
	const int tile = getTile(x, y);

	if (isMonster(tile))
		return TMOVE_MONSTER;
	if (tile == TTILE_MOUNTAINS)
		return TMOVE_MOUNTAINS;
	if (isWater(tile)) {
		return (vehicle == TVEHICLE_RAFT || vehicle == TVEHICLE_FRIGATE ||
			vehicle == TVEHICLE_AIRCAR) ? TMOVE_OK : TMOVE_WATER;
	}
	if (tile == TTILE_WOODS && vehicle == TVEHICLE_AIRCAR)
		return TMOVE_AIRCAR_WOODS;
	if (vehicle == TVEHICLE_FRIGATE)
		return TMOVE_FRIGATE_LAND;
	if (vehicle == TVEHICLE_RAFT)
		return TMOVE_RAFT_LAND;
	if (vehicle >= TVEHICLE_SHUTTLE)
		return TMOVE_VEHICLE;
	if (vehicle == TVEHICLE_HORSE)
		return TMOVE_OK;

	if (tile == 12 || (tile >= 15 && tile <= 17) || (tile >= 36 && tile <= 63))
		return TMOVE_SILENT;
	return TMOVE_OK;
}

void TownsWorld::spawnMonster(const TownsCharacter &character) {
	const int MIN_DISTANCE = 6;		// Just out of sight
	const int MAX_DISTANCE = 15;

	int count = 0;
	for (const TownsEntity &entity : _entities)
		count += isMonster(entity._tile) ? 1 : 0;

	const int level = CLIP<int>(character._experience / 1000, 0, ARRAYSIZE(SPAWN_CHANCES) - 1);
	if (count >= kMaxMonsters || getRandomNumber(1, 255) >= SPAWN_CHANCES[level])
		return;

	const int type = getRandomNumber(0, MONSTER_TYPES * 10 - 1) / 10;
	int x, y;
	bool isHome;
	do {
		x = getRandomNumber(MIN_DISTANCE, MAX_DISTANCE);
		y = getRandomNumber(MIN_DISTANCE, MAX_DISTANCE);
		x = wrapX(character._mapX + (getRandomNumber(0, 1) ? x : -x));
		y = wrapY(character._mapY + (getRandomNumber(0, 1) ? y : -y));

		const int tile = getTile(x, y);
		if (type < SEA_MONSTERS)
			isHome = tile == TTILE_WATER || tile == TTILE_COAST;
		else
			isHome = tile == (type <= LAST_WOODS_MONSTER ? TTILE_WOODS : TTILE_GRASS);
	} while (!isHome && !isInland(x, y));

	// Often there is no place for it
	if (isHome && isInland(x, y))
		addEntity(TTILE_FIRST_MONSTER + type, x, y, FIRST_MONSTER_SPRITE + type * 2,
			MONSTER_HITS[type] * 10 + level + 2);
}

void TownsWorld::moveMonster(uint index, const TownsCharacter &character) {
	TownsEntity &monster = _entities[index];
	const int deltaX = character._mapX - monster._x;
	const int deltaY = character._mapY - monster._y;
	const int stepX = deltaX > 0 ? 1 : (deltaX < 0 ? -1 : 0);
	const int stepY = deltaY > 0 ? 1 : (deltaY < 0 ? -1 : 0);

	if (getRandomNumber(0, 1)) {
		if (!stepMonster(monster, 0, stepY, character._vehicle))
			stepMonster(monster, stepX, 0, character._vehicle);
	} else {
		if (!stepMonster(monster, stepX, 0, character._vehicle))
			stepMonster(monster, 0, stepY, character._vehicle);
	}
}

bool TownsWorld::removeAttacker(int x, int y) {
	for (uint i = 0; i < _entities.size(); ++i) {
		if (isMonster(_entities[i]._tile) && getReach(_entities[i], x, y) != 0) {
			_entities.remove_at(i);
			return true;
		}
	}
	return false;
}

void TownsWorld::removeMonsters(int continent) {
	for (int i = (int)_entities.size() - 1; i >= 0; --i) {
		const TownsEntity &entity = _entities[i];
		if (isMonster(entity._tile) && getContinent(entity._x, entity._y) == continent)
			_entities.remove_at(i);
	}
}

int TownsWorld::getReach(const TownsEntity &monster, int x, int y) {
	int reach = 1;
	switch (monster._tile - TTILE_FIRST_MONSTER) {
	case 2:		// Dragon turtle
	case 3:		// Pirate ship
	case HIDDEN_ARCHER:
	case 14:	// Wandering warlock
		reach = 3;
		break;
	default:
		break;
	}
	return MAX(ABS(x - monster._x), ABS(y - monster._y)) <= reach ? reach : 0;
}

int TownsWorld::getPower(int tile) {
	if (isMonster(tile))
		return MONSTER_POWERS[tile - TTILE_FIRST_MONSTER];
	return isVehicle(tile) ? VEHICLE_POWERS[tile - TTILE_FIRST_VEHICLE] : 1;
}

int TownsWorld::wrapX(int x) {
	return (x + OVERWORLD_WIDTH) % OVERWORLD_WIDTH;
}

int TownsWorld::wrapY(int y) {
	return (y + OVERWORLD_HEIGHT) % OVERWORLD_HEIGHT;
}

int TownsWorld::getContinent(int x, int y) {
	return (x > 83 ? 1 : 0) + (y > 77 ? 2 : 0);
}

bool TownsWorld::isWater(int tile) {
	return tile == TTILE_WATER || tile == TTILE_COAST ||
		(tile >= TTILE_FIRST_SHORE && tile <= TTILE_LAST_SHORE);
}

bool TownsWorld::isVehicle(int tile) {
	return tile >= TTILE_FIRST_VEHICLE && tile <= TTILE_LAST_VEHICLE;
}

bool TownsWorld::isMonster(int tile) {
	return tile >= TTILE_FIRST_MONSTER && tile <= TTILE_LAST_MONSTER;
}

int TownsWorld::getVehicleSprite(int vehicle) {
	return vehicle * 4 + 0x58;
}

bool TownsWorld::findParkingPlace(int vehicle, int cityX, int cityY, int &x, int &y) const {
	const bool floats = vehicle == TVEHICLE_RAFT || vehicle == TVEHICLE_FRIGATE;
	const bool rolls = vehicle == TVEHICLE_HORSE || vehicle == TVEHICLE_CART;

	// Woods are preferred for horses and carts, to leave the grass free
	for (int pass = rolls ? 0 : 1; pass < 2; ++pass) {
		for (int i = 0; i < 9; ++i) {
			x = wrapX(cityX + i % 3 - 1);
			y = wrapY(cityY + i / 3 - 1);
			const int tile = getTile(x, y);
			if (floats ? isWater(tile) : tile == (pass == 0 ? TTILE_WOODS : TTILE_GRASS))
				return true;
		}
	}
	return false;
}

void TownsWorld::addVehicle(int vehicle, int x, int y, int hits) {
	addEntity(vehicle - TVEHICLE_HORSE + TTILE_FIRST_VEHICLE, x, y,
		getVehicleSprite(vehicle), hits);
}

void TownsWorld::addEntity(int tile, int x, int y, int sprite, int hits) {
	TownsEntity entity;
	entity._tile = tile;
	entity._x = x;
	entity._y = y;
	entity._sprite = sprite;
	entity._hits = hits;
	_entities.push_back(entity);
}

bool TownsWorld::stepMonster(TownsEntity &monster, int deltaX, int deltaY, int vehicle) {
	if ((deltaX == 0 && deltaY == 0) || getRandomNumber(1, 100) > MOVE_CHANCES[vehicle])
		return false;

	const int type = monster._tile - TTILE_FIRST_MONSTER;
	const int x = wrapX(monster._x + deltaX);
	const int y = wrapY(monster._y + deltaY);
	const int tile = getTile(x, y);
	bool canEnter;
	if (type < SEA_MONSTERS) {
		canEnter = isWater(tile);
	} else if (type == HIDDEN_ARCHER || type == EVIL_TRENT) {
		canEnter = tile == TTILE_WOODS;
	} else if (tile >= TTILE_DUNGEON && tile <= TTILE_CASTLE) {
		monster._x = x;
		monster._y = y;
		return true;
	} else {
		canEnter = tile == TTILE_WOODS || tile == TTILE_GRASS;
	}
	if (!canEnter || !isInland(x, y))
		return false;

	monster._x = x;
	monster._y = y;
	return true;
}

bool TownsWorld::isInland(int x, int y) {
	return x % (OVERWORLD_WIDTH / 2) >= 5 && y % (OVERWORLD_HEIGHT / 2) >= 5;
}

void TownsWorld::storeVehicle(TownsCharacter &character, int index, int tile,
		int x, int y) {
	++character._vehicles[tile - TTILE_FIRST_VEHICLE + TVEHICLE_HORSE];
	character._vehicleTiles[index] = tile;
	character._vehicleX[index] = x;
	character._vehicleY[index] = y;
}

} // namespace Data
} // namespace Ultima1
} // namespace Ultima
