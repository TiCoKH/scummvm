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

#include "ultima/ultima2/data/towns_dungeon.h"

#include "common/algorithm.h"
#include "common/util.h"
#include "ultima/ultima2/ultima2.h"

namespace Ultima {
namespace Ultima2 {
namespace Data {

using namespace Shared;

static const int START_POS = 5;
static const int MAX_MONSTERS = 5;
static const int FEW_MONSTERS = 3;
static const int FIRST_FULL_LEVEL = 10;
static const int LAST_MONSTER = TOWNS_DUNGEON_MONSTERS - 1;

// In the order of TownsDirection
static const int STEPS[][2] = { { 0, -1 }, { 1, 0 }, { 0, 1 }, { -1, 0 } };

static bool isLadder(int tile) {
	return tile == TDUNGEON_LADDER_BOTH || tile == TDUNGEON_LADDER_DOWN ||
		tile == TDUNGEON_LADDER_UP;
}

void TownsDungeon::enter(const TownsPlace &place, const byte *map) {
	const int TURNED_LEVEL = 15;

	_place = &place;
	_map.resize(kMapBytes);
	Common::copy(map, map + kMapBytes, _map.begin());
	if (place._world == TWORLD_PLUTO && place._kind == TMAP_DUNGEON) {
		// The last two levels of the file have their ladders the wrong way round
		for (int i = (TURNED_LEVEL - 1) * kSize * kSize; i < kMapBytes; ++i) {
			if (_map[i] == TDUNGEON_LADDER_UP)
				_map[i] = TDUNGEON_LADDER_DOWN;
			else if (_map[i] == TDUNGEON_LADDER_DOWN)
				_map[i] = TDUNGEON_LADDER_UP;
		}
	}

	_level = 1;
	_x = _y = START_POS;
	_direction = TDIR_SOUTH;
	loadLevel();
}

void TownsDungeon::changeLevel(int level) {
	assert(level >= 1 && level <= kLevels);
	byte *tiles = &_map[(_level - 1) * kSize * kSize];
	for (int i = 0; i < kSize * kSize; ++i)
		tiles[i] = _squares[i % kSize][i / kSize]._tile;

	_level = level;
	loadLevel();
}

void TownsDungeon::teleport() {
	const int LAST_POS = 10;
	const int MAX_TRIES = 10000;

	// Without saving the level, so that opened chests come back
	loadLevel();
	for (int i = 0; i < MAX_TRIES; ++i) {
		const int x = g_engine->getRandomNumber(LAST_POS);
		const int y = g_engine->getRandomNumber(LAST_POS);
		const int content = getContent(square(x, y));
		if (content == TDUNGEON_FLOOR || isLadder(content)) {
			_x = x;
			_y = y;
			// The original puts monster 0 here instead of none. This ranger
			// attacks as soon as the player leaves the square.
			square(x, y)._monster = 0;
			break;
		}
	}
}

void TownsDungeon::turn(int quarters) {
	_direction = (TownsDirection)((_direction + quarters) % ARRAYSIZE(STEPS));
}

void TownsDungeon::stepForward(int squares) {
	_x = wrap(_x + STEPS[_direction][0] * squares);
	_y = wrap(_y + STEPS[_direction][1] * squares);
}

TownsDungeonSquare &TownsDungeon::square(int x, int y) {
	return _squares[wrap(x)][wrap(y)];
}

TownsDungeonSquare &TownsDungeon::squareAhead(int distance) {
	return square(_x + STEPS[_direction][0] * distance,
		_y + STEPS[_direction][1] * distance);
}

byte TownsDungeon::getTile(int ahead, int right) const {
	const int *forward = STEPS[_direction];
	const int *side = STEPS[(_direction + 1) % ARRAYSIZE(STEPS)];
	return _squares[wrap(_x + forward[0] * ahead + side[0] * right)]
		[wrap(_y + forward[1] * ahead + side[1] * right)]._tile;
}

int TownsDungeon::getContent(const TownsDungeonSquare &square) {
	if (square._tile == TDUNGEON_CHEST || square._monster == TDMONSTER_NONE)
		return square._tile;
	return square._monster;
}

int TownsDungeon::findTarget(int range) const {
	for (int distance = 1; distance <= range; ++distance) {
		const TownsDungeonSquare *target = getSquareInside(distance);
		if (!target || target->_tile == TDUNGEON_WALL ||
				target->_tile == TDUNGEON_SECRET_DOOR)
			return 0;
		if (target->_monster != TDMONSTER_NONE)
			return distance;
		// A door can be hit into, but not through
		if (target->_tile == TDUNGEON_DOOR)
			return 0;
	}
	return 0;
}

int TownsDungeon::findVisibleMonster() const {
	if (getTile(0, 0) == TDUNGEON_SECRET_DOOR)
		return 0;

	for (int distance = 1; distance <= kSight; ++distance) {
		const TownsDungeonSquare *target = getSquareInside(distance);
		if (!target || target->_tile == TDUNGEON_WALL ||
				target->_tile == TDUNGEON_SECRET_DOOR || target->_tile == TDUNGEON_DOOR)
			return 0;
		if (target->_monster != TDMONSTER_NONE)
			return distance;
	}
	return 0;
}

bool TownsDungeon::moveMonster(int x, int y, int deltaX, int deltaY) {
	TownsDungeonSquare &from = square(x, y);
	TownsDungeonSquare &to = square(x + deltaX, y + deltaY);
	if (to._monster != TDMONSTER_NONE || isLadder(to._tile) ||
			(to._tile != TDUNGEON_FLOOR && to._tile != TDUNGEON_CHEST))
		return false;

	// As in the original, its hits stay behind. After a step it mostly has
	// none, so that the first blow kills it.
	to._monster = from._monster;
	to._hasMoved = true;
	from._monster = TDMONSTER_NONE;
	return true;
}

void TownsDungeon::killMonster(TownsDungeonSquare &square) {
	square._monster = TDMONSTER_NONE;
	square._hits = 0;
	--_monsterCount;
	spawnMonster();
}

const TownsDungeonSquare *TownsDungeon::getSquareInside(int ahead) const {
	const int x = _x + STEPS[_direction][0] * ahead;
	const int y = _y + STEPS[_direction][1] * ahead;
	return x == wrap(x) && y == wrap(y) ? &_squares[x][y] : nullptr;
}

void TownsDungeon::loadLevel() {
	const byte *tiles = &_map[(_level - 1) * kSize * kSize];
	for (int i = 0; i < kSize * kSize; ++i) {
		TownsDungeonSquare &square = _squares[i % kSize][i / kSize];
		square = TownsDungeonSquare();
		square._tile = tiles[i];
	}

	_monsterCount = 0;
	const int count = _level < FIRST_FULL_LEVEL ? FEW_MONSTERS : MAX_MONSTERS;
	for (int i = 0; i < count; ++i)
		spawnMonster();
}

void TownsDungeon::spawnMonster() {
	const int MAX_TRIES = 500;
	const int LAST_POS = 9;
	if (_monsterCount >= MAX_MONSTERS)
		return;

	// It counts even if there is no place for it
	++_monsterCount;
	for (int i = 0; i < MAX_TRIES; ++i) {
		const int x = g_engine->getRandomNumber(LAST_POS - 1) + 1;
		const int y = g_engine->getRandomNumber(LAST_POS - 1) + 1;
		TownsDungeonSquare &target = square(x, y);
		if (target._monster != TDMONSTER_NONE || isLadder(target._tile) ||
				(target._tile != TDUNGEON_FLOOR && target._tile != TDUNGEON_DOOR))
			continue;

		if (x != _x || y != _y) {
			target._monster = MIN(g_engine->getRandomNumber(9) + _level, LAST_MONSTER);
			target._hits = target._monster * 4 + g_engine->getRandomNumber(_level) + 11;
		}
		break;
	}
}

} // namespace Data
} // namespace Ultima2
} // namespace Ultima
