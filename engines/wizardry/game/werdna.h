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

/** Wizardry IV: the rules that are Werdna's own (SHOPS 6, SPECIALS, RUNNER, CAMP) */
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

	/** WIZARDRY 1: global 2063, set when the file LINES.24 is on the disk */
	static bool linesOf24();

	/** SPECIALS 27: kind 200-299 after its fight roll */
	static Pentagram pentagram(int kind, uint monsterCount);

	/** The power of level 12 - maze level, with hit points and mage spells */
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

	/** UTILITIE 4: sixteen random patrols, and traps around encounter and guard squares */
	static void layOutPatrols(Patrols &patrols, const MazeLevel &level);

	/** RUNNER 53: clears up to four squares away; @p fromTrap starts at a trap (RUNNER 70, 72) */
	static void clearPatrol(Patrols &patrols, const MazeLevel &level, int x, int y,
		bool fromTrap = false);

	/** RUNNER 60 */
	static bool encounterChance(const Patrols &patrols, const MazeLevel &level,
		const MazeState &werdna, bool stepped);

	/** Globals 2071 and 2174: what became of the adventurers met on this visit */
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

		/** CINIT 37: @p first keeps his status whatever global 2171 says */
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

	/** What the original forgets when a game is saved */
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

	/** RUNNER 58 and 59: four tries for a character not slain, else the patrol leaves */
	static Encounter meetAdventurers(Patrols &patrols, const MazeLevel &level,
		const MazeState &werdna, bool stepped, int fromX, int fromY,
		const Fates &fates, bool noPatrols);

	/** RUNNER 59, CINIT 39: a character drawn from a table of the level */
	static int pickAdventurer(const MazeLevel &level, int table);

	/** UTILITIE 10 */
	static void resetItemPowers(WerdnaSaveGame &game);

	/** UTILITIE 11 */
	static bool hasItemPower(const Character &c, uint slot, const ItemList &items);

	enum {
		kPowerNoText = -1,
		kPowerScrying = -2   ///< the orb's lines, as in Wizardry III
	};

	/** UTILITIE 12: returns the message, kPowerNoText or kPowerScrying */
	static int invokeItem(Party &party, uint member, uint slot, const ItemList &items,
		MazeState &state, WerdnaSaveGame &game);

	/** CAMP 71: the jeweled fruit with its pin pulled lies there, live (2036[6] = 5) */
	static void itemDropped(int id, const MazeState &state, WerdnaSaveGame &game);

	/** RUNNER 77: what the jeweled fruit did after a command */
	struct Grenade {
		int message = 0;            ///< the count, 384 down to 380, or 0
		bool wallBlown = false;     ///< the wall on level 2 is open now
		bool werdnaKilled = false;  ///< he stood where it lay
	};

	/** RUNNER 77: the live fruit goes off at the fifth command */
	static Grenade tickGrenade(const MazeState &state, WerdnaSaveGame &game);

	/** RUNNER 77 and 1: the wall between 15/15 and 15/16 of level 2 is gone */
	static void blowWall(MazeLevel &level);

	/** RUNNER 1: the jail card (2036[8]) moves Werdna out of a closed square */
	static void leaveJail(MazeState &state, const MazeLevel &level, WerdnaSaveGame &game);

	/** RUNNER 69: aux 0 + aux 2 times 1d aux 1, or aux 2 + a roll of aux 0 if aux 1 < 0 */
	static void squareDamage(Character &werdna, const MazeLevel &level, uint index);

	enum {
		kIndirectAux = -10000   ///< aux 2 below it points at the square's numbers
	};

	/** RUNNER 74: messages from -aux 2 on, ten bytes each: x, y, aux 2, aux 1, aux 0 */
	static bool indirectAux(const MessageData &messages, int x, int y, int aux[3]);

	/** Global 2036[1]: the winged boots keep Werdna up, on levels 1 to 12 */
	static bool levitates(const MazeState &state, const WerdnaSaveGame &game);

	/** RUNNER 61: levels 13 and 14 count as 0 and -1 */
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

	/** CAMP 20: MALOR; levels 13 and 14 count as 0 and -1 */
	static int malor(MazeState &state, int east, int north, int up, bool wallBlown,
		int levelCount);

	enum UseKind {
		kUseSpell,     ///< the item's spell is cast
		kUseMessage,   ///< only a message
		kUsePages,     ///< a text of several lines in a large window
		kUseBlackBox   ///< the black box opens
	};

	struct ItemUse {
		int kind = kUseMessage;
		int message = 0;   ///< kUseMessage: the text; kUsePages: its first line
		int spell = 0;     ///< kUseSpell
	};

	/** CAMP 57: items break with 40 x their chance in 4000 */
	static ItemUse useItem(Character &c, uint slot, const ItemList &items,
		WerdnaSaveGame &game);

	enum {
		kBoxSlots = 8   ///< Werdna's own item places, all shown in the box
	};

	/** CAMP 61: the places past Werdna's items are emptied for the box */
	static void openBlackBox(Character &werdna);

	/** CAMP 62: all eight places stay his, the empty ones as item 0 */
	static void closeBlackBox(Character &werdna);

	/** CAMP 67 */
	static bool putInBox(Character &werdna, uint slot, WerdnaSaveGame &game);

	/** CAMP 68: an item of the box (place 1 to 19) to Werdna's first empty place */
	static bool takeFromBox(Character &werdna, uint place, WerdnaSaveGame &game);

	/** SPECIALS 25: an item in the black box counts as had, never as worn */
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

	/** SPECIALS 77: a pool of kind @p pool (aux 0, 0 to 3) */
	static Wading wade(Character &werdna, int pool, WerdnaSaveGame &game);

	/** SPECIALS 82: @p bits has 1 for good, 2 for neutral and 4 for evil */
	static bool alignmentLetsBy(const Character &werdna, int bits);

	enum GiveResult {
		kGiveHad,       ///< he has it already: nothing happens
		kGiveCarried,   ///< "YOU HAVE OBTAINED ^."
		kGiveBoxed,     ///< and text 84, it went in the black box
		kGiveBoxFull,   ///< text 85
		kGiveNoRoom     ///< text 83
	};

	/** SPECIALS 15 to 17 */
	static int giveItem(Character &werdna, int id, WerdnaSaveGame &game);

	/** SPECIALS 33 */
	static Common::Array<uint> itemChoices(Character &werdna, bool all);

	enum {
		kTextGatesOpen = 65,      ///< the gates of hell: will he enter
		kTextFruitPlucked = 68    ///< he comes back out of hell with the fruit
	};

	/** SPECIALS 48: chimes, diary and black candle in that order open the gates of hell */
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

	/** SPECIALS 41: a stone stays only if its gem was used (2036[2] to 2036[4]) */
	static int offerItem(Character &werdna, uint slot, WerdnaSaveGame &game);
};

} // End of namespace Wizardry

#endif
