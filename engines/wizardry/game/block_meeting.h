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

#ifndef WIZARDRY_GAME_BLOCK_MEETING_H
#define WIZARDRY_GAME_BLOCK_MEETING_H

#include "common/array.h"
#include "common/str.h"
#include "wizardry/game/block_walk.h"

namespace Wizardry {

class ItemList;
class MessageData;
class Party;
class RewardList;
struct ScenarioData;
struct Monster;

/**
 * Wizardry V: meeting a person (ROLLER 1). The person's record (type 6,
 * 256 words) holds the scripts that its reactions run; ROLLER 28 to 30
 * carry them out. What is said goes to a window of four lines.
 */
class BlockMeeting {
public:
	enum {
		kRows = 4,
		kReactions = 8,
		kScripts = 13,
		kSteps = 8
	};

	/** The party's options (message 11050) */
	enum Option {
		kOptionFight,
		kOptionSteal,
		kOptionTalk,
		kOptionGive,
		kOptionKatu,
		kOptionBarter,
		kOptionPool,
		kOptionLeave
	};

	/** The kinds of reaction (ROLLER 31) */
	enum Reaction {
		kReactionItem = 1,    ///< the item given
		kReactionGold = 2,    ///< gold given adds up to the value
		kReactionBought = 3,  ///< the item bought from the person
		kReactionTraded = 4,  ///< the wanted item traded
		kReactionSold = 5,    ///< the item sold to the person
		kReactionLeave = 6
	};

	/** What the party is asked, typed or chosen in the view */
	enum Ask {
		kAskNone,
		kAskTalk,      ///< a line for T)ALK
		kAskGive,      ///< G)OLD or I)TEM
		kAskGold,      ///< how much gold, typed
		kAskItem,      ///< which item to give, 1 to the number listed
		kAskBarter,    ///< B)UYING or S)ELLING
		kAskBuy,       ///< which of the person's wares
		kAskSell,      ///< which of the member's items
		kAskTrade      ///< Y or N: the wanted item for the one offered
	};

	enum Outcome {
		kStay,
		kFight,      ///< the person's monster (word 3)
		kLeave,      ///< back to the maze
		kCastle      ///< script command 9
	};

	/** The window as it is to be shown, and what comes then */
	struct Output {
		enum Then {
			kPause,   ///< WIZARDRY 16, once or twice
			kWait     ///< PRESS ~ until RETURN
		};

		Common::String rows[kRows];
		Then then = kPause;
		uint pauses = 1;
	};

private:
	Party &_party;
	const MessageData &_messages;
	const RewardList &_rewards;
	const ItemList &_items;
	Dice &_dice;
	BlockLevels *_levels = nullptr;
	BlockMazeState *_state = nullptr;
	uint _person = 0;
	byte _record[BlockLevels::kPersonSize];
	Common::String _name;          ///< local 259
	bool _hostile = false;         ///< local 305: someone of the party is of the other side
	uint16 _flags = 0;             ///< local 349: the person's flags for this meeting
	int _member = -1;              ///< local 322
	int _stealChance = 35;         ///< local 321
	int _goldGiven = 0;            ///< local 345
	int _counter = 0;              ///< local 344: scripts 13 and 15, the question asked
	Ask _ask = kAskNone;
	Common::Array<uint> _listed;   ///< the member's items listed for G)IVE or S)ELLING
	Common::Array<int> _wares;     ///< local 312: what the person sells
	int _priceFactor = 0;          ///< local 307: percent of the price
	int _wanted = 0;               ///< local 347: the item the person trades for
	int _tradeFor = 0;             ///< local 348: what it gives for it
	uint _tradeSlot = 0;
	Outcome _outcome = kStay;
	Common::String _rows[kRows];
	Common::Array<Output> _pending;

	struct Frame {
		uint script;
		uint step;
	};
	Common::Array<Frame> _frames;
	bool _thenLeave = false;       ///< L)EAVE: once the script is done
	bool _checkAfter = false;      ///< ROLLER 1: what may follow the options 1 to 6

	int word(uint index) const;
	void setWord(uint index, int value);
	int64 personGold() const;
	void setPersonGold(int64 gold);
	bool levelFlag(uint flag) const;

	/** CXP 1,58: '^' in a message stands for someone's name */
	Common::String named(uint message, int member) const;
	/** ROLLER 7: a line for a moment */
	void sayLine(const Common::String &text, uint pauses = 1);
	/** ROLLER 10 (@p wait) and 13: the lines from a message on */
	void sayLines(uint message, bool wait);
	/** ROLLER 5: a line at the bottom, the rest moved up */
	void scrollLine(const Common::String &text);
	void waitKey();
	void clearRows();

