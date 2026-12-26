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

#include "ultima/ultima3/data/towns_map.h"

#include "common/file.h"
#include "common/textconsole.h"
#include "common/util.h"

namespace Ultima {
namespace Ultima3 {
namespace Data {

// The way to the light in the castle of Exodus
static const int LIGHT_X = 32;
static const int EXODUS_WALL_Y = 11;
static const int LAVA_CENTER_Y = 6;

// In this row of Ambrosia there is a shore behind the doors
static const int AMBROSIA_SHORE_Y = 61;
static const byte AMBROSIA_SHORE_TILE = 0x14;

bool TownsMap::enterWorld() {
	if (!load("SOSARIA.MP3"))
		return false;

	_place = TPLACE_NONE;
	// The file has lava there
	setWorldTile(TPLACE_CASTLE_OF_EXODUS, TTILE_CASTLE);
	return true;
}

bool TownsMap::enterPlace(int place) {
	const TownsPlace &info = TownsWorld::getPlace(place);
	assert(info._kind != TMAP_DUNGEON);
	if (!load(info._file))
		return false;

	_place = place;
	if (info._kind == TMAP_AMBROSIA) {
		// The file has castles instead of the shrines
		for (byte &tile : _tiles) {
			if (tile == TTILE_CASTLE)
				tile = TTILE_SHRINE;
		}
	}
	return true;
}

bool TownsMap::isOutside(int x, int y) const {
	return _place != TPLACE_NONE && (x != wrap(x) || y != wrap(y));
}

byte TownsMap::getTile(int x, int y) const {
	if (isOutside(x, y))
		return TTILE_GRASS;
	return _tiles[wrap(y) * TOWNS_MAP_SIZE + wrap(x)];
}

byte TownsMap::getTerrain(int x, int y) const {
	const byte tile = getTile(x, y);
	if (tile == TTILE_SEA || (tile >= TTILE_FIRST_SHORE && tile <= TTILE_LAST_SHORE))
		return TTILE_WATER;
	return tile;
}

void TownsMap::getView(int x, int y, byte *tiles) const {
	const int CENTER = kViewTiles / 2;
	byte view[kViewTiles * kViewTiles];

	for (int row = 0; row < kViewTiles; ++row) {
		for (int column = 0; column < kViewTiles; ++column)
			view[row * kViewTiles + column] = getTile(x - CENTER + column, y - CENTER + row);
	}

	for (int row = 0; row < kViewTiles; ++row) {
		for (int column = 0; column < kViewTiles; ++column) {
			const int cell = row * kViewTiles + column;
			tiles[cell] = isHidden(view, column, row) ? (byte)kHiddenTile : view[cell];
		}
	}
}

TownsMoveResult TownsMap::checkMove(int x, int y) const {
	if (isOutside(x, y))
		return TMOVE_END;

	const byte tile = getTerrain(x, y);
	switch (tile) {
	case TTILE_WATER:
	case TTILE_MOUNTAIN:
	case TTILE_DOOR:
	case TTILE_FLOOR_3:
	case TTILE_WALL:
		return TMOVE_BLOCKED;
	default:
		break;
	}

	if (tile >= TTILE_FIRST_COUNTER && tile <= TTILE_LAST_COUNTER)
		return TMOVE_NO_WAY;
	return TMOVE_OK;
}

void TownsMap::openDoor(int x, int y) {
	if (getTile(x, y) != TTILE_DOOR)
		return;

	const bool isShore = _place == TPLACE_AMBROSIA && y == AMBROSIA_SHORE_Y;
	setTile(x, y, isShore ? (byte)AMBROSIA_SHORE_TILE : (byte)TTILE_TILE);
}

void TownsMap::breakWall() {
	setTile(LIGHT_X, EXODUS_WALL_Y, TTILE_TILE);
}

void TownsMap::spreadLava(int step) {
	// It starts next to the party, then there are two crosses and four squares
	if (step == 0) {
		setTile(LIGHT_X, LAVA_CENTER_Y + 1, TTILE_LAVA);
		return;
	}

	const bool isCross = step <= 2;
	const int size = isCross ? step : step - 2;
	for (int y = -size; y <= size; ++y) {
		for (int x = -size; x <= size; ++x) {
			if (!isCross || (x * y == 0 && ABS(x + y) == size))
				setTile(LIGHT_X + x, LAVA_CENTER_Y + y, TTILE_LAVA);
		}
	}
}

void TownsMap::setDawnVisible(bool isVisible) {
	if (_place == TPLACE_NONE)
		setWorldTile(TPLACE_DAWN, isVisible ? TTILE_TOWN : TTILE_FOREST);
}

bool TownsMap::load(const char *fileName) {
	Common::Array<byte> tiles(TOWNS_MAP_SIZE * TOWNS_MAP_SIZE);
	Common::File f;
	if (!f.open(fileName) || f.read(&tiles[0], tiles.size()) != tiles.size()) {
		warning("TownsMap: Could not read %s", fileName);
		return false;
	}

	_tiles = tiles;
	return true;
}

void TownsMap::setTile(int x, int y, byte tile) {
	_tiles[wrap(y) * TOWNS_MAP_SIZE + wrap(x)] = tile;
}

void TownsMap::setWorldTile(int place, byte tile) {
	const TownsPlace &info = TownsWorld::getPlace(place);
	setTile(info._x, info._y, tile);
}

bool TownsMap::isHidden(const byte *view, int x, int y) {
	const int CENTER = kViewTiles / 2;

	// Go to the party, first diagonally and then straight
	for (;;) {
		x += (x < CENTER) - (x > CENTER);
		y += (y < CENTER) - (y > CENTER);
		if (x == CENTER && y == CENTER)
			return false;

		const byte tile = view[y * kViewTiles + x];
		if (tile == TTILE_FOREST || tile == TTILE_MOUNTAIN || tile == TTILE_WALL)
			return true;
	}
}

} // namespace Data
} // namespace Ultima3
} // namespace Ultima
