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
#include "ultima/ultima1/data/map.h"

namespace Ultima {
namespace Ultima1 {
namespace Data {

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
		addVehicle(tile - TTILE_FIRST_VEHICLE + TVEHICLE_HORSE, x, y);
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

TownsMoveResult TownsWorld::checkMove(int x, int y, int vehicle) const {
	const int tile = getTile(x, y);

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

void TownsWorld::addVehicle(int vehicle, int x, int y) {
	TownsEntity entity;
	entity._tile = vehicle - TVEHICLE_HORSE + TTILE_FIRST_VEHICLE;
	entity._x = x;
	entity._y = y;
	entity._sprite = getVehicleSprite(vehicle);
	_entities.push_back(entity);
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
