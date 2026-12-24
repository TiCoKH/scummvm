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
		TownsEntity entity;
		entity._tile = character._vehicleTiles[i];
		entity._x = character._vehicleX[i];
		entity._y = character._vehicleY[i];
		entity._sprite = entity._tile * 4 - 0x238;

		if (entity._tile < TTILE_FIRST_VEHICLE || entity._tile > TTILE_LAST_VEHICLE ||
				entity._x < 0 || entity._x >= OVERWORLD_WIDTH ||
				entity._y < 0 || entity._y >= OVERWORLD_HEIGHT) {
			warning("TownsWorld: Skipped invalid vehicle %d", i);
			continue;
		}
		_entities.push_back(entity);
	}

	return true;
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

} // namespace Data
} // namespace Ultima1
} // namespace Ultima
