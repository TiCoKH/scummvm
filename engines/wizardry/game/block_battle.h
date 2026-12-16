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
#include "wizardry/game/block_spells.h"
#include "wizardry/game/items.h"
#include "wizardry/game/monsters.h"
#include "wizardry/game/party.h"
#include "wizardry/game/random.h"
#include "wizardry/data/message_data.h"

namespace Wizardry {

class BlockMaze;
struct BlockMazeState;

/**
 * A fight of Wizardry V (segments COMBAT, CINIT, CUTIL, SWINGASW and CASTASPE).
 * Group 0 is the party, groups 1 to 4 the monsters.
 */
class BlockBattle {
public:
	enum {
		kParty = 0,
		kGroups = 5,       ///< the party and the monsters
		kAllies = 5,       ///< what the party summoned
		kAllGroups = 6,
		kMaxMembers = 9,
		kGatekeeper = 126,
		/** Global 970: her fight; her shield is up until ABRIEL (global 969) */
		kSorn = 127,
		/** Groups that copy the party; REWARDS 41 takes its reward by level 8's flags */
		kPartyCopies = 128
	};

	/** What a member does in the round; spells are above zero */
	enum Action {
		kParry = 0,
		kFight = -1,
		kRun = -2,         ///< for a monster, running away
		kNoAction = -3,    ///< not ordered yet; for a monster, breathing
		kCallHelp = -4,
		kDispel = -5,
		kHide = -6,
		kSteal = -6        ///< for a monster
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
		kRanAway,
		kTeleported,   ///< MALOR: elsewhere on the level, without a reward
		kRecalled      ///< LOKTOFEIT: back to the castle
	};

	/** CUTIL 21: why a spell cannot be ordered */
	enum SpellCheck {
		kCastable,
		kExhausted,
		kUnknownSpell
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
		int16 disrupted;   ///< rounds left; a spell may not come out
		int16 silenced;    ///< rounds left
	};

	struct Group {
		bool identified;
		int alive;
		int start;
		int monsterId;   ///< -1 for none
		int resistBonus;   ///< CORTU, against every spell
		int antiMagic;     ///< BACORTU: the group's spells may fizzle
		int mageLevel;     ///< the spell levels left to the monsters
		int priestLevel;
		uint8 resistChance[2];   ///< the record's, until MAHAMAN takes them
		Fighter members[kMaxMembers];
		bool copied;       ///< CINIT 19: record is one of the party, not the monster's
		Monster record;
	};

	/** A line of the list of monsters, as drawn at the start of the round */
	struct ShownGroup {
		uint group;
		Common::String line;   ///< "count NAME"
		int able;              ///< how many could fight
	};

	BlockBattle(Party &party, const MonsterList &monsters, const BlockSpells &spells, const MessageData &messages,
		Dice &dice);

	/**
	 * CINIT 19, 16 and 23: the groups, who surprised whom and whether
	 * the monsters are friendly
	 */
	void begin(int monsterId, int roomKind, BlockMazeState &maze);

	bool isFriendly() const { return _friendly; }

	/** CINIT 24: fighting friendly monsters may turn the good evil, and leaving the evil good */
	void answerFriendly(bool fight);

	Surprise surprise() const { return _surprise; }
	int roomKind() const { return _roomKind; }
	const Group &group(uint g) const { return _groups[g]; }
	/** The picture of group @p g's monster, or of a member it copies */
	int picture(uint g) const;
	int firstMonster() const { return _firstMonster; }

	/** The groups of monsters still there */
	int monsterGroups() const;

	/** CUTIL 43: "N) count NAME", with how many can fight */
	Common::String groupLine(uint g, int &able) const;

	/** CUTIL 47: "1) count NAME" of the summoned; empty without them */
	Common::String alliesLine() const;

	/**
	 * The lists of CUTIL 43 and 47 as drawn at the start of the round.
	 * The original leaves them alone until the next one, even after
	 * CUTIL 48 has moved a group forward.
	 */
	const Common::Array<ShownGroup> &shownGroups() const { return _shown; }
	const Common::String &shownAllies() const { return _shownAllies; }

	/** CUTIL 37 and 44: the dead dropped, the party sorted, and the outcome */
	void prepareRound();

	/** CUTIL 48: a group further back may come forward, past the one before it */
	void advanceGroups(Common::Array<Common::String> &lines);

	/** CUTIL 2: everyone's initiative, and the orders cleared */
	void startOrders();

	/**
	 * CUTIL 16 and 18: what the party list shows over a member's status
	 * from the first order to the end of the round; else empty
	 */
	const Common::String &orderText(uint member) const { return _orderText[member]; }

