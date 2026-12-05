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

#ifndef WIZARDRY_GAME_WERDNA_H
#define WIZARDRY_GAME_WERDNA_H

#include "common/array.h"
#include "wizardry/game/character.h"
#include "wizardry/game/maze.h"
#include "wizardry/game/monsters.h"
#include "wizardry/game/party.h"
#include "wizardry/game/random.h"
#include "wizardry/resources/messages.h"

namespace Wizardry {

/**
 * Wizardry IV: a new game, as SHOPS 6 of the original sets it up, and the
 * pentagrams where Werdna summons his monsters (SPECIALS 27 and 28)
 */
class Werdna {
public:
	enum {
		kGroupCount = 3,
		kMonstersPerPage = 12   ///< lettered A to L
	};

	/** What the aux 2 of a pentagram's square says about the summoning */
	struct Pentagram {
		uint pages;    ///< of twelve monsters each, from monster 0
		bool empty;    ///< the monsters do not come
		bool strong;   ///< half as many again
	};

	/** Werdna as he wakes in his tomb, a mage of level 0 */
	static Character create();

	/** Where he wakes: level 11, square 10/9, facing west */
	static MazeState startPosition();

	static Pentagram pentagram(int kind, uint monsterCount);

	/**
	 * At a pentagram Werdna gets back the power of the level he is on:
	 * level 12 - maze level, his hit points and his mage spells
	 */
	static void restore(Character &werdna, int mazeLevel);

	/** The groups of the monsters chosen, in an order left to chance */
	static Common::Array<SummonedGroup> summon(const Common::Array<uint> &chosen,
		const Pentagram &pentagram, const MonsterList &monsters, const MessageFile &messages,
		Dice &dice);

	/** The ghost of Trebor, who hunts Werdna on every level */
	struct Ghost {
		int16 x = 0;           ///< global 2056
		int16 y = 0;           ///< global 2055
		int16 reach = 16;      ///< 2057: halves each time he comes closer
		uint16 message = 0;    ///< 2058: what he calls out
	};

	enum GhostMove {
		kGhostSilent,
		kGhostCalls,    ///< shows his message
		kGhostCatches   ///< on Werdna's square: Werdna dies
	};

	/** UTILITIE 2: somewhere around the level as it loads */
	static void placeGhost(Ghost &ghost, Dice &dice);

	/** RUNNER 51: one square nearer, along x or y */
	static GhostMove moveGhost(Ghost &ghost, const MazeState &werdna, Dice &dice);
};

} // End of namespace Wizardry

#endif
