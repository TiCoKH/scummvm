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

#ifndef WIZARDRY_GAME_SPECIALS_H
#define WIZARDRY_GAME_SPECIALS_H

#include "wizardry/game/maze.h"
#include "wizardry/data/message_data.h"

namespace Wizardry {

/** The special squares of the maze: a text, and something that happens */
class Specials {
public:
	enum Kind {
		kNothing,
		kTextOnly,       ///< so many times, or for ever
		kGiveItem,
		kPool,           ///< someone wades in
		kSearch,         ///< asked first: a fight, or something to find
		kRequireItem,    ///< nobody has it: back a square
		kAlignmentGate,
		kLightOrArmor,
		kToCastle,
		kArmRooms,       ///< the rooms around are guarded again
		kRiddle,         ///< the answer is typed; wrong: back a square
		kPayFee,         ///< pay, and perhaps be taken elsewhere
		kSphinx,         ///< Wizardry II: the riddle for the Staff of Gnilda
		kPictureText,    ///< Wizardry III: a picture, then the text
		kSendAway,       ///< Wizardry III: elsewhere on the level, unless an item is carried
		kGuardEvil,      ///< Wizardry III: the guardian of the Crystal of Evil
		kGuardGood       ///< Wizardry III: the guardian of the Crystal of Good
	};

	// Wizardry II's sphinx
	enum {
		kStaffOfGnilda = 124,
		kFirstKnightPiece = 125,   ///< the five pieces of the Knight of Diamonds
		kLastKnightPiece = 129,
		kFirstGuardian = 73        ///< monster guarding the first piece; 74 the next...
	};

	// Wizardry III's special objects
	enum {
		kOrbOfEarithin = 1,
		kNeutralCrystal = 2,
		kEvilCrystal = 3,
		kGoodCrystal = 4,
		kShipInBottle = 5
	};

	struct Fee {
		int64 amount = 0;
		Common::String shown;   ///< the amount as the text gives it
		int destination = 0;    ///< a square whose numbers say where to; 0 for none
	};

	struct Event {
		int kind;
		int text;      ///< which text; below zero for none
		int param;
		bool happens;  ///< false if it was there only so many times and they are over
	};

	/** Also counts down an event that happens only so many times */
	static Event begin(MazeLevel &level, uint index);

	/** Codes at the start of a line: '@' new page, '$' left, '^' under the line before */
	static Common::Array<Common::String> text(const MessageData &messages, int text);

	/** What a search finds: a monster to fight (above zero), or an item */
	static int searchMonster(const Event &event);
	static int searchItem(const Event &event);

	/** Wizardry III: a search that trades one item for another */
	static bool isTrade(const Event &event);

	/** The member's place in the party, or -1 */
	static int trade(Party &party, const Event &event);

	/** The member's place in the party, or -1 */
	static int giveItem(Party &party, int item);

	static bool anyoneCarries(const Party &party, int item);

	/** Someone in the roster carries it, the lost apart */
	static bool rosterCarries(const Party &party, int item);

	/** Wizardry III: items given only if nobody has one yet */
	static bool isOneOfAKind(int item) {
		return item == 6 || item == 8 || item == 10 || item == 11;
	}

	/** Wizardry III: waits while nobody has the orb, the neutral crystal or its own */
	static bool crystalGuarded(const Party &party, int kind);

	/** Gate bits: 1 good, 2 neutral, 4 evil */
	static bool gateLetsBy(const Party &party, int allowed);

	/** One square back, against the way the party faces */
	static void pushBack(MazeState &state);

	static void lightOrArmor(MazeState &state, int param);

	/** Effect 0 to 6, or -1 for a random one */
	static void wade(Character &c, int effect);

	/** An answer starting with '$' needs only to be part of what was typed */
	static bool riddleSolved(const MessageData &messages, int text, const Common::String &answer);

	/** A letter from 'A' on for the destination, then the amount */
	static Fee fee(const MessageData &messages, int text);

	static int64 partyGold(const Party &party);

	static void payFee(Party &party, int64 amount);

	/** One character alone, with the five pieces equipped */
	static bool sphinxMayTry(const Party &party);

	/** A bit for each piece someone in the roster has, the lost apart */
	static int16 knightPiecesOwned(const Party &party);

	static void pieceFound(MazeState &state, int item);

	static bool guardianGone(const MazeState &state, int monster);

	static bool isGuardian(int monster) {
		return monster >= kFirstGuardian && monster <= kFirstGuardian + kLastKnightPiece - kFirstKnightPiece;
	}
};

} // End of namespace Wizardry

#endif