	bool canOrder(uint member) const;
	bool mayFight(uint member) const;
	bool mayDispel(uint member) const;
	bool mayHide(uint member) const;

	/** CUTIL 2 and 26: a disrupted member may not get to cast */
	bool mayCast(uint member);
	bool isHidden(uint member) const { return _hidden[member] == 1; }

	/** CUTIL 5: the groups the member's weapon reaches */
	int reachableGroups(uint member) const;

	/** CUTIL 5 for a spell: the groups it can be cast on */
	int spellGroups() const;

	SpellCheck checkSpell(uint member, int spell) const;

	void orderFight(uint member, int g);
	void orderParry(uint member);
	void orderHide(uint member);
	void orderSpell(uint member, int spell, int target);
	void orderDispel(uint member, int g);
	/** CUTIL 12 to 14 and 11: the item's spell, and whether the item breaks */
	void orderItem(uint member, uint slot, const Item &item, int target);

	/** CUTIL 33: the spells ordered are spent, and the items that break change */
	void spendSpells();

	/** CUTIL 2: after the orders, who parries or hides */
	void endOrders();

	/**
	 * CUTIL 28
	 * @returns true if the party got away
	 */
	bool tryRun();

	/**
	 * CINIT 2 and COMBAT 6: the monsters choose, then everyone acts by
	 * initiative
	 * @returns false when MAHAMAN waits for a boon to be chosen
	 */
	bool runRound(Common::Array<Common::String> &lines);

	/** The rest of the round, after the boon */
	bool continueRound(Common::Array<Common::String> &lines);

	bool boonPending() const { return _boonPending; }
	/** The three boons offered, numbers of CASTASPE 23 */
	const Common::Array<int> &boons() const { return _boons; }
	/** CASTASPE 23 */
	void chooseBoon(uint index);

	Outcome outcome() const { return _outcome; }

	/** MALOR's square, within a block of the level */
	void teleportPlace(uint &block, int &x, int &y) const;

	/**
	 * CINIT 15 and REWARDS 74 to 78: the experience shared by those
	 * still standing
	 * @returns what each one got
	 */
	int64 awardExperience();

	/** REWARDS 76 and 78: the people (record type 6) among the groups beaten */
	Common::Array<uint> peopleBeaten() const;

	/** REWARDS 41: the reward table of the fight, and its gold factor (monster 128's by level 8's flags) */
	int rewardTable(int &goldFactor) const;

	/**
	 * SHOPS 33: a wiped out party. The bodies stay in the maze, now
	 * and then somewhere else.
	 */
	static void wipeOut(Party &party, const BlockMaze &level, const BlockMazeState &maze, int deepestLevel,
		Dice &dice);
	/** SHOPS 34: the items a wiped out member keeps */
	static void dropItems(Character &c, Dice &dice);

private:
	Party &_party;
	const MonsterList &_monsters;
	const BlockSpells &_spells;
	const MessageData &_messages;
	Dice &_dice;
	BlockMazeState *_maze = nullptr;
	Common::Array<ShownGroup> _shown;
	Common::String _shownAllies;

	/** The spell being cast (CASTASPE 1's locals) */
	struct Cast {
		uint group;
		uint member;
		int level;
		int target;    ///< the group aimed at; a member for a spell on a person
		uint victim;
		int spell;
	};
	Cast _cast;

	Group _groups[kAllGroups];
	int8 _hidden[Party::kMaxMembers];   ///< global 957: 1 hidden, -1 seen
	Common::String _orderText[Party::kMaxMembers];
	Surprise _surprise = kNoSurprise;
	Outcome _outcome = kUndecided;
	bool _friendly = false;
	int _roomKind = kWandering;
	int _mazeLevel = 1;
	int _firstMonster = -1;
	int _monsterStrength = 0;   ///< global 971
	int _partyStrength = 0;     ///< global 972
	uint _place[Party::kMaxMembers];    ///< global 945: where each member stood at first
	bool _drained[Party::kMaxMembers];  ///< global 951: a level lost in this fight
	int16 _savedHpMax[Party::kMaxMembers];   ///< global 963: before the drain
	int8 _itemSlot[Party::kMaxMembers];      ///< global 57: the item used, or -1
	int16 _itemBecomes[Party::kMaxMembers];  ///< global 63: what it breaks into, or -1
	int _roundStep = 1;
	uint _roundGroup = 0;
	int _roundMember = 0;
	bool _boonPending = false;
	Common::Array<int> _boons;
	bool _abrielSummons = false;   ///< global 969: ABRIEL was cast, the Sorn's shield is gone
	bool _sorn = false;            ///< global 970: the fight is with the Sorn
	uint _teleportBlock = 0;
	int _teleportX = 0, _teleportY = 0;

