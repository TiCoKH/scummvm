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

#include "ultima/ultima1/data/towns_location.h"

#include "common/file.h"
#include "common/textconsole.h"
#include "common/util.h"
#include "ultima/ultima1/data/map.h"
#include "ultima/ultima1/data/towns_world.h"

namespace Ultima {
namespace Ultima1 {
namespace Data {

static const byte FIRST_WALL = 36;
static const byte LOCKED_DOOR = 12;
static const byte FLOOR = 9;

// Position in the world of the cities, the castles, the landmarks and the dungeons
static const byte LOCATIONS[][2] = {
	{ 39, 39 }, { 66, 41 }, { 25, 61 }, { 46, 28 }, { 52, 63 }, { 18, 34 }, { 70, 63 }, { 64, 22 },
	{ 126, 36 }, { 128, 63 }, { 148, 22 }, { 115, 43 }, { 150, 49 }, { 121, 15 }, { 150, 67 }, { 109, 61 },
	{ 42, 119 }, { 44, 92 }, { 64, 133 }, { 31, 112 }, { 66, 106 }, { 37, 140 }, { 66, 88 }, { 25, 94 },
	{ 128, 117 }, { 101, 119 }, { 142, 139 }, { 121, 106 }, { 115, 141 }, { 149, 112 }, { 97, 141 }, { 103, 100 },
	{ 40, 38 }, { 32, 27 }, { 125, 37 }, { 114, 29 }, { 41, 118 }, { 30, 126 }, { 127, 116 }, { 135, 105 },
	{ 36, 9 }, { 69, 10 }, { 96, 33 }, { 97, 66 }, { 13, 89 }, { 12, 122 }, { 131, 87 }, { 98, 88 },
	{ 48, 11 }, { 18, 13 }, { 53, 22 }, { 59, 29 }, { 29, 37 }, { 13, 43 }, { 62, 49 }, { 39, 60 },
	{ 38, 68 }, { 130, 10 }, { 100, 15 }, { 124, 26 }, { 155, 35 }, { 147, 36 }, { 98, 45 }, { 109, 50 },
	{ 116, 56 }, { 136, 59 }, { 52, 96 }, { 32, 99 }, { 25, 105 }, { 14, 110 }, { 63, 119 }, { 71, 120 },
	{ 40, 129 }, { 16, 140 }, { 46, 145 }, { 119, 89 }, { 149, 91 }, { 114, 100 }, { 108, 107 }, { 138, 115 },
	{ 154, 121 }, { 105, 127 }, { 128, 138 }, { 129, 146 }
};

// The two castles and then the eight cities, unused entries are left out
static const TownsPerson PEOPLE[][TOWNS_MAX_PEOPLE] = {
	{
		{ TPERSON_KING, 38, 9, 2000, 20 },
		{ TPERSON_PRINCESS, 40, 17, 1, 18 },
		{ TPERSON_GUARD, 6, 11, 500, 8 },
		{ TPERSON_GUARD, 22, 11, 500, 8 },
		{ TPERSON_GUARD, 22, 16, 500, 8 },
		{ TPERSON_GUARD, 30, 12, 500, 8 },
		{ TPERSON_GUARD, 30, 17, 500, 8 },
		{ TPERSON_GUARD, 41, 14, 500, 8 },
		{ TPERSON_JESTER, 40, 11, 1, 12 }
	},
	{
		{ TPERSON_KING, 30, 39, 2000, 20 },
		{ TPERSON_PRINCESS, 36, 37, 1, 18 },
		{ TPERSON_GUARD, 33, 47, 500, 8 },
		{ TPERSON_GUARD, 39, 47, 500, 8 },
		{ TPERSON_GUARD, 5, 43, 500, 8 },
		{ TPERSON_GUARD, 16, 38, 500, 8 },
		{ TPERSON_GUARD, 27, 36, 500, 8 },
		{ TPERSON_GUARD, 33, 36, 500, 8 },
		{ TPERSON_GUARD, 38, 40, 500, 8 },
		{ TPERSON_JESTER, 27, 49, 1, 12 }
	},
	{
		{ TPERSON_JESTER, 20, 70, 1, 14 },
		{ TPERSON_WENCH, 39, 71, 1, 16 },
		{ TPERSON_GUARD, 7, 74, 500, 8 },
		{ TPERSON_GUARD, 21, 81, 500, 8 },
		{ TPERSON_GUARD, 23, 67, 500, 8 },
		{ TPERSON_GUARD, 25, 73, 500, 8 },
		{ TPERSON_GUARD, 26, 81, 500, 8 },
		{ TPERSON_GUARD, 41, 73, 500, 8 },
		{ TPERSON_MERCHANT, 11, 68, 1, 10 },
		{ TPERSON_MERCHANT, 11, 79, 1, 10 },
		{ TPERSON_MERCHANT, 18, 79, 1, 10 },
		{ TPERSON_MERCHANT, 30, 68, 1, 10 },
		{ TPERSON_MERCHANT, 30, 77, 1, 10 },
		{ TPERSON_MERCHANT, 37, 68, 1, 10 }
	},
	{
		{ TPERSON_JESTER, 20, 104, 1, 14 },
		{ TPERSON_WENCH, 32, 98, 1, 16 },
		{ TPERSON_GUARD, 6, 105, 500, 8 },
		{ TPERSON_GUARD, 14, 103, 500, 8 },
		{ TPERSON_GUARD, 21, 96, 500, 8 },
		{ TPERSON_GUARD, 26, 111, 500, 8 },
		{ TPERSON_GUARD, 41, 102, 500, 8 },
		{ TPERSON_MERCHANT, 9, 111, 1, 10 },
		{ TPERSON_MERCHANT, 10, 98, 1, 10 },
		{ TPERSON_MERCHANT, 17, 98, 1, 10 },
		{ TPERSON_MERCHANT, 35, 96, 1, 10 },
		{ TPERSON_MERCHANT, 39, 107, 1, 10 }
	},
	{
		{ TPERSON_JESTER, 22, 128, 1, 14 },
		{ TPERSON_WENCH, 26, 130, 1, 16 },
		{ TPERSON_GUARD, 15, 135, 500, 8 },
		{ TPERSON_GUARD, 20, 140, 500, 8 },
		{ TPERSON_GUARD, 27, 140, 500, 8 },
		{ TPERSON_GUARD, 28, 134, 500, 8 },
		{ TPERSON_MERCHANT, 8, 137, 1, 10 },
		{ TPERSON_MERCHANT, 11, 128, 1, 10 },
		{ TPERSON_MERCHANT, 24, 126, 1, 10 },
		{ TPERSON_MERCHANT, 39, 126, 1, 10 }
	},
	{
		{ TPERSON_JESTER, 74, 17, 1, 14 },
		{ TPERSON_WENCH, 79, 8, 1, 16 },
		{ TPERSON_GUARD, 56, 12, 500, 8 },
		{ TPERSON_GUARD, 56, 16, 500, 8 },
		{ TPERSON_GUARD, 63, 21, 500, 8 },
		{ TPERSON_GUARD, 69, 12, 500, 8 },
		{ TPERSON_GUARD, 84, 21, 500, 8 },
		{ TPERSON_GUARD, 91, 16, 500, 8 },
		{ TPERSON_MERCHANT, 59, 6, 1, 10 },
		{ TPERSON_MERCHANT, 67, 6, 1, 10 },
		{ TPERSON_MERCHANT, 72, 6, 1, 10 },
		{ TPERSON_MERCHANT, 77, 6, 1, 10 },
		{ TPERSON_MERCHANT, 83, 6, 1, 10 },
		{ TPERSON_MERCHANT, 89, 6, 1, 10 }
	},
	{
		{ TPERSON_GUARD, 72, 37, 500, 8 },
		{ TPERSON_GUARD, 72, 50, 500, 8 },
		{ TPERSON_GUARD, 75, 37, 500, 8 },
		{ TPERSON_GUARD, 75, 50, 500, 8 },
		{ TPERSON_MERCHANT, 67, 43, 1, 10 },
		{ TPERSON_MERCHANT, 80, 43, 1, 10 }
	},
	{
		{ TPERSON_WENCH, 75, 69, 1, 16 },
		{ TPERSON_GUARD, 56, 66, 500, 8 },
		{ TPERSON_GUARD, 56, 81, 500, 8 },
		{ TPERSON_GUARD, 63, 74, 500, 8 },
		{ TPERSON_GUARD, 71, 80, 500, 8 },
		{ TPERSON_GUARD, 73, 75, 500, 8 },
		{ TPERSON_GUARD, 76, 80, 500, 8 },
		{ TPERSON_GUARD, 84, 74, 500, 8 },
		{ TPERSON_GUARD, 91, 66, 500, 8 },
		{ TPERSON_GUARD, 91, 81, 500, 8 },
		{ TPERSON_MERCHANT, 63, 69, 1, 10 },
		{ TPERSON_MERCHANT, 64, 78, 1, 10 },
		{ TPERSON_MERCHANT, 73, 67, 1, 10 },
		{ TPERSON_MERCHANT, 83, 78, 1, 10 },
		{ TPERSON_MERCHANT, 84, 69, 1, 10 }
	},
	{
		{ TPERSON_JESTER, 86, 109, 1, 14 },
		{ TPERSON_WENCH, 82, 101, 1, 16 },
		{ TPERSON_GUARD, 59, 106, 500, 8 },
		{ TPERSON_GUARD, 72, 109, 500, 8 },
		{ TPERSON_GUARD, 75, 109, 500, 8 },
		{ TPERSON_MERCHANT, 62, 99, 1, 10 },
		{ TPERSON_MERCHANT, 73, 99, 1, 10 },
		{ TPERSON_MERCHANT, 84, 98, 1, 10 }
	},
	{
		{ TPERSON_JESTER, 74, 135, 5, 14 },
		{ TPERSON_GUARD, 61, 137, 500, 8 },
		{ TPERSON_GUARD, 61, 140, 500, 8 },
		{ TPERSON_GUARD, 62, 132, 500, 8 },
		{ TPERSON_GUARD, 64, 130, 500, 8 },
		{ TPERSON_GUARD, 83, 142, 500, 8 },
		{ TPERSON_GUARD, 92, 133, 500, 8 },
		{ TPERSON_MERCHANT, 56, 138, 1, 10 },
		{ TPERSON_MERCHANT, 59, 126, 1, 10 },
		{ TPERSON_MERCHANT, 71, 126, 1, 10 },
		{ TPERSON_MERCHANT, 79, 126, 1, 10 },
		{ TPERSON_MERCHANT, 88, 141, 1, 10 },
		{ TPERSON_MERCHANT, 89, 126, 1, 10 }
	}
};

int TownsLocation::find(int worldX, int worldY) {
	for (int i = 0; i < ARRAYSIZE(LOCATIONS); ++i) {
		if (LOCATIONS[i][0] == worldX && LOCATIONS[i][1] == worldY)
			return i + 1;
	}
	return 0;
}

bool TownsLocation::enter(int number) {
	_map.resize(OVERWORLD_SIZE);

	Common::File f;
	if (!f.open("MAPTOWN.MP1") || f.read(&_map[0], OVERWORLD_SIZE) != OVERWORLD_SIZE) {
		warning("TownsLocation: Could not read MAPTOWN.MP1");
		return false;
	}

	_number = number;
	_isHostile = false;
	_keyLock = 0;
	_allowedItems = 0;
	_mapIndex = isInCastle() ? (number - 1) % kCastleMaps :
		kCastleMaps + (number - 1) % kCityMaps;

	_people.clear();
	for (const TownsPerson &person : PEOPLE[_mapIndex]) {
		if (person._type != TPERSON_NONE)
			_people.push_back(person);
	}

	if (isInCastle()) {
		const int doorRow = (19 + _mapIndex * 20) * OVERWORLD_WIDTH;
		_map[doorRow + 36] = LOCKED_DOOR;
		_map[doorRow + 40] = LOCKED_DOOR;
	}
	return true;
}

void TownsLocation::leave() {
	_number = 0;
	_people.clear();
}

int TownsLocation::startX() const {
	if (isInCastle())
		return 5;
	return _mapIndex < 5 ? 24 : 74;
}

int TownsLocation::startY() const {
	return _mapIndex % 5 * kRowsPerMap + (isInCastle() ? 14 : 22);
}

byte TownsLocation::getTile(int x, int y) const {
	return _map[TownsWorld::wrapY(y) * OVERWORLD_WIDTH + TownsWorld::wrapX(x)];
}

TownsObstacle TownsLocation::getObstacle(int x, int y) const {
	const int tile = getTile(x, y);
	if (tile == 0)
		return TOBSTACLE_WALL;

	for (const TownsPerson &person : _people) {
		if (person._x == x && person._y == y)
			return TOBSTACLE_PERSON;
	}

	const bool wall = tile == LOCKED_DOOR || (tile >= 15 && tile <= 17) ||
		(tile >= FIRST_WALL && tile <= 63);
	return (wall || TownsWorld::isWater(tile)) ? TOBSTACLE_WALL : TOBSTACLE_NONE;
}

bool TownsLocation::isPersonNear(TownsPersonType type, int x, int y) const {
	for (const TownsPerson &person : _people) {
		if (person._type == type && ABS(person._x - x) <= 1 && ABS(person._y - y) <= 1)
			return true;
	}
	return false;
}

TownsPerson *TownsLocation::findPerson(int x, int y) {
	for (TownsPerson &person : _people) {
		if (person._x == x && person._y == y)
			return &person;
	}
	return nullptr;
}

void TownsLocation::removePerson(int x, int y) {
	for (uint i = 0; i < _people.size(); ++i) {
		if (_people[i]._x == x && _people[i]._y == y) {
			_people.remove_at(i);
			return;
		}
	}
}

bool TownsLocation::isAtLock(int x, int y) const {
	const int tile = getTile(x, y);
	return isInCastle() && (tile == kFirstLock || tile == kFirstLock + 1);
}

bool TownsLocation::openDoor(int x, int y) {
	if (getTile(x, y) != _keyLock || y < 1)
		return false;

	_map[(y - 1) * OVERWORLD_WIDTH + x] = FLOOR;
	return true;
}

bool TownsLocation::takeAllowedItem() {
	if (_allowedItems == 0)
		return false;

	--_allowedItems;
	return true;
}

} // namespace Data
} // namespace Ultima1
} // namespace Ultima
