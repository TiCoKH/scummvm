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

	enum {
		kGuardSquare = 600   ///< aux 2 of a special: the adventurers of aux 1 wait here
	};

	/** Global 351: the squares where adventurers lie in wait */
	struct Patrols {
		bool armed[MazeLevel::kSize][MazeLevel::kSize];

		Patrols() { clear(); }
		void clear();
	};

	/**
	 * UTILITIE 4: as a level loads, sixteen patrols, each around a fight
	 * square picked at random, and traps around every encounter and guard
	 * square, up to three squares out through open sides
	 */
	static void layOutPatrols(Patrols &patrols, const MazeLevel &level, Dice &dice);

	/**
	 * RUNNER 53: the patrol a square is in leaves, as far as four squares
	 * from it. Encounter and guard squares end it.
	 * @param fromTrap  The square is the encounter or guard square whose
	 *                  fight begins: it is no end (RUNNER 70, 72)
	 */
	static void clearPatrol(Patrols &patrols, const MazeLevel &level, int x, int y,
		bool fromTrap = false);

	/**
	 * RUNNER 60: whether adventurers come after a command, now and then,
	 * in a patrol, or stepping onto a fight square
	 */
	static bool encounterChance(const Patrols &patrols, const MazeLevel &level,
		const MazeState &werdna, bool stepped, Dice &dice);

	/**
	 * Globals 2071 and 2174: what became of the adventurers met since
	 * Werdna came to the level, by character record
	 */
	class Fates {
	public:
		enum {
			kRecordCount = 512
		};

		Fates() { reset(0); }

		/** UTILITIE 8: all alive; Werdna's own record dead on levels 1 and from 12 */
		void reset(int level);

		bool isSlain(int record) const { return status(record) >= kStatusDead; }
		int status(int record) const;

		/** CINIT 27: the status after a fight; nothing kept when forget is set */
		void record(int record, int status, bool forget);
		void revive(int record);

	private:
		int8 _status[kRecordCount];
	};

	/** Global 31: the kind of party met */
	enum PartyKind {
		kPartyRandomFew = 0,    ///< drawn from the level's first table: one adventurer
		kPartyRandomMany = 1,   ///< from the second: three or four
		kPartyFixed = 2,        ///< a party from its first character on
		kPartyForgotten = 3     ///< the same, and what became of them is not kept
	};

	/** Who is met: the first character, -1 for nobody, and the PartyKind */
	struct Encounter {
		int first = -1;
		int kind = kPartyRandomFew;
	};

	/**
	 * RUNNER 58 and 59: the table of the level, from the kind of party
	 * down, gives a character not slain on this visit, in four tries at
	 * most. When none of them does, the patrol leaves.
	 * @param stepped   Werdna came from (fromX, fromY)
	 * @param noPatrols Global 2036[16]
	 */
	static Encounter meetAdventurers(Patrols &patrols, const MazeLevel &level,
		const MazeState &werdna, bool stepped, int fromX, int fromY,
		const Fates &fates, bool noPatrols, Dice &dice);

	/** RUNNER 59, CINIT 39: a character drawn from a table of the level */
	static int pickAdventurer(const MazeLevel &level, int table, Dice &dice);
};

} // End of namespace Wizardry

#endif
