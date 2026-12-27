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
#include "common/serializer.h"
#include "wizardry/game/character.h"
#include "wizardry/game/items.h"
#include "wizardry/game/maze.h"
#include "wizardry/game/monsters.h"
#include "wizardry/game/party.h"
#include "wizardry/game/werdna_save.h"
#include "wizardry/data/message_data.h"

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

	/**
	 * WIZARDRY 1: global 2063, set when the file LINES.24 is on the disk;
	 * some windows then sit a row higher
	 */
	static bool linesOf24();

	/**
	 * SPECIALS 27, kind 200-299 after its fight roll (from 275 less 75
	 * unless the fight comes)
	 */
	static Pentagram pentagram(int kind, uint monsterCount);

	/**
	 * At a pentagram Werdna gets back the power of the level he is on:
	 * level 12 - maze level, his hit points and his mage spells
	 */
	static void restore(Character &werdna, int mazeLevel);

	/** The groups of the monsters chosen, in an order left to chance */
	static Common::Array<SummonedGroup> summon(const Common::Array<uint> &chosen,
		const Pentagram &pentagram, const MonsterList &monsters, const MessageData &messages);

	/** The ghost of Trebor, who hunts Werdna on every level */
	struct Ghost {
		int16 x = 0;           ///< global 2056
		int16 y = 0;           ///< global 2055
		int16 reach = 16;      ///< 2057: halves each time he comes closer
		uint16 message = 0;    ///< 2058: what he calls out

		void synchronize(Common::Serializer &s);
	};

	enum GhostMove {
		kGhostSilent,
		kGhostCalls,    ///< shows his message
		kGhostCatches   ///< on Werdna's square: Werdna dies
	};

	/** UTILITIE 2: somewhere around the level as it loads */
	static void placeGhost(Ghost &ghost);

	/** RUNNER 51: one square nearer, along x or y */
	static GhostMove moveGhost(Ghost &ghost, const MazeState &werdna);

	enum {
		kGuardSquare = 600   ///< aux 2 of a special: the adventurers of aux 1 wait here
	};

	/** Global 351: the squares where adventurers lie in wait */
	struct Patrols {
		bool armed[MazeLevel::kSize][MazeLevel::kSize];

		Patrols() { clear(); }
		void clear();
		void synchronize(Common::Serializer &s);
	};

	/**
	 * UTILITIE 4: as a level loads, sixteen patrols, each around a fight
	 * square picked at random, and traps around every encounter and guard
	 * square, up to three squares out through open sides
	 */
	static void layOutPatrols(Patrols &patrols, const MazeLevel &level);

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
		const MazeState &werdna, bool stepped);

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

		/** Global 2171 */
		bool isSlain(int record) const;
		/** Global 2068: dead, ashes or lost, else OK */
		int status(int record) const;

		/**
		 * CINIT 37: the status a member of a fixed party comes with; the
		 * first keeps his whatever 2171 says
		 */
		int partyStatus(int record, bool first) const;

		/** CINIT 27: the status after a fight; nothing kept when forget is set */
		void record(int record, int status, bool forget);

		/** RUNNER 72: the guards' leader may be met again, his status kept */
		void revive(int record);

		void synchronize(Common::Serializer &s);

	private:
		int8 _status[kRecordCount];
		bool _slain[kRecordCount];
	};

	/**
	 * What the original forgets when a game is saved: the level as it is
	 * on this visit, and the changes on all levels. For ScummVM saves.
	 */
	struct Visit {
		bool known = false;   ///< false: the level is set up anew
		Ghost ghost;
		Patrols patrols;
		Fates fates;
		int16 fortuneX = 0, fortuneY = 0;
		bool spellsFizzle = false;
		Common::Array<MazeLevel> levels;

		/** False if the save does not hold @p levelCount levels */
		bool synchronize(Common::Serializer &s, uint levelCount);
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
		const Fates &fates, bool noPatrols);

	/** RUNNER 59, CINIT 39: a character drawn from a table of the level */
	static int pickAdventurer(const MazeLevel &level, int table);

	/**
	 * UTILITIE 10: what Werdna's items did is undone when he equips; the
	 * powers then work again only if invoked anew
	 */
	static void resetItemPowers(WerdnaSaveGame &game);

	/**
	 * UTILITIE 11: after equipping, Werdna is asked about each item with a
	 * power his class can use that is equipped, special (kind 5) or item 5
	 */
	static bool hasItemPower(const Character &c, uint slot, const ItemList &items);

	enum {
		kPowerNoText = -1,
		kPowerScrying = -2   ///< the orb's lines, as in Wizardry III
	};

	/**
	 * UTILITIE 12: an item already identified may fall apart instead;
	 * otherwise it is identified and its power works
	 * @returns the message to show, or kPowerNoText or kPowerScrying
	 */
	static int invokeItem(Party &party, uint member, uint slot, const ItemList &items,
		MazeState &state, WerdnaSaveGame &game);

	/**
	 * CAMP 71, after an item is dropped: the jeweled fruit with its pin
	 * pulled lies there, live (2036[6] = 5, its place in 2036[10-12])
	 */
	static void itemDropped(int id, const MazeState &state, WerdnaSaveGame &game);

	/** RUNNER 77: what the jeweled fruit did after a command */
	struct Grenade {
		int message = 0;            ///< the count, 384 down to 380, or 0
		bool wallBlown = false;     ///< the wall on level 2 is open now
		bool werdnaKilled = false;  ///< he stood where it lay
	};

	/**
	 * RUNNER 77: once dropped live, the fruit counts down a command at a
	 * time, wherever Werdna is, and goes off at the fifth
	 */
	static Grenade tickGrenade(const MazeState &state, WerdnaSaveGame &game);

	/** RUNNER 77 and 1: the wall between 15/15 and 15/16 of level 2 is gone */
	static void blowWall(MazeLevel &level);

	/**
	 * RUNNER 1: with the jail card used (2036[8] = 1), the next time the
	 * maze is entered the card is spent, and while walls close Werdna in
	 * on all four sides he moves a square in a random direction
	 */
	static void leaveJail(MazeState &state, const MazeLevel &level, WerdnaSaveGame &game);

	/**
	 * RUNNER 69: a pit or a damage square hurts Werdna alone, no saving
	 * roll: aux 0 + aux 2 times 1d aux 1, or with aux 1 below 0 aux 2 +
	 * a roll of aux 0. At 0 hit points he dies.
	 */
	static void squareDamage(Character &werdna, const MazeLevel &level, uint index);

	enum {
		kIndirectAux = -10000   ///< aux 2 below it points at the square's numbers
	};

	/**
	 * RUNNER 74: from message -aux 2 on, ten bytes each: x, y, aux 2,
	 * aux 1, aux 0; the first for the square gives its numbers
	 * @param aux  aux 0 to 2, replaced if a message is for the square
	 * @returns false if the messages end first ("IND ERR")
	 */
	static bool indirectAux(const MessageData &messages, int x, int y, int aux[3]);

	/** Global 2036[1]: the winged boots keep Werdna up, on levels 1 to 12 */
	static bool levitates(const MazeState &state, const WerdnaSaveGame &game);

	/**
	 * RUNNER 61: the level a fall from a pit ends on; levels 13 and 14
	 * count as 0 and -1, and below 14 is 1
	 */
	static int fallTarget(int level, int stories);

	/** RUNNER 61: 0 and -1 stand for levels 13 and 14, and 15 for 1 */
	static int runnerLevel(int level);

	/** RUNNER 73: the elevator button that goes to a level */
	static char elevatorButton(int level);

	enum MalorOutcome {
		kMalorLands,     ///< Werdna is where the steps took him
		kMalorBounces,   ///< 206: back where he was
		kMalorRock,      ///< 200: he dies
		kMalorOblivion   ///< below level 12: CAMP 24 asks first
	};

	/**
	 * CAMP 20: MALOR in Werdna's camp. Levels 13 and 14 count as 0 and -1.
	 * Only some routes are open, more once the wall on level 2 is blown
	 * (global 2059); between 11 and 12 only by the stairs' squares.
	 * @param levelCount  Global 1148[1], the maze records of the scenario
	 */
	static int malor(MazeState &state, int east, int north, int up, bool wallBlown,
		int levelCount);

	enum UseKind {
		kUseSpell,     ///< the item's spell is cast
		kUseMessage,   ///< only a message
		kUsePages,     ///< a text of several lines in a large window
		kUseBlackBox   ///< the black box opens
	};

	/** What U)SE does with an item */
	struct ItemUse {
		int kind = kUseMessage;
		int message = 0;   ///< kUseMessage: the text; kUsePages: its first line
		int spell = 0;     ///< kUseSpell
	};

	/**
	 * CAMP 57: the black box, the items that only talk or show a text,
	 * then as in I-III, but an item breaks with 40 x its chance in 4000
	 */
	static ItemUse useItem(Character &c, uint slot, const ItemList &items,
		WerdnaSaveGame &game);

	enum {
		kBoxSlots = 8   ///< Werdna's own item places, all shown in the box
	};

	/** CAMP 61: the places past Werdna's items are emptied for the box */
	static void openBlackBox(Character &werdna);

	/** CAMP 62: all eight places stay his, the empty ones as item 0 */
	static void closeBlackBox(Character &werdna);

	/**
	 * CAMP 67: an item that is not equipped or cursed goes to the first
	 * free place of the box
	 */
	static bool putInBox(Character &werdna, uint slot, WerdnaSaveGame &game);

	/** CAMP 68: an item of the box (place 1 to 19) to Werdna's first empty place */
	static bool takeFromBox(Character &werdna, uint place, WerdnaSaveGame &game);

	/**
	 * SPECIALS 25: whether Werdna has the item, or wears it if @p equipped;
	 * in the black box it counts as had but never as worn
	 */
	static bool hasItem(const Character &werdna, int id, bool equipped, const WerdnaSaveGame &game);

	/** SPECIALS 18: item @p id is taken from Werdna, and from the black box he carries */
	static void takeItem(Character &werdna, int id, WerdnaSaveGame &game);

	/** What a pool of SPECIALS 77 did to Werdna */
	struct Wading {
		int text = -1;          ///< special text, or -1
		bool alliesFlee = false; ///< his monsters are gone
		int item = -1;          ///< given through SPECIALS 15, or -1
		int itemText = -1;      ///< shown with it
	};

	/**
	 * SPECIALS 77: Werdna wades into a pool of kind @p pool (aux 0, 0 to 3);
	 * alignment, hit points and items change here
	 */
	static Wading wade(Character &werdna, int pool, WerdnaSaveGame &game);

	/**
	 * SPECIALS 82: whether a gate lets Werdna by; @p bits has 1 for good,
	 * 2 for neutral and 4 for evil
	 */
	static bool alignmentLetsBy(const Character &werdna, int bits);

	enum GiveResult {
		kGiveHad,       ///< he has it already: nothing happens
		kGiveCarried,   ///< "YOU HAVE OBTAINED ^."
		kGiveBoxed,     ///< and text 84, it went in the black box
		kGiveBoxFull,   ///< text 85
		kGiveNoRoom     ///< text 83
	};

	/**
	 * SPECIALS 15 to 17: an item for Werdna, in an empty place of his or
	 * his black box. Some items he may have only once.
	 */
	static int giveItem(Character &werdna, int id, WerdnaSaveGame &game);

	/**
	 * SPECIALS 33: Werdna's items closed up over the empty places, then
	 * the places to choose from, all or the unequipped
	 */
	static Common::Array<uint> itemChoices(Character &werdna, bool all);

	enum {
		kTextGatesOpen = 65,      ///< the gates of hell: will he enter
		kTextFruitPlucked = 68    ///< he comes back out of hell with the fruit
	};

	/**
	 * SPECIALS 48: the chimes, the diary and the black candle, used in
	 * that order (@p step 0 to 2), open the gates of hell
	 * @returns the special text: 63, 64, kTextGatesOpen, or 76
	 */
	static int useAtGates(int id, int &step);

	/** SPECIALS 48: the special text of what happens in hell */
	static int hellText(const Character &werdna, const WerdnaSaveGame &game);

	/** SPECIALS 38: how many of the stones 1 to 3 lie on the altar */
	static int stonesOnAltar(const WerdnaSaveGame &game);

	/** SPECIALS 43: Werdna has one of the swords 7 to 9, the box counted */
	static bool hasSword(const Character &werdna, const WerdnaSaveGame &game);

	enum Offering {
		kOfferVanishes,   ///< 189 and 190: it vanishes
		kOfferPlaced,     ///< 195 to 197: the stone stays on the altar
		kOfferStruck,     ///< 177 to 179: lightning destroys the stone
		kOfferFatal       ///< 215 to 217: lightning destroys Werdna
	};

	/**
	 * SPECIALS 41: the item of the place is given up; a stone stays only
	 * if its gem was used (2036[2] to 2036[4])
	 */
	static int offerItem(Character &werdna, uint slot, WerdnaSaveGame &game);
};

} // End of namespace Wizardry

#endif