	/** ROLLER 21 */
	void leave(bool silent);
	/** ROLLER 23 */
	void fight();
	/**
	 * ROLLER 22: the person takes the side of the party's evil ones
	 * (@p withParty) or the other one
	 */
	void takeSide(bool withParty);
	/** ROLLER 24: a theft; 1 done, -1 caught, 0 neither */
	int contest(int thiefLevel, int victimLevel, bool mayWin);
	/** ROLLER 25, 27: the person tries to steal from a member */
	void stealFrom(uint member);
	void stealAttempt(uint member, int slot);
	/** ROLLER 31: the first reaction of a kind that fits runs its script */
	bool react(int kind, int value);
	void call(int script);
	/** ROLLER 28: the next step of the script running */
	void runStep();
	/** A member pays the person, if there is enough gold */
	bool payPerson(Character &who, int amount);
	/** The person's flags; @p kept for those that stay in the record */
	void changeFlag(int flag, bool on, bool kept);
	void sayCost(int amount);
	/** ROLLER 29, 30 */
	void command(int command, int arg);
	/** ROLLER 17, 18: an item to a member, or to the first who can take it */
	int giveItem(int item);
	static bool takeItem(Character &c, int item);
	/** ROLLER 1: after the options 1 to 6 */
	void afterOption();
	/** ROLLER 56: the member steals from the person's reward (word 11) */
	void steal();
	/** ROLLER 43 */
	int rollDice(int count, int sides, int bonus);
	/** ROLLER 57: the member casts KATU at the person */
	void katu();
	/** '@p mark' in @p text stands for @p with */
	static Common::String fillIn(const Common::String &text, char mark, const Common::String &with);
	/** ROLLER 16: what is in place @p slot becomes @p item */
	static void putItem(Character &c, uint slot, int item);

	/** ROLLER 37: the code of a word all know (11140 on), or -1 */
	int keyword(const Common::String &said) const;
	/** ROLLER 38: what the person makes of a word (word 9 on) */
	bool personWord(const Common::String &said);

	/** ROLLER 53: G, I or RETURN */
	void giveWhat(uint16 key);
	/** ROLLER 53: item @p number of the list, 0 for none */
	void giveItemAt(uint number);

	/** ROLLER 42: the reward of word 10, items only, rolled once */
	void rollWares();
	/** ROLLER 40: the item's price at @p factor percent, at most the person's gold */
	int64 price(int item, int factor) const;
	/** ROLLER 49: B, S or RETURN */
	void barter(uint16 key);
	/** ROLLER 52: the member's items not equipped */
	bool listSellable();
	/** ROLLER 51, 52: ware or item @p number of the list */
	void buy(uint number);
	void sell(uint number);
	/** ROLLER 47, 52 */
	void trade(bool yes);

public:
	BlockMeeting(Party &party, const MessageData &messages, const RewardList &rewards, const ItemList &items,
		Dice &dice);

	/** RUNNER 51: a monster that is a person may be met instead of fought */
	static bool meets(const Monster &monster, Dice &dice);

	/**
	 * ROLLER 1: the person's record, the name (one of a list for a gang),
	 * a little more gold, and whether the party is of the other side
	 */
	bool begin(const ScenarioData &scenario, BlockLevels &levels, BlockMazeState &state, uint person);
	/** ROLLER 4: the record written back */
	void end();

	/** "1) " and the name, then the gang's plural for a gang */
	Common::String nameLine() const;
	Common::String gangLine() const;
	int picture() const { return word(2); }
	int monster() const { return word(3); }
	const Common::String &name() const { return _name; }

	/** ROLLER 1: the greeting, word 8 */
	void greet();
	/** Options 1 to 6 are for one member; FIGHT and LEAVE for none */
	static bool needsMember(int option);
	/** Status worse than afraid may not act */
	bool mayAct(uint member) const;
	void choose(int option, uint member);

	/**
	 * What comes next, until the party is asked again
	 * @returns false once there is nothing more to show
	 */
	bool next(Output &out);
	Outcome outcome() const { return _outcome; }

	/** The window of what is said, as it is now */
	const Common::String *rows() const { return _rows; }
	Ask asking() const { return _ask; }
	int member() const { return _member; }
	/** ROLLER 32: "(name): " at the bottom for the line to be typed */
	void promptTalk();
	/** How long the typed line may be */
	uint talkLength() const;
	/** ROLLER 32, 34: what the member said; an empty line ends T)ALK */
	void talk(const Common::String &typed);

	/** ROLLER 55: the gold typed; empty or 0 gives nothing */
	void giveGold(const Common::String &typed);

	/** A key for G)OLD or I)TEM, B)UYING or S)ELLING, and Y or N */
	void key(uint16 ascii);
	/** A number of the list shown, 0 for RETURN */
	void pick(uint number);
	/** Window 304: the lines of the list, from row 1 on */
	Common::Array<Common::String> listLines() const;
	uint listCount() const;
	/** The question over the list */
	Common::String listQuestion() const;
};

} // End of namespace Wizardry

#endif
