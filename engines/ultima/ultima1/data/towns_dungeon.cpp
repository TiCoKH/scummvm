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

#include "ultima/ultima1/data/towns_dungeon.h"

#include "common/system.h"
#include "common/util.h"

namespace Ultima {
namespace Ultima1 {
namespace Data {

// Places of the force fields. Even levels swap the columns and rows.
static const byte FIELD_COLUMNS[] = { 4, 8, 5, 2, 8, 1, 5, 4, 6, 1, 3, 7, 3, 9, 2, 6 };
static const byte FIELD_ROWS[] = { 1, 1, 2, 3, 3, 4, 4, 5, 5, 6, 6, 6, 8, 8, 9, 9 };

static const int LAST = TownsDungeon::kSize - 1;

static int getSign(int value) {
	return value > 0 ? 1 : (value < 0 ? -1 : 0);
}

int TownsMonster::questCastle() const {
	// The last type of every two levels, except for the first two
	return _type % 5 == 4 && _type > 4 ? (_type + 1) / 5 * 2 - 3 : -1;
}

void TownsDungeon::enter(int worldX, int worldY, int randomSeed) {
	_seed = worldX * 5 + worldY * 3 + randomSeed;
	_level = 1;
	_x = 1;
	_y = 1;
	_direction = TDIR_SOUTH;
	createLevel();
}

byte TownsDungeon::getTile(int ahead, int right) const {
	int x, y;
	return getPosition(ahead, right, x, y) ? _tiles[x][y] : (byte)TDUNGEON_FLOOR;
}

int TownsDungeon::getItem(int ahead, int right) const {
	int x, y;
	return getPosition(ahead, right, x, y) ? _items[x][y] : (int)TITEM_NONE;
}

void TownsDungeon::turn(int quarters) {
	_direction = (TownsDirection)((_direction + quarters) % 4);
}

bool TownsDungeon::stepForward() {
	const byte tile = getTile(1, 0);
	int x, y;
	if (tile == TDUNGEON_WALL || tile == TDUNGEON_FORCE_FIELD ||
			!getPosition(1, 0, x, y) || findMonster(x, y))
		return false;

	_x = x;
	_y = y;
	return true;
}

void TownsDungeon::climb() {
	_level += getTile(0, 0) == TDUNGEON_LADDER_UP ? -1 : 1;
	if (_level > 0)
		createLevel();
}

TownsMonster *TownsDungeon::getMonster(int ahead) {
	return const_cast<TownsMonster *>(
		static_cast<const TownsDungeon *>(this)->getMonster(ahead));
}

const TownsMonster *TownsDungeon::getMonster(int ahead) const {
	int x, y;
	return getPosition(ahead, 0, x, y) ? findMonster(x, y) : nullptr;
}

TownsMonster *TownsDungeon::findTarget(int range) {
	for (int ahead = 1; ahead <= range; ++ahead) {
		const byte tile = getTile(ahead, 0);
		if (tile == TDUNGEON_WALL || tile == TDUNGEON_SECRET_DOOR ||
				tile == TDUNGEON_FORCE_FIELD)
			return nullptr;

		// A door can be hit into, but not through
		TownsMonster *monster = getMonster(ahead);
		if (monster || tile == TDUNGEON_DOOR)
			return monster;
	}
	return nullptr;
}

bool TownsDungeon::canHit(const TownsMonster &monster) const {
	const byte tile = getTile(0, 0);
	const byte target = _tiles[monster._x][monster._y];
	if (tile == TDUNGEON_DOOR)
		return target == TDUNGEON_FLOOR || target == TDUNGEON_LADDER_DOWN ||
			target == TDUNGEON_LADDER_UP;
	// A created ladder can lead into a wall or field
	return tile != TDUNGEON_WALL && tile != TDUNGEON_SECRET_DOOR &&
		tile != TDUNGEON_FORCE_FIELD;
}

bool TownsDungeon::isNextTo(const TownsMonster &monster) const {
	return ABS(_x - monster._x) + ABS(_y - monster._y) == 1;
}

bool TownsDungeon::canAttack(const TownsMonster &monster) const {
	const byte tile = getTile(0, 0);
	return _tiles[monster._x][monster._y] != TDUNGEON_DOOR ||
		(tile != TDUNGEON_DOOR && tile != TDUNGEON_SECRET_DOOR);
}

void TownsDungeon::moveMonster(TownsMonster &monster) {
	const int deltaX = _x - monster._x;
	const int deltaY = _y - monster._y;
	if (ABS(deltaX) + ABS(deltaY) < kMonsterSight &&
			!stepMonster(monster, getSign(deltaX), 0))
		stepMonster(monster, 0, getSign(deltaY));
}

void TownsDungeon::killMonster(TownsMonster &monster) {
	_monsters.remove_at(&monster - &_monsters[0]);
	addMonster();
}

bool TownsDungeon::releaseMonster() {
	const byte tile = getTile(1, 0);
	int x, y;
	if ((tile != TDUNGEON_FLOOR && tile != TDUNGEON_LADDER_DOWN && tile != TDUNGEON_LADDER_UP) ||
			!getPosition(1, 0, x, y) || findMonster(x, y))
		return false;

	addMonsterAt(x, y);
	return true;
}

void TownsDungeon::removeItem() {
	_items[_x][_y] = TITEM_NONE;
	// Not for an item that a ladder was put over, or the ladder would be lost
	if (_tiles[_x][_y] == TDUNGEON_CONTAINER)
		_tiles[_x][_y] = TDUNGEON_FLOOR;
}

bool TownsDungeon::findSecretDoor() {
	int x, y;
	if (!getPosition(1, 0, x, y) || _tiles[x][y] != TDUNGEON_SECRET_DOOR ||
			_tiles[_x][_y] == TDUNGEON_DOOR)
		return false;

	_tiles[x][y] = TDUNGEON_DOOR;
	return true;
}

bool TownsDungeon::createLadder(TownsDungeonTile ladder) {
	if ((ladder == TDUNGEON_LADDER_DOWN && _level == kLevels) ||
			_tiles[_x][_y] == TDUNGEON_FORCE_FIELD || (_x % 2 == 0 && _y % 2 == 0))
		return false;

	_tiles[_x][_y] = ladder;
	return true;
}

bool TownsDungeon::teleport() {
	for (int tries = 0; tries < kMaxTeleportTries; ++tries) {
		const int x = getRandomNumber(1, LAST - 1);
		const int y = getRandomNumber(1, LAST - 1);
		const byte tile = _tiles[x][y];
		if ((x == _x && y == _y) || tile == TDUNGEON_WALL || tile == TDUNGEON_SECRET_DOOR ||
				tile == TDUNGEON_FORCE_FIELD || findMonster(x, y))
			continue;

		_x = x;
		_y = y;
		return true;
	}
	return false;
}

bool TownsDungeon::createField() {
	int x, y;
	if (!getPosition(1, 0, x, y) || _tiles[x][y] != TDUNGEON_FLOOR ||
			_items[x][y] != TITEM_NONE || findMonster(x, y))
		return false;

	_tiles[x][y] = TDUNGEON_FORCE_FIELD;
	return true;
}

bool TownsDungeon::destroyField() {
	int x, y;
	if (!getPosition(1, 0, x, y) || _tiles[x][y] != TDUNGEON_FORCE_FIELD)
		return false;

	_tiles[x][y] = TDUNGEON_FLOOR;
	return true;
}

void TownsDungeon::createLevel() {
	_randomState = _seed + _level * 17;
	memset(_tiles, TDUNGEON_FLOOR, sizeof(_tiles));
	memset(_items, TITEM_NONE, sizeof(_items));

	for (int i = 0; i <= LAST; ++i) {
		_tiles[0][i] = TDUNGEON_WALL;
		_tiles[LAST][i] = TDUNGEON_WALL;
		_tiles[i][0] = TDUNGEON_WALL;
		_tiles[i][LAST] = TDUNGEON_WALL;
	}

	// Long corridors from north to south, with random openings between them
	for (int x = 2; x < LAST; x += 2) {
		bool closed = true;
		for (int y = 1; y < LAST; ++y) {
			_tiles[x][y] = y % 2 ? getRandomNumber(TDUNGEON_FLOOR, TDUNGEON_SECRET_DOOR) :
				(int)TDUNGEON_WALL;
			closed = closed && _tiles[x][y] == TDUNGEON_WALL;
		}
		if (closed)
			_tiles[x][LAST - 1] = TDUNGEON_SECRET_DOOR;
	}

	const bool isOdd = _level % 2 != 0;
	for (int i = 0; i <= _level * 2; ++i) {
		if (getRandomNumber(1, 255) > 160) {
			const int place = getRandomNumber(1, ARRAYSIZE(FIELD_COLUMNS)) - 1;
			if (isOdd)
				_tiles[FIELD_COLUMNS[place]][FIELD_ROWS[place]] = TDUNGEON_FORCE_FIELD;
			else
				_tiles[FIELD_ROWS[place]][FIELD_COLUMNS[place]] = TDUNGEON_FORCE_FIELD;
		}
	}

	// The chests and coffins are different each time
	_randomState = g_system->getMillis();
	for (int i = 0; i <= _level; ++i) {
		const int item = getRandomNumber(1, 100) % 2 ? TITEM_COFFIN : TITEM_CHEST;
		const int x = getRandomNumber(10, 99) / 10;
		const int y = getRandomNumber(10, 99) / 10;
		const byte tile = _tiles[x][y];
		if (tile != TDUNGEON_WALL && tile != TDUNGEON_SECRET_DOOR &&
				tile != TDUNGEON_FORCE_FIELD) {
			_tiles[x][y] = TDUNGEON_CONTAINER;
			_items[x][y] = item;
		}
	}

	// Each ladder leads to the one at the same place on the next level
	_tiles[1][2] = TDUNGEON_FLOOR;
	_tiles[7][3] = isOdd ? TDUNGEON_LADDER_UP : TDUNGEON_LADDER_DOWN;
	_tiles[3][7] = isOdd ? TDUNGEON_LADDER_DOWN : TDUNGEON_LADDER_UP;
	if (_level == 1)
		_tiles[1][1] = TDUNGEON_LADDER_UP;
	if (_level == 1 || _level == kLevels)
		_tiles[7][3] = TDUNGEON_FLOOR;

	_monsters.clear();
	for (int i = 0; i < kMonstersPerLevel; ++i)
		addMonster();
}

void TownsDungeon::addMonster() {
	int x = 0;
	int y = 0;
	bool isFree = false;
	for (int tries = 0; tries < 500 && !isFree; ++tries) {
		x = getRandomNumber(0, 242) % 9 + 1;
		y = getRandomNumber(0, 242) % 9 + 1;
		isFree = (_tiles[x][y] == TDUNGEON_FLOOR || _tiles[x][y] == TDUNGEON_DOOR) &&
			!findMonster(x, y);
	}
	if (isFree && (x != _x || y != _y))
		addMonsterAt(x, y);
}

void TownsDungeon::addMonsterAt(int x, int y) {
	bool used[kMonsterSlots] = {};
	for (const TownsMonster &monster : _monsters)
		used[monster._type % kMonsterSlots] = true;

	// All of the types can be in use after opening some coffins
	int slot = 0;
	int tries = 0;
	do {
		slot = getRandomNumber(0, kMonsterSlots - 1);
	} while (used[slot] && ++tries < kMaxTypeTries);

	TownsMonster monster;
	monster._type = (_level - 1) / 2 * kMonsterSlots + slot;
	monster._x = x;
	monster._y = y;
	monster._hits = getRandomNumber(1, _level * _level + 1) + 10 + monster._type;
	_monsters.push_back(monster);
}

const TownsMonster *TownsDungeon::findMonster(int x, int y) const {
	for (const TownsMonster &monster : _monsters) {
		if (monster._x == x && monster._y == y)
			return &monster;
	}
	return nullptr;
}

bool TownsDungeon::stepMonster(TownsMonster &monster, int deltaX, int deltaY) {
	const int x = monster._x + deltaX;
	const int y = monster._y + deltaY;
	const byte tile = _tiles[x][y];

	// As in the original, monsters don't enter the player's row or column
	if ((tile != TDUNGEON_FLOOR && tile != TDUNGEON_DOOR) || x == _x || y == _y ||
			findMonster(x, y))
		return false;

	monster._x = x;
	monster._y = y;
	return true;
}

bool TownsDungeon::getPosition(int ahead, int right, int &x, int &y) const {
	switch (_direction) {
	case TDIR_NORTH:
		x = _x + right;
		y = _y - ahead;
		break;
	case TDIR_EAST:
		x = _x + ahead;
		y = _y + right;
		break;
	case TDIR_SOUTH:
		x = _x - right;
		y = _y + ahead;
		break;
	default:
		x = _x - ahead;
		y = _y - right;
		break;
	}
	return x >= 0 && x < kSize && y >= 0 && y < kSize;
}

int TownsDungeon::getRandomNumber(int min, int max) {
	_randomState = _randomState * 0x41c64e6d + 0x3039;
	return (_randomState >> 16 & 0x7fff) % (max - min + 1) + min;
}

} // namespace Data
} // namespace Ultima1
} // namespace Ultima
