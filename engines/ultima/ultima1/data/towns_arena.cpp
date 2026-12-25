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

#include "ultima/ultima1/data/towns_arena.h"

#include "common/util.h"
#include "ultima/ultima1/ultima1.h"

namespace Ultima {
namespace Ultima1 {
namespace Data {

static const int GEM_FRAMES = 5;
static const int FLAME_FRAMES = 6;
static const int MAGIC_RANGE = 7;

// # is a rock, G the gem and T the time machine
static const char *const ARENA[TownsArena::kHeight] = {
	"                   ",
	"           ### ### ",
	"     ##### #     # ",
	"           #     # ",
	"  T           G    ",
	"           #     # ",
	"     ##### #     # ",
	"           ### ### ",
	"                   "
};

static int getRandomNumber(int min, int max) {
	return g_engine->getRandomNumber(min, max);
}

static int sign(int value) {
	return (value > 0) - (value < 0);
}

static int randomSign() {
	return sign(getRandomNumber(1, 255) - 128);
}

void TownsArena::enter() {
	const int HITS = 1000;

	for (int y = 0; y < kHeight; ++y) {
		for (int x = 0; x < kWidth; ++x) {
			switch (ARENA[y][x]) {
			case '#':
				_tiles[x][y] = TARENA_ROCK;
				break;
			case 'G':
				_tiles[x][y] = TARENA_GEM;
				break;
			case 'T':
				_tiles[x][y] = TARENA_TIME_MACHINE;
				break;
			default:
				_tiles[x][y] = TARENA_FLOOR;
				break;
			}
		}
	}

	_player = Common::Point(3, 4);
	_mondain = Common::Point(15, 4);
	_mondainHits = HITS;
	_mood = TMONDAIN_FIGHTING;
	_isAwake = false;
	_mondainFrame = 0;
	_gemFrame = 0;
	_gemStep = 0;
	_flameFrame = -1;
}

byte TownsArena::getTile(int x, int y) const {
	return isInside(x, y) ? _tiles[x][y] : (byte)TARENA_ROCK;
}

TownsArenaStep TownsArena::movePlayer(int deltaX, int deltaY) {
	const Common::Point target(_player.x + deltaX, _player.y + deltaY);
	const byte tile = getTile(target.x, target.y);
	TownsArenaStep result = TSTEP_BURNED;

	if (target != _mondain && tile == TARENA_FLOOR) {
		_player = target;
		result = TSTEP_OK;
	} else if (tile == TARENA_TIME_MACHINE) {
		result = TSTEP_BLOCKED;
	}

	if (_gemStep == 0 && isNextToGem()) {
		_gemStep = 1;
		_isAwake = true;
	}
	return result;
}

void TownsArena::blink() {
	Common::Point target;
	do {
		target.x = getRandomNumber(1, 255) % kWidth;
		target.y = getRandomNumber(1, 255) % kHeight;
	} while (!isFree(target.x, target.y) || target == _mondain);
	_player = target;
}

bool TownsArena::hasGem() const {
	return _tiles[kGemX][kGemY] == TARENA_GEM;
}

bool TownsArena::isNextToGem() const {
	return hasGem() && ABS(_player.x - kGemX) <= 1 && ABS(_player.y - kGemY) <= 1;
}

void TownsArena::destroyGem() {
	_tiles[kGemX][kGemY] = TARENA_FLOOR;
	_gemStep = 0;
	_isAwake = true;
}

bool TownsArena::isInLine(int deltaX, int deltaY, int range) const {
	for (int i = 1; i <= range; ++i) {
		const Common::Point target(_player.x + deltaX * i, _player.y + deltaY * i);
		if (target == _mondain)
			return true;
		// The original also stops at the squares on these two edges
		if (target.x <= 0 || target.y <= 0)
			return false;
	}
	return false;
}

bool TownsArena::isMondainNear() const {
	return distance() < MAGIC_RANGE;
}

void TownsArena::strengthenMondain() {
	const int ENOUGH_HITS = 15000;
	if (_mondainHits < ENOUGH_HITS)
		_mondainHits *= 2;
}

bool TownsArena::placeRock(int deltaX, int deltaY) {
	const int x = _player.x + deltaX;
	const int y = _player.y + deltaY;
	// As in the original, it fails in the same row or column as Mondain
	if (!isFree(x, y) || x == _mondain.x || y == _mondain.y)
		return false;

	_tiles[x][y] = TARENA_ROCK;
	return true;
}

bool TownsArena::removeRock(int deltaX, int deltaY) {
	const int x = _player.x + deltaX;
	const int y = _player.y + deltaY;
	if (!isInside(x, y) || _tiles[x][y] != TARENA_ROCK)
		return false;

	_tiles[x][y] = TARENA_FLOOR;
	return true;
}

void TownsArena::animate() {
	const int BAT_FRAMES = 8;

	if (_flameFrame >= 0 && ++_flameFrame == FLAME_FRAMES) {
		_flameFrame = -1;
		_tiles[_flame.x][_flame.y] = TARENA_FLOOR;
	}

	// Back and forth
	if (_gemStep != 0) {
		_gemFrame += _gemStep;
		if (_gemFrame == 0)
			_gemStep = 1;
		else if (_gemFrame == GEM_FRAMES - 1)
			_gemStep = -1;
	}

	if (_mood == TMONDAIN_FIGHTING)
		_mondainFrame = getRandomNumber(1, 200) < 100 ? 1 : 0;
	else if (_mood == TMONDAIN_FLEEING)
		_mondainFrame = getRandomNumber(0, BAT_FRAMES - 1);
}

void TownsArena::spawnFlame() {
	const int CHANCE = 36;	// Of 200
	const int MAX_TRIES = 100;

	if (!_isAwake || _flameFrame >= 0 || getRandomNumber(1, 200) >= CHANCE)
		return;

	for (int i = 0; i < MAX_TRIES; ++i) {
		const int x = (getRandomNumber(1, 255) + getRandomNumber(1, 255)) % kWidth;
		const int y = (getRandomNumber(1, 255) + getRandomNumber(1, 255)) % kHeight;
		if (!isFree(x, y))
			continue;

		// Never in the same row or column as one of them
		if (x != _mondain.x && x != _player.x && y != _mondain.y && y != _player.y) {
			_tiles[x][y] = TARENA_FLAME;
			_flame = Common::Point(x, y);
			_flameFrame = 0;
		}
		return;
	}
}

bool TownsArena::updateMood() {
	const int FEW_HITS = 500;
	const TownsMondainMood oldMood = _mood;

	if (_mondainHits > FEW_HITS)
		_mood = TMONDAIN_FIGHTING;
	else
		_mood = _mondainHits > 0 ? TMONDAIN_FLEEING : TMONDAIN_DEAD;
	if (_mood == oldMood)
		return false;

	_mondainFrame = 0;
	return _mood == TMONDAIN_DEAD;
}

TownsMondainAction TownsArena::takeTurn() {
	const int CHANT_CHANCE = 17;	// Of 200
	const int RECOVERED_HITS = 25;
	const int TRAPPED_HITS = 5;

	if (!_isAwake)
		return getRandomNumber(1, 200) < CHANT_CHANCE ? TACTION_CHANT : TACTION_NONE;
	if (_mood == TMONDAIN_DEAD) {
		_mondainHits += RECOVERED_HITS;
		return TACTION_NONE;
	}

	const bool isFleeing = _mood == TMONDAIN_FLEEING;
	if (!isFleeing) {
		if (distance() == 1)
			return TACTION_ATTACK;
		if (isMondainNear() && getRandomNumber(1, 255) < 128)
			return TACTION_CAST;
	}

	// He always moves away from the player
	int stepX = sign(_mondain.x - _player.x);
	int stepY = sign(_mondain.y - _player.y);
	if (isFleeing && stepX == 0)
		stepX = randomSign();
	if (isFleeing && stepY == 0)
		stepY = randomSign();

	const bool isVertical = getRandomNumber(1, 255) % 2 != 0;
	const bool hasMoved = isVertical ?
		moveMondain(0, stepY) || moveMondain(stepX, 0) :
		moveMondain(stepX, 0) || moveMondain(0, stepY);
	if (!hasMoved && isFleeing)
		_mondainHits += TRAPPED_HITS;
	return TACTION_NONE;
}

bool TownsArena::isInside(int x, int y) {
	return x >= 0 && x < kWidth && y >= 0 && y < kHeight;
}

bool TownsArena::isFree(int x, int y) const {
	return isInside(x, y) && _tiles[x][y] == TARENA_FLOOR &&
		Common::Point(x, y) != _player;
}

int TownsArena::distance() const {
	return ABS(_mondain.x - _player.x) + ABS(_mondain.y - _player.y);
}

bool TownsArena::moveMondain(int deltaX, int deltaY) {
	// Without a step this counts as moved, as in the original
	if (!isFree(_mondain.x + deltaX, _mondain.y + deltaY))
		return false;

	_mondain.x += deltaX;
	_mondain.y += deltaY;
	return true;
}

} // namespace Data
} // namespace Ultima1
} // namespace Ultima
