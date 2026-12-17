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

#ifndef WIZARDRY_GAME_BATTLE_H
#define WIZARDRY_GAME_BATTLE_H

#include "wizardry/game/items.h"
#include "wizardry/game/maze.h"
#include "wizardry/game/message_lines.h"
#include "wizardry/game/monsters.h"
#include "wizardry/game/spells.h"

namespace Wizardry {
class Inn;
}
#include "wizardry/data/message_data.h"

namespace Wizardry {

/**
 * A fight, by the rules of Wizardry I.
 *
 * A round has ten steps. Everyone able to act has an initiative from 1 to
 * 10 and acts in that step, the party before the monsters. The party gives
 * its orders before the round; the monsters choose when it starts.
 *
 * An action above zero is the casting of the spell of that number.
 */
class Battle {
public:
	enum {
		kGroupCount = 5,      ///< group 0 is the party
		kMaxInGroup = 9
	};

	enum Action {
		kParry = 0,
		kFight = -1,
		kRunAway = -2,
		kBreath = -3,
		kCallHelp = -4,
		kDispel = -5,
		kNotChosen = -999
	};

	/** The boons HAMAN and MAHAMAN offer three of; HAMAN mostly the first four */
	enum Boon {
		kBoonCure,       ///< everyone not dead is well again
		kBoonSilence,    ///< the monsters of the first three groups cannot cast for a while
		kBoonWeaken,     ///< they drop to level 1 and lose their magic resistance
		kBoonDestroy,    ///< all monsters are gone
		kBoonHeal,       ///< everyone not dead gets all hit points back
		kBoonProtect,    ///< 20 off the party's armour class
		kBoonRaise,      ///< everyone not lost lives again, with all hit points
		kBoonCount
	};

	enum Surprise {
		kNoSurprise,
		kPartySurprises,     ///< the monsters do nothing in the first round
		kMonstersSurprise    ///< the party gives no orders in the first round
	};

	enum Outcome {
		kUndecided,
		kVictory,
		kRanAway,
		kDefeat,      ///< nobody in the party can act any more
		kRecalled,    ///< LOKTOFEIT: back in the castle, without items and most gold
		kTeleported,  ///< MALOR: somewhere else in the maze
		kLeftInPeace  ///< the monsters were friendly and the party went its way
	};

	struct Fighter {
		int16 target;
		int16 action;
		int16 initiative;   ///< step of the round, or -1 for nothing
		int16 hp;
		int16 acModifier;
		int16 silencedRounds;
		int16 level;
		int16 status;
	};

	struct Group {
		bool identified;
		int16 aliveCount;
		int16 startCount;   ///< what experience is paid for
		int16 monsterId;
		Fighter members[kMaxInGroup];
		Monster enemy;
	};

	/** A line of the list of monsters, as drawn at the start of the round */
	struct ShownGroup {
		int group;
		Common::String line;   ///< "3 SLIMES"
		int able;              ///< how many of them could act
	};

private:
	Party &_party;
	const MonsterList &_monsters;
	const MessageData &_messages;
	MazeState &_maze;

	Group _groups[kGroupCount];
	int _surprise = kNoSurprise;
	Outcome _outcome = kUndecided;
	bool _canRun = true;
	int _kind = kEncounterCorridor;
	int16 _itemSlot[kMaxInGroup];   ///< the pack place of the item a member uses, or -1
	int16 _breakTo[kMaxInGroup];    ///< what that item turns into, or -1 if it holds
	bool _friendly = false;
	bool _drained[Party::kMaxMembers];
	Common::String _orderText[Party::kMaxMembers];
	int _partyStrength = 0, _enemyStrength = 0;
	MessageLines *_lines = nullptr;
	Common::Array<ShownGroup> _shown;

	// Where the round stands, so it can wait for the choice of a boon
	int _step = 11, _stepGroup = 0, _stepIndex = 0;
	Common::Array<int> _boons;   ///< the three boons offered; empty if none is asked for

	void clearOrderTexts();
	void castWish(int spell, int member);
	void continueRound();

	void loadEnemyGroup(int monsterId, int group);
	Common::String format(uint message, const Common::String &name, const Common::String &verb = Common::String(),
		const Common::String &victim = Common::String(), int hits = 0, int damage = 0) const;
	/** @param article  Message with the article, see MessageData::withArticle() */
	Common::String monsterName(int group, uint article) const;
	Common::String groupLine(int group, int &able) const;
	void showGroups();
	void writeBack();

	void updateParty();
	void sortParty();
	void enemiesChoose();
	bool enemyCanAffect(int group, int target);

	void memberAttacks(int member);
	void monsterAttacks(int group, int index);
	void hitSideEffects(int group, int victim);
	bool inflict(int group, int victim, int kind, int save, int resistBit);
	void drainLevels(int group, int victim);
	void killMember(int victim, uint message);
	void dispel(int member);
	void callForHelp(int group, int index);
	void monsterRuns(int group, int index);
	void breathe(int group, int index);

