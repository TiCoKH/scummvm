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

#include "ultima/ultima2/data/towns_map.h"

#include "common/algorithm.h"
#include "common/file.h"
#include "common/textconsole.h"

namespace Ultima {
namespace Ultima2 {
namespace Data {

// In the order of TownsMapKind
static const byte PLACE_TILES[] = {
	TTILE_BLANK, TTILE_VILLAGE, TTILE_TOWNE, TTILE_CASTLE, TTILE_TOWER, TTILE_DUNGEON
};

bool TownsMap::load() {
	_world = TWORLD_NONE;
	_place = nullptr;
	_maps.resize(kMapCount * kMapBytes);

	Common::File f;
	if (!f.open("MAP.MP2") || f.read(&_maps[0], _maps.size()) != _maps.size()) {
		warning("TownsMap: Could not read MAP.MP2");
		_maps.clear();
		return false;
	}

	convert();
	return true;
}

void TownsMap::enterWorld(int world) {
	assert(world >= 0 && world < TOWNS_WORLD_COUNT && !_maps.empty());

	_world = world;
	_place = nullptr;
	const byte *map = &_maps[(TownsWorld::getMap(world) - 1) * kMapBytes];
	_tiles.resize(kMapBytes);

	// The file has some of the places too, but with values that aren't converted
	for (int y = 0; y < TOWNS_MAP_SIZE; ++y) {
		for (int x = 0; x < TOWNS_MAP_SIZE; ++x) {
			byte &tile = _tiles[y * TOWNS_MAP_SIZE + x];
			tile = map[y * TOWNS_MAP_SIZE + x];
			if (const TownsPlace *place = TownsWorld::findPlace(world, x, y))
				tile = PLACE_TILES[place->_kind];
			else if (TownsWorld::findSign(world, x, y))
				tile = TTILE_SIGN;
		}
	}

	if (world < TownsWorld::kEras) {
		for (int phase = 0; phase < TownsWorld::kGatePhases; ++phase) {
			const TownsPosition gate = TownsWorld::getTimeGate(world, phase);
			_tiles[gate._y * TOWNS_MAP_SIZE + gate._x] = TTILE_CLOSED_GATE;
		}
	}
}

void TownsMap::enterPlace(const TownsPlace &place) {
	assert(place._world == _world);
	_place = &place;
	const byte *map = &_maps[(place._map - 1) * kMapBytes];
	Common::copy(map, map + kMapBytes, &_tiles[0]);
}

const byte *TownsMap::getDungeonMap(const TownsPlace &place) const {
	assert(place._map >= kFirstDungeonMap && place._map <= kLastDungeonMap);
	return &_maps[(place._map - 1) * kMapBytes];
}

bool TownsMap::isOutside(int x, int y) const {
	return _place && (x != wrap(x) || y != wrap(y));
}

bool TownsMap::isEdge(int x, int y) const {
	const int LAST = TOWNS_MAP_SIZE - 1;
	return _place && (x <= 0 || x >= LAST || y <= 0 || y >= LAST);
}

byte TownsMap::getTile(int x, int y) const {
	return _tiles[wrap(y) * TOWNS_MAP_SIZE + wrap(x)];
}

byte TownsMap::getTerrain(int x, int y) const {
	const byte tile = getTile(x, y);
	if (tile == TTILE_SEA || (tile >= TTILE_FIRST_SHORE && tile <= TTILE_LAST_SHORE))
		return TTILE_WATER;
	return tile;
}

void TownsMap::openDoor(int x, int y) {
	_tiles[wrap(y) * TOWNS_MAP_SIZE + wrap(x)] = TTILE_FLOOR;
}

void TownsMap::convert() {
	// Values without a tile become the tile before them, also across maps
	byte tile = TTILE_BLANK;
	for (uint i = 0; i < _maps.size(); ++i) {
		const int map = i / kMapBytes + 1;
		tile = map >= kFirstDungeonMap && map <= kLastDungeonMap ?
			convertDungeonValue(_maps[i], tile) : convertValue(_maps[i], tile);
		_maps[i] = tile;
	}
}

byte TownsMap::convertValue(byte value, byte previous) {
	switch (value) {
	case 0:
		return TTILE_SEA;
	case 1:
		return TTILE_MARSH;
	case 2:
		return TTILE_GRASS;
	case 3:
		return TTILE_WOODS;
	case 4:
		return TTILE_MOUNTAIN;
	case 5:
		return TTILE_FORCE_FIELD;
	case 6:
		return TTILE_FLOOR;
	case 0xe:
		return TTILE_WALL;
	case 0xf:
	case 0x29:
	case 0x2a:
		return TTILE_COUNTER;
	case 0x33:
		return TTILE_DOOR;
	default:
		break;
	}

	// Letters without Q, and shores
	if (value >= 0x10 && value <= 0x1f)
		return value - 0x10 + TTILE_LETTER_A;
	if (value >= 0x20 && value <= 0x28)
		return value - 0x28 + TTILE_LETTER_Z;
	if (value >= 100)
		return value - 100 + TTILE_FIRST_SHORE;
	return previous;
}

byte TownsMap::convertDungeonValue(byte value, byte previous) {
	switch (value) {
	case 0:
		return 0;
	case 0x10:
		return 15;
	case 0x20:
		return 14;
	case 0x30:
		return 10;
	case 0x40:
		return 4;
	case 0x80:
		return 2;
	case 0xc0:
		return 1;
	case 0xe0:
		return 3;
	default:
		return previous;
	}
}

} // namespace Data
} // namespace Ultima2
} // namespace Ultima
