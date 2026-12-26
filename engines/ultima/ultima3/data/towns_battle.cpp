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

#include "ultima/ultima3/data/towns_battle.h"

#include "common/file.h"
#include "common/textconsole.h"
#include "common/util.h"
#include "ultima/ultima3/data/towns_world.h"
#include "ultima/ultima3/ultima3.h"

namespace Ultima {
namespace Ultima3 {
namespace Data {

static const char *const ARENAS_FILE = "CNFLCT.MP3";
static const int ARENAS_PER_ROW = 5;
static const int LONE_MONSTER_PLACE = 4;

bool TownsBattle::load() {
	Common::Array<byte> tiles(TOWNS_MAP_SIZE * TOWNS_MAP_SIZE);
	Common::File f;
	if (!f.open(ARENAS_FILE) || f.read(&tiles[0], tiles.size()) != tiles.size()) {
		warning("TownsBattle: Could not read %s", ARENAS_FILE);
		return false;
	}

	_arenas = tiles;
	return true;
}

void TownsBattle::start(int type, TownsArena arena, bool isFull, const TownsParty &party) {
	const TownsPosition *places = TownsCombat::getPartyPlaces(arena);
	_type = type;
	_arena = arena;
	_canDispel = true;

	for (TownsFighter &fighter : _fighters)
		fighter = TownsFighter();
	for (int i = 0; i < TOWNS_PARTY_SIZE; ++i) {
		if (party.member(i).isAlive()) {
			_fighters[i]._x = places[i]._x;
			_fighters[i]._y = places[i]._y;
			_fighters[i]._sprite = party.member(i).getSprite();
		}
	}

	places = TownsCombat::getMonsterPlaces(arena);
	if (TownsCombat::isAlone(type)) {
		placeMonster(TOWNS_PARTY_SIZE, places[LONE_MONSTER_PLACE]);
		return;
	}

	for (int i = 0; i < TOWNS_COMBAT_MONSTERS; ++i) {
		TownsFighter &monster = _fighters[TOWNS_PARTY_SIZE + i];
		monster._isSecondPicture = g_engine->getRandomNumber(10) < 5;
		if (isFull || g_engine->getRandomNumber(10) < 5)
			placeMonster(TOWNS_PARTY_SIZE + i, places[i]);
	}
	if (!hasMonsters())
		placeMonster(TOWNS_PARTY_SIZE, places[0]);
}

byte TownsBattle::getTile(int x, int y) const {
	const int column = _arena % ARENAS_PER_ROW * TOWNS_ARENA_SIZE + x;
	const int row = _arena / ARENAS_PER_ROW * TOWNS_ARENA_SIZE + y;
	const byte tile = _arenas[row * TOWNS_MAP_SIZE + column];
	return tile == TTILE_CASTLE ? (byte)TTILE_GRASS : tile;
}

bool TownsBattle::isInside(int x, int y) {
	return x >= 0 && x < TOWNS_ARENA_SIZE && y >= 0 && y < TOWNS_ARENA_SIZE;
}

bool TownsBattle::hasMembers() const {
	for (int i = 0; i < TOWNS_PARTY_SIZE; ++i) {
		if (_fighters[i].isThere())
			return true;
	}
	return false;
}

bool TownsBattle::hasMonsters() const {
	for (int i = TOWNS_PARTY_SIZE; i < kFighters; ++i) {
		if (_fighters[i].isThere())
			return true;
	}
	return false;
}

int TownsBattle::findMember(int x, int y) const {
	for (int i = 0; i < TOWNS_PARTY_SIZE; ++i) {
		if (_fighters[i].isAt(x, y))
			return i;
	}
	return kNobody;
}

int TownsBattle::findMonster(int x, int y) const {
	for (int i = TOWNS_PARTY_SIZE; i < kFighters; ++i) {
		if (_fighters[i].isAt(x, y))
			return i;
	}
	return kNobody;
}

void TownsBattle::remove(int index) {
	_fighters[index] = TownsFighter();
}

void TownsBattle::animate() {
	for (TownsFighter &fighter : _fighters) {
		if (g_engine->getRandomNumber(6) == 0)
			fighter._isSecondPicture = !fighter._isSecondPicture;
	}
}

TownsFighterMove TownsBattle::moveMember(int index, int deltaX, int deltaY) {
	TownsFighter &fighter = _fighters[index];
	const int x = fighter._x + deltaX;
	const int y = fighter._y + deltaY;

	if (y >= TOWNS_ARENA_SIZE) {
		remove(index);
		return TFIGHTER_ESCAPED;
	}
	if (!isInside(x, y) || findMember(x, y) != kNobody)
		return TFIGHTER_NO_WAY;

	switch (getTile(x, y)) {
	case TTILE_GRASS:
	case TTILE_BUSH:
	case TTILE_FOREST:
	case TTILE_TILE:
	case TTILE_LAVA:
		break;
	default:
		return TFIGHTER_NO_WAY;
	}
	if (findMonster(x, y) != kNobody)
		return TFIGHTER_BLOCKED;

	fighter._x = x;
	fighter._y = y;
	return TFIGHTER_MOVED;
}

bool TownsBattle::isHit(const TownsCharacter &c) {
	return g_engine->getRandomNumber(10) >= 5 ||
		c._dexterity >= (int)g_engine->getRandomNumber(99);
}

int TownsBattle::getDamage(const TownsCharacter &c, int weapon) {
	const int strength = c._strength + 1;
	return weapon * 6 + strength / 2 + g_engine->getRandomNumber(strength) + 4;
}

bool TownsBattle::damageMonster(int index, int amount) {
	TownsFighter &monster = _fighters[index];
	monster._hits = amount < 0 ? 0 : monster._hits - amount;
	if (monster._hits > 0)
		return false;

	remove(index);
	return true;
}

void TownsBattle::weakenMonsters() {
	for (int i = TOWNS_PARTY_SIZE; i < kFighters; ++i) {
		if (_fighters[i].isThere())
			_fighters[i]._hits = kWeakHits;
	}
}

int TownsBattle::getExperience(int count) const {
	const int experience = getInfo()._experience;
	return count * (experience + g_engine->getRandomNumber(experience) / 3);
}

TownsMonsterTurn TownsBattle::moveMonster(int index, const TownsParty &party, int &target,
		int &deltaX, int &deltaY) {
	TownsFighter &monster = _fighters[index];
	target = findNearestMember(monster._x, monster._y);
	if (target == kNobody)
		return TTURN_NOTHING;

	const TownsFighter &member = _fighters[target];
	deltaX = (member._x > monster._x) - (member._x < monster._x);
	deltaY = (member._y > monster._y) - (member._y < monster._y);

	int x = monster._x + deltaX;
	int y = monster._y + deltaY;
	if (findMonster(x, y) != kNobody)
		return TTURN_NOTHING;
	if (member.isAt(x, y))
		return TTURN_ATTACK;

	if (_type == TMONSTER_DRAGON && g_engine->getRandomNumber(10) < 5) {
		// Does nothing if nobody is in line. It can't shoot from the border.
		x = monster._x;
		y = monster._y;
		while (x > 0 && x < TOWNS_ARENA_SIZE - 1 && y > 0 && y < TOWNS_ARENA_SIZE - 1) {
			x += deltaX;
			y += deltaY;
			target = findMember(x, y);
			if (target != kNobody)
				return TTURN_SHOOT;
		}
		return TTURN_NOTHING;
	}

	if (_type != TMONSTER_BRITISH && g_engine->getRandomNumber(10) > 7) {
		const int other = g_engine->getRandomNumber(TOWNS_PARTY_SIZE - 1);
		if (party.member(other)._status == TSTATUS_GOOD && _fighters[other].isThere()) {
			target = other;
			return TTURN_ATTACK_FROM_AFAR;
		}
	}

	if (!canMonsterEnter(x, y)) {
		if (canMonsterEnter(x, monster._y))
			y = monster._y;
		else if (canMonsterEnter(monster._x, y))
			x = monster._x;
		else
			return TTURN_NOTHING;
	}
	monster._x = x;
	monster._y = y;
	return TTURN_NOTHING;
}

int TownsBattle::getMonsterDamage(const TownsCharacter &c) const {
	int damage = g_engine->getRandomNumber(c._maxHits / 100 + getMonsterHits() + 1);
	damage = g_engine->getRandomNumber(damage + 1) + 1;

	const int limit = MAX(c._maxHits / 3, 1);
	if (damage > limit && g_engine->getRandomNumber(9) != 0)
		damage = damage % limit + 1;
	return damage;
}

const TownsMonsterInfo &TownsBattle::getInfo() const {
	const TownsMonsterInfo *info = TownsMonsters::getInfo(
		_type == TMONSTER_PIRATE ? (int)TMONSTER_THIEF : _type);
	assert(info);
	return *info;
}

int TownsBattle::getMonsterHits() const {
	return (getInfo()._hits + g_engine->getRandomNumber(15)) / 3;
}

void TownsBattle::placeMonster(int index, const TownsPosition &pos) {
	const TownsMonsterInfo &info = getInfo();
	TownsFighter &monster = _fighters[index];
	int variant = 0;

	monster._x = pos._x;
	monster._y = pos._y;
	monster._hits = getMonsterHits();
	if (g_engine->getRandomNumber(3) == 0)
		variant = g_engine->getRandomNumber(2) == 0 ? 2 : 1;
	monster._sprite = info._tile + (variant < info._variants ? variant * 2 : 0);
}

int TownsBattle::findNearestMember(int x, int y) const {
	int nearest = kNobody;
	int nearestX = TOWNS_ARENA_SIZE;
	int nearestY = TOWNS_ARENA_SIZE;

	// The row only counts for those in the same distance
	for (int i = 0; i < TOWNS_PARTY_SIZE; ++i) {
		const int distanceX = ABS(_fighters[i]._x - x);
		const int distanceY = ABS(_fighters[i]._y - y);
		if (_fighters[i].isThere() && (distanceX < nearestX ||
				(distanceX == nearestX && distanceY < nearestY))) {
			nearest = i;
			nearestX = distanceX;
			nearestY = distanceY;
		}
	}
	return nearest;
}

bool TownsBattle::canMonsterEnter(int x, int y) const {
	const byte tile = getTile(x, y);
	bool isOpen;
	if (_type == TMONSTER_SERPENT || _type == TMONSTER_MON_WAR)
		isOpen = tile == TTILE_WATER || tile == TTILE_SEA ||
			(tile >= TTILE_FIRST_SHORE && tile <= TTILE_LAST_SHORE);
	else
		isOpen = (tile >= TTILE_GRASS && tile <= TTILE_TILE) || tile == TTILE_LAVA;

	return isOpen && findMonster(x, y) == kNobody && findMember(x, y) == kNobody;
}

} // namespace Data
} // namespace Ultima3
} // namespace Ultima
