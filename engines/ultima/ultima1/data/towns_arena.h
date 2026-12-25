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

#ifndef ULTIMA_ULTIMA1_DATA_TOWNS_ARENA_H
#define ULTIMA_ULTIMA1_DATA_TOWNS_ARENA_H

#include "common/rect.h"

namespace Ultima {
namespace Ultima1 {
namespace Data {

/** Contents of a square */
enum TownsArenaTile {
	TARENA_FLOOR = 0x00,
	TARENA_ROCK = 0x0e,
	TARENA_GEM = 0xa0,
	TARENA_FLAME = 0xa2,
	TARENA_TIME_MACHINE = 0xab
};

enum TownsArenaStep {
	TSTEP_OK,
	TSTEP_BLOCKED,
	TSTEP_BURNED
};

enum TownsMondainMood {
	TMONDAIN_FIGHTING,
	TMONDAIN_FLEEING,	// As a bat
	TMONDAIN_DEAD		// But he recovers as long as he has the gem
};

/** What Mondain does in his turn, apart from moving */
enum TownsMondainAction {
	TACTION_NONE,
	TACTION_CHANT,
	TACTION_ATTACK,
	TACTION_CAST
};

/**
 * Place of the final battle in the FM Towns version
 */
class TownsArena {
public:
	static const int kWidth = 19;
	static const int kHeight = 9;
	static const int kGemX = 14;
	static const int kGemY = 4;

	/** Put everything in its place for a new battle */
	void enter();

	/** Outside of the arena there are only rocks */
	byte getTile(int x, int y) const;
	const Common::Point &player() const { return _player; }
	const Common::Point &mondain() const { return _mondain; }
	TownsMondainMood mood() const { return _mood; }
	/** Image of the animation, for each of them */
	int mondainFrame() const { return _mondainFrame; }
	int gemFrame() const { return _gemFrame; }
	int flameFrame() const { return _flameFrame; }
	const Common::Point &flame() const { return _flame; }

	TownsArenaStep movePlayer(int deltaX, int deltaY);
	/** Move the player to a random place */
	void blink();

	bool hasGem() const;
	bool isNextToGem() const;
	void destroyGem();

	/** Returns true if Mondain is in this direction, even behind rocks */
	bool isInLine(int deltaX, int deltaY, int range) const;
	/** Returns true if Mondain is close enough for magic */
	bool isMondainNear() const;
	/** Mondain does nothing until he notices the player */
	void wakeMondain() { _isAwake = true; }
	void hurtMondain(int damage) { _mondainHits -= damage; }
	void strengthenMondain();

	/** Returns false if there is no room */
	bool placeRock(int deltaX, int deltaY);
	/** Returns false if there is no rock */
	bool removeRock(int deltaX, int deltaY);

	void animate();
	/** Sometimes Mondain makes a flame for the player to step in */
	void spawnFlame();
	/** Returns true if Mondain has just died */
	bool updateMood();
	TownsMondainAction takeTurn();

private:
	byte _tiles[kWidth][kHeight] = {};
	Common::Point _player;
	Common::Point _mondain;
	int _mondainHits = 0;
	TownsMondainMood _mood = TMONDAIN_FIGHTING;
	bool _isAwake = false;
	int _mondainFrame = 0;
	int _gemFrame = 0;
	int _gemStep = 0;		// 0 until the player gets close to it
	Common::Point _flame;
	int _flameFrame = -1;	// Negative if there is none

	static bool isInside(int x, int y);
	/** Returns true if there is nothing but floor, though Mondain may be there */
	bool isFree(int x, int y) const;
	int distance() const;
	bool moveMondain(int deltaX, int deltaY);
};

} // namespace Data
} // namespace Ultima1
} // namespace Ultima

#endif
