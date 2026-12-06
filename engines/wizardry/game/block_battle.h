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

#ifndef WIZARDRY_GAME_BLOCK_BATTLE_H
#define WIZARDRY_GAME_BLOCK_BATTLE_H

#include "common/array.h"
#include "common/str.h"
#include "wizardry/game/monsters.h"
#include "wizardry/game/party.h"
#include "wizardry/game/random.h"
#include "wizardry/resources/messages.h"

namespace Wizardry {

class BlockMaze;
struct BlockMazeState;

/**
 * A fight of Wizardry V (segments COMBAT, CINIT, CUTIL and SWINGASW).
 * Group 0 is the party, groups 1 to 4 the monsters.
 */
class BlockBattle {
public:
	enum {
		kParty = 0,
		kGroups = 5,
		kMaxMembers = 9
	};

	/** What a member does in the round; spells are above zero */
	enum Action {
		kParry = 0,
		kFight = -1,
		kRun = -2,
		kNoAction = -3,
		kHide = -6
	};

	enum Surprise {
		kNoSurprise,
		kPartySurprises,
		kMonstersSurprise
	};

	enum Outcome {
		kUndecided,
		kVictory,
		kDefeat,
		kRanAway
	};

	/** The kinds of fight of RUNNER 51 */
	enum RoomKind {
		kWandering,
		kRoom,
		kGuardedRoom
	};

	struct Fighter {
		int16 target;
		int16 action;
		int16 initiative;
		int16 extraSwings;
		int16 hp;
		int16 acModifier;
		int16 level;
		int16 status;
	};

	struct Group {
		bool identified;
		int alive;
		int start;
		int monsterId;   ///< -1 for none
		Fighter members[kMaxMembers];
	};

	BlockBattle(Party &party, const MonsterList &monsters, const MessageFile &messages, Dice &dice);

	/**
	 * CINIT 19, 16 and 23: the groups, who surprised whom and whether
	 * the monsters are friendly
	 */
	void begin(int monsterId, int roomKind, const BlockMazeState &maze);

	bool isFriendly() const { return _friendly; }

	/** CINIT 24: fighting friendly monsters may turn the good evil, and leaving the evil good */
	void answerFriendly(bool fight);

	Surprise surprise() const { return _surprise; }
	int roomKind() const { return _roomKind; }
	const Group &group(uint g) const { return _groups[g]; }
	int firstMonster() const { return _firstMonster; }

	/** The groups of monsters still there */
	int monsterGroups() const;

	/** CUTIL 43: "N) count NAME", with how many can fight */
	Common::String groupLine(uint g, int &able) const;

	/** CUTIL 37 and 44: the dead dropped, the party sorted, and the outcome */
	void prepareRound();

	/** CUTIL 2: everyone's initiative, and the orders cleared */
	void startOrders();

	bool canOrder(uint member) const;
	bool mayFight(uint member) const;
	bool mayDispel(uint member) const;
	bool mayHide(uint member) const;
	bool isHidden(uint member) const { return _hidden[member] == 1; }

	/** CUTIL 5: the groups the member's weapon reaches */
	int reachableGroups(uint member) const;

	void orderFight(uint member, int g);
	void orderParry(uint member);
	void orderHide(uint member);

	/** CUTIL 2: after the orders, who parries or hides */
	void endOrders();

	/**
	 * CUTIL 28
	 * @returns true if the party got away
	 */
	bool tryRun();

	/** CINIT 2 and COMBAT 6: the monsters choose, then everyone acts by initiative */
	void runRound(Common::Array<Common::String> &lines);

	Outcome outcome() const { return _outcome; }

	/**
	 * CINIT 15 and REWARDS 74 to 78: the experience shared by those
	 * still standing
	 * @returns what each one got
	 */
	int64 awardExperience();

	/** REWARDS 41: the reward table of the fight, and its gold factor */
	int rewardTable(int &goldFactor) const;

	/**
	 * SHOPS 33: a wiped out party. The bodies stay in the maze, now
	 * and then somewhere else.
	 */
	static void wipeOut(Party &party, const BlockMaze &level, const BlockMazeState &maze, int deepestLevel,
		Dice &dice);

private:
	Party &_party;
	const MonsterList &_monsters;
	const MessageFile &_messages;
	Dice &_dice;

	Group _groups[kGroups];
	int8 _hidden[Party::kMaxMembers];   ///< global 957: 1 hidden, -1 seen
	Surprise _surprise = kNoSurprise;
	Outcome _outcome = kUndecided;
	bool _friendly = false;
	int _roomKind = kWandering;
	int _mazeLevel = 1;
	int _protect = 0;
	int _firstMonster = -1;
	int _monsterStrength = 0;   ///< global 971
	int _partyStrength = 0;     ///< global 972
	uint _place[Party::kMaxMembers];    ///< global 945: where each member stood at first

	int rnd(int count);
	int rollDice(const Dice3 &dice);
	const Monster &monster(uint g) const;

	void addGroup(uint g, int monsterId);
	void checkFriendly();
	int pickTarget(int front);
	bool canReach(int &target, int front);
	bool notProtected(int target, uint g) const;
	void monsterChoices();
	void swapMembers(uint a, uint b);
	void compactGroups();

	void partySwing(uint member, Common::Array<Common::String> &lines);
	void monsterSwing(uint g, uint m, Common::Array<Common::String> &lines);
	uint monsterVerb(int monsterClass);

	Common::String monsterName(uint g, int count) const;
	Common::String withArticle(uint base, const Common::String &name) const;
	Common::String attackLine(const Common::String &actor, uint verb, const Common::String &victim,
		int hits, int damage) const;
};

} // End of namespace Wizardry

#endif