	void clearOrderTexts();
	int rnd(int count);
	int rollDice(const Dice3 &dice);
	const Monster &monster(uint g) const;
	/**
	 * CINIT 19: a monster with word 57 bit 1 is one of the party, each
	 * group a member none of the others took
	 */
	void copyMember(uint g, uint &taken);

	void addGroup(uint g, int monsterId);
	void checkFriendly();
	int pickTarget(int front);
	bool canReach(int &target, int front);
	bool notProtected(int target, uint g) const;
	void monsterChoices();
	void allyChoices();
	bool mayAct(uint g, uint m, uint which);
	void maybeRun(uint g, uint m, int stronger, int weaker, int chance, int &action);
	int monsterSpell(uint g, uint m);
	int mageSpell(uint g, uint m);
	int priestSpell(uint g, uint m);
	void lowerSpellLevel(uint g, int &spellLevel);
	void swapMembers(uint a, uint b);
	void compactGroups();

	void partySwing(uint member, Common::Array<Common::String> &lines);
	void monsterSwing(uint g, uint m, Common::Array<Common::String> &lines);
	/** SWINGASW 12 on a group of monsters or the summoned */
	void swingAtGroup(uint g, uint m, uint target, Common::Array<Common::String> &lines);
	uint monsterVerb(int monsterClass);
	void slay(uint g, uint i);
	bool blowEffects(uint g, uint m, uint target, Common::Array<Common::String> &lines);
	bool blowStatus(uint g, uint m, uint target, int kind, uint save, uint element, uint message,
		Common::Array<Common::String> &lines);
	void destroyArmor(uint target, Common::Array<Common::String> &lines);
	void drainAttribute(uint g, uint target, Common::Array<Common::String> &lines);
	void drainLevel(uint g, uint target, Common::Array<Common::String> &lines);
	void steal(uint g, uint m, int hits, const Common::String &actor, Common::Array<Common::String> &lines);
	void runAway(uint g, uint m, Common::Array<Common::String> &lines);
	void callHelp(uint g, Common::Array<Common::String> &lines);
	void dispel(uint member, Common::Array<Common::String> &lines);
	bool saves(uint member, uint which, uint sides);
	void breathe(uint g, uint m, Common::Array<Common::String> &lines);

	void recover(int16 &status, int chance);
	void partyUpkeep();
	void groupUpkeep();

	int16 &hpOf(uint g, uint i);
	int16 &statusOf(uint g, uint i);
	int levelOf(uint g, uint i) const;
	int monsterClassOf(uint g) const;
	uint sizeOf(uint g) const;
	Common::String victimName(uint g, uint i, uint properBase, uint plainBase) const;

	void castSpell(uint g, uint m, Common::Array<Common::String> &lines);
	void mageEffect(Common::Array<Common::String> &lines);
	void priestEffect(Common::Array<Common::String> &lines);
	bool resists(uint g, uint i, uint which, Common::Array<Common::String> &lines);
	int resistChance(uint g, uint i, int base) const;
	void spellDamage(uint g, uint i, int damage, Common::Array<Common::String> &lines);
	void diceDamage(uint g, uint i, int count, int sides, Common::Array<Common::String> &lines);
	void spellKill(uint g, uint i);
	void changeArmor(uint g, int delta, uint from, uint to);
	void statusSpell(uint g, uint i, int chance, uint message, int kind, Common::Array<Common::String> &lines);
	void drainMagic(uint g, uint i);
	void groupStatusSpell(uint g, int base, bool susceptible, int below, uint message, int kind,
		Common::Array<Common::String> &lines);
	void elementSpell(uint g, int count, int sides, uint element, Common::Array<Common::String> &lines);
	void heal(uint i, int count, int sides, Common::Array<Common::String> &lines);
	void sideArmor(int delta);
	void vaskyre(uint g, Common::Array<Common::String> &lines);
	void malor();
	void mahaman(Common::Array<Common::String> &lines);
	void summon(int kind, Common::Array<Common::String> &lines);

	Common::String monsterName(uint g, int count) const;
	void showGroups();
	Common::String withArticle(uint base, const Common::String &name) const;
	Common::String attackLine(const Common::String &actor, uint verb, const Common::String &victim,
		int hits, int damage) const;
};

} // End of namespace Wizardry

#endif