	// ---- spells
	void pickSpell(int group, int index);
	void cast(int group, int index);
	void applyMage(int spell, int group, int index, int targetGroup, int targetMember, int casterLevel);
	void applyPriest(int spell, int group, int index, int targetGroup, int targetMember, int casterLevel);
	Common::String fighterName(int group, int index, uint article) const;
	bool groupResists(int group, int index);
	void spellKill(int group, int index);
	void spellDamage(int group, int index, int damage);
	void spellDamageDice(int group, int index, int count, int sides);
	void spellDamageGroup(int group, int count, int sides, int element);
	void statusAttack(int group, int index, int resistChance, uint word, int effect);
	void adjustAC(int group, int by, int first, int last);
	void heal(int member, int count, int sides);

public:
	Battle(Party &party, const MonsterList &monsters, const MessageData &messages,
		MazeState &maze);

	/**
	 * Sets up the fight
	 * @param canRun  False for the fixed encounters, which hold the party
	 * @param kind    The EncounterKind
	 */
	void begin(int monsterId, bool canRun, int kind = kEncounterCorridor);

	/**
	 * Wizardry III: the last monster of the list, L'Kbreth, can be
	 * neither hit nor touched by spells
	 */
	bool isLastMonster(int group) const;

	/**
	 * CUTIL 32, first of a round: the fallen monsters are cleared away,
	 * the others heal and some wake up. Wins the fight if none is left.
	 */
	void clearFallen();

	/**
	 * What else happens before the orders: poison and healing work on the
	 * party, some wake up. Decides the fight if the party is finished.
	 */
	void prepareRound();

	Outcome outcome() const { return _outcome; }

	/**
	 * True if the monsters turned out to be friendly: the party is asked
	 * whether to fight or leave before anything else happens
	 */
	bool isFriendly() const { return _friendly; }

	/**
	 * The answer to friendly monsters. One time in twenty each member's
	 * alignment shifts: the good who fight turn evil, the evil who leave
	 * turn good. Leaving ends the fight.
	 */
	void answerFriendly(bool fight);
	int surprise() const { return _surprise; }
	const Group &group(int index) const { return _groups[index]; }

	/** Number of groups of monsters with anyone left */
	int enemyGroups() const;

	/** CUTIL 32: the picture of each group with anyone left */
	Common::Array<int> pictures() const;

	/**
	 * The list of monsters as it was at the start of the round. The
	 * original draws it only then (CUTIL 47), so those who fall or wake
	 * during a round still count until the next one.
	 */
	const Common::Array<ShownGroup> &shownGroups() const { return _shown; }

	// ---- the party's orders

	/** True if a member gets to give an order this round */
	bool canOrder(uint member) const;
	/** Only the first three stand close enough to fight */
	bool mayFight(uint member) const { return member < 3; }
	/** Priests, bishops from level 4, lords from level 9 */
	bool mayDispel(uint member) const;

	/** Clears all orders and rolls everyone's initiative */
	void startOrders();

	/**
	 * What the party list shows over a member's status from the first
	 * order to the end of the round (CUTIL 4 and 6); else empty
	 */
	const Common::String &orderText(uint member) const { return _orderText[member]; }
	void orderFight(uint member, int group);
	void orderDispel(uint member, int group);
	void orderParry(uint member);

	/**
	 * Orders a spell
	 * @param target  A member or a group, as the spell needs; else ignored
	 */
	void orderCast(uint member, int spell, int target);

	/**
	 * Orders the spell of an item of the member's pack. Whether it breaks
	 * is rolled now; it turns into its other item, not identified, when
	 * the round starts.
	 * @param target  A member or a group, as the spell needs; else ignored
	 */
	void orderUseItem(uint member, uint slot, const Item &item, int target);

	/**
	 * Tries to run. If it works the fight is over; if not, nobody in the
	 * party does anything this round.
	 */
	bool tryRun();

	/**
	 * Plays the round
	 * @param lines  Receives what is told of it, in order
	 */
	void runRound(MessageLines &lines);

	/**
	 * True while the round waits for the choice of a boon: HAMAN or
	 * MAHAMAN was cast. The three offered are boons().
	 */
	bool wishPending() const { return !_boons.empty(); }
	const Common::Array<int> &boons() const { return _boons; }

	/**
	 * Grants one of the boons offered, and plays the rest of the round
	 * @param which  0 to 2
	 * @param lines  Receives what is told of the rest of the round
	 */
	void chooseBoon(uint which, MessageLines &lines);

	/**
	 * After a victory or an escape: those who lost levels in the fight get
	 * the experience of their new level, and one point more
	 * @param lines  Receives "^ WAS DRAINED!" for each of them
	 */
	void fixDrained(const Inn &inn, Common::Array<Common::String> &lines);

	/**
	 * After a victory: shares the experience among those still standing
	 * @returns what each of them got
	 */
	int64 awardExperience();
};

} // End of namespace Wizardry

#endif
