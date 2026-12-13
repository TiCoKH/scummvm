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

#ifndef WIZARDRY_GAME_WERDNA_BATTLE_H
#define WIZARDRY_GAME_WERDNA_BATTLE_H

#include "common/array.h"
#include "wizardry/game/character.h"
#include "wizardry/game/items.h"
#include "wizardry/game/maze.h"
#include "wizardry/game/monsters.h"
#include "wizardry/game/party.h"
#include "wizardry/game/random.h"
#include "wizardry/game/spells.h"
#include "wizardry/game/werdna.h"
#include "wizardry/game/werdna_save.h"
#include "wizardry/data/message_data.h"

namespace Wizardry {

struct ScenarioData;

/**
 * A fight of Wizardry IV (COMBAT, CINIT, CUTIL, SWINGASW): Werdna and his
 * summoned monsters against a party of adventurers.
 *
 * As in the earlier games group 0 is a party of characters and groups 1
 * to 4 are monsters, but the sides are turned round: group 0 holds the
 * adventurers, run by the game, with Werdna in place 6; groups 1 to 4 hold
 * Werdna's monsters and, after the last of them, Werdna himself as a group
 * of one that the adventurers can reach. Only Werdna is given orders.
 *
 * Besides blows and spells, monsters breathe, call for help and run
 * away; adventurer priests dispel the undead and thieves steal from
 * Werdna, who may use the spells of his items.
 *
 * Some adventurers are special: Lord Hawkwind cannot be harmed but by a
 * dink and offers Werdna up after 25 rounds; the herald's dying call
 * brings another party; the Inquisition is announced.
 */
class WerdnaBattle {
public:
	enum {
		kGroupCount = 5,
		kMaxInGroup = 9,
		kWerdnaPlace = 6,     ///< Werdna's place in group 0
		kMaxAdventurers = 6
	};

	/** Character records of special adventurers */
	enum {
		kCharHerald = 473,
		kCharHeraldParty = 474,     ///< whom the herald's trumpet calls
		kCharInquisitionFirst = 493,
		kCharInquisitionLast = 498,
		kCharHawkwind = 499
	};

	/** Besides these, an action above 0 is a spell */
	enum Action {
		kParry = 0,
		kFight = -1,
		kRun = -2,
		kBreathe = -3,
		kCallHelp = -4,
		kDispel = -5,
		kSteal = -6,
		kHawkwindActs = -7,
		kNotChosen = -999
	};

	enum Surprise {
		kNoSurprise,
		kAdventurersSurprise,   ///< Werdna and his monsters do nothing in the first round
		kWerdnaSurprises        ///< the adventurers do nothing in the first round
	};

	enum Outcome {
		kUndecided,
		kVictory,
		kRanAway,
		kDefeat
	};

	struct Fighter {
		int16 target;
		int16 action;
		int16 initiative;   ///< step of the round, or below zero for nothing
		int16 hp;
		int16 acModifier;
		int16 level;
		int16 status;
		int16 silenced;     ///< rounds left unable to cast
	};

	struct Group {
		bool identified;
		int16 aliveCount;
		int16 startCount;
		int16 monsterId;    ///< -1: Werdna himself
		Fighter members[kMaxInGroup];
		Monster enemy;
	};

	/** What an adventurer's record holds besides the character */
	struct Adventurer {
		Character c;
		int16 picture;   ///< word 28, counted from 0
		int16 next;      ///< word 62: the next character of the party
		int16 number;    ///< the character record
	};

private:
	Party &_party;
	const MonsterList &_monsters;
	const ItemList &_items;
	const MessageData &_messages;
	MazeState &_maze;
	const WerdnaSaveGame &_game;   ///< globals 69, 70 and 2036[19]
	Dice &_dice;

	Common::Array<Adventurer> _adventurers;
	Group _groups[kGroupCount];   ///< group 0: the adventurers, and Werdna in place 6
	Group _shown[kGroupCount];    ///< the groups as drawn at the start of the round
	int _surprise = kNoSurprise;
	Outcome _outcome = kUndecided;
	bool _runFailed = false;
	bool _wandering = false;   ///< global 20: met roaming, not lying in wait
	Common::Array<Common::String> *_lines = nullptr;
	int _step = 11, _stepGroup = 0, _stepIndex = 0;   ///< where the round goes on
	Common::Array<int> _boons;   ///< offered by HAMAN or MAHAMAN; empty if none is asked for
	int _casterGroup = 0, _casterIndex = 0, _casterLevel = 0;
	int _itemSlot = -1;       ///< the item of Werdna's that is used this round
	int _itemBreaksTo = -1;   ///< and what it turns into, if it does
	int _hawkwindTurn = -1;   ///< Lord Hawkwind's rounds; below zero if he is not here
	bool _inquisition = false;

	Character &werdna() { return _party.member(0); }
	const Character &werdna() const { return _party.member(0); }
	Fighter &werdnaFighter() { return _groups[0].members[kWerdnaPlace]; }

	void say(const Common::String &line);
	Common::String format(uint message, const Common::String &name, const Common::String &verb = Common::String(),
		const Common::String &victim = Common::String(), int hits = 0, int damage = 0) const;
	Common::String monsterName(int group) const;
	/** The name after "AN" or "A" (message base or the one after it) */
	Common::String withArticle(uint base, const Common::String &name) const;
	int agilityBonus(const Character &c);
	int initiative(const Character &c);

	void setUpAdventurer(uint place);
	void loadMonsterGroups();
	void addWerdnaGroup(int group);
	void adventurersChoose();
	int adventurerTarget(int kind);
	void adventurerChooses(int index);
	void monstersChoose();
	bool mayAffect(int group, int target);
	int werdnaStrength() const;
	int adventurerStrength() const;

	void adventurerAttacks(int index);
	void werdnaAttacks();
	void monsterAttacks(int group, int index);

	// What a monster's blow may bring besides the damage (SWINGASW 12-14)
	void hitEffects(int group, int target);
	void touch(int group, int target, int effect, int save, int resistBit, uint word);
	void drainLevels(int group, int target);

	// The other actions (SWINGASW 20, 22-26, CASTASPE 35)
	void breathe(int group, int index);
	void callForHelp(int group, int index);
	void runAway(int group, int index);
	void dispel(int index);
	void steal(int index);

	// The adventurers' spells (CUTIL 29, 31-38)
	bool chance(int percent);
	bool tryPair(int index, int first, int second);
	bool trySpell(int index, int spell);
	int spellPerson(int spell);

	// The monsters' spells (CINIT 4, 8-10)
	int monsterSpell(int group);
	int pickMage(int group, int level);
	int pickPriest(int group, int level);
	bool werdnaNeedsHealing(int level);

	// Casting (CASTASPE)
	bool isWerdna(int group, int index) const { return group == 0 && index == kWerdnaPlace; }
	bool isHawkwind(int index) const {
		return index >= 0 && index < (int)_adventurers.size() && _adventurers[index].number == kCharHawkwind;
	}
	void hawkwindActs();
	bool validTarget(int group, int index) const;
	int aliveIn(int group) const;
	Common::String fighterName(int group, int index) const;
	Common::String about(uint other, uint werdnaMessage, int group, int index,
		const Common::String &what = Common::String(), int number = 0) const;
	/** A message with ^ for the one it is about and & for a word */
	Common::String aboutWord(uint other, uint werdnaMessage, int group, int index, uint word) const;
	int16 *poisonOf(int index);
	int hpMaxOf(int index) const;
	int levelOf(int index) const;
	void castSpell(int group, int index);
	void castMage(int spell, int targetGroup, int targetIndex);
	void castPriest(int spell, int targetGroup, int targetIndex);
	void redirect(int &group, int &index, bool keep) const;
	bool spellMisses(int group, int index);
	void spellKill(int group, int index);
	void spellDamage(int group, int index, int damage);
	void spellDamageDice(int group, int index, int count, int sides);
	void spellDamageGroup(int group, int count, int sides, int element);
	void statusAttack(int group, int index, int chance, uint word, int effect);
	void adjustAC(int group, int by, int first, int last);
	void heal(int group, int index, int count, int sides);
	void katino(int group);
	void badi(int group, int index);
	void deathSpell(bool lakanito, int targetGroup);
	void deathSpellGroup(int group, bool lakanito);
	void banish();
	void castWish(int spell);

	void continueRound();
	void endRound();
	/** CUTIL 50: the adventurers may learn the names of Werdna's groups */
	void identifyGroups();
	void mirrorWerdna();
	void updateGroups();
	void sortAdventurers();
	bool anyAdventurerStanding() const;
	void decide();

public:
	WerdnaBattle(Party &party, const MonsterList &monsters, const ItemList &items,
		const MessageData &messages, MazeState &maze, const WerdnaSaveGame &game, Dice &dice);

	/**
	 * The party of adventurers starting with a character: each record names
	 * the next one (word 62), six at most, until one comes again (CINIT 37).
	 * Those slain on this visit to the level come dead.
	 */
	static Common::Array<Adventurer> adventurerParty(const ScenarioData &scenario, int first,
		const Werdna::Fates &fates);

	/**
	 * CINIT 38 and 39: a party of characters drawn one by one from a table
	 * of the level, the first given, leaving out the slain and the unset
	 */
	static Common::Array<Adventurer> randomParty(const ScenarioData &scenario, const MazeLevel &level,
		int kind, int first, const Werdna::Fates &fates, Dice &dice);

	/**
	 * Sets up the fight (CINIT 30, 31, 35)
	 * @param wandering  Global 20: a patrol met them (RUNNER 58), not a
	 *                   square where they wait; running is then easier
	 */
	void begin(const Common::Array<Adventurer> &adventurers, bool wandering);

	int surprise() const { return _surprise; }
	Outcome outcome() const { return _outcome; }
	const Group &group(int index) const { return _groups[index]; }
	const Adventurer &adventurer(uint index) const { return _adventurers[index]; }
	uint adventurerCount() const { return _adventurers.size(); }
	const Fighter &adventurerFighter(uint index) const { return _groups[0].members[index]; }
	const Fighter &werdnaFighter() const { return _groups[0].members[kWerdnaPlace]; }

	/**
	 * The groups as CUTIL 49 and 50 drew them at the start of the round:
	 * the original leaves the lists alone until the next one
	 */
	const Group &shownGroup(int index) const { return _shown[index]; }

	/**
	 * The count and name of a group of monsters, and how many of them can
	 * act, as at the start of the round
	 */
	Common::String groupLine(int group, int &able) const;

	/**
	 * What the adventurers call themselves: the passwords of their records
	 * run together, a backslash starting a new line (CINIT 37)
	 */
	Common::String adventurersName() const;

	/** The word for what an adventurer is to do this round (CUTIL 4) */
	Common::String orderText(uint index) const;

	/** Adventurers who can still be fought, at the front of the party */
	uint standingAdventurers() const { return _groups[0].aliveCount; }

	/** True if Werdna gets to give an order this round: not once Hawkwind has bound him */
	bool werdnaMayAct() const;

	/**
	 * Before the orders (CINIT 19, 25, CUTIL 50): poison, Werdna's healing,
	 * waking up, silence wearing off and the adventurers learning names
	 */
	void prepareRound();

	/** Clears the orders and rolls Werdna's initiative */
	void startOrders();
	/** @param target  An adventurer, from 0 */
	void orderFight(int target);
	void orderParry();

	/** The spells Werdna knows that a name typed can mean */
	Common::Array<int> findSpells(const Common::String &typed) const;

	/**
	 * Orders a spell (CUTIL 8). Spells for one person are for Werdna
	 * himself; the others are aimed at the adventurers.
	 * @returns 0, or the message telling why it cannot be cast
	 */
	uint orderSpell(int spell);

	/**
	 * Werdna's items that hold a spell he can use in a fight, as places in
	 * his pack (CUTIL 22)
	 */
	Common::Array<uint> usableItems() const;

	/** Orders the spell of an item; it may break when used (CUTIL 19, 24) */
	void orderUseItem(uint slot);

	/**
	 * Tries to run (CUTIL 43). If it fails Werdna and his monsters do
	 * nothing this round. Adventurers that waited for him hold on to
	 * him six times in nine first.
	 */
	bool tryRun();

	/**
	 * The adventurers and the monsters choose, and the round is played
	 * (COMBAT 7). It stops when HAMAN or MAHAMAN offers boons.
	 */
	void runRound(Common::Array<Common::String> &lines);

	bool boonPending() const { return !_boons.empty(); }
	const Common::Array<int> &boons() const { return _boons; }

	/** Grants one of the boons offered (CASTASPE 10-16), and the round goes on */
	void chooseBoon(uint which, Common::Array<Common::String> &lines);

	/** The party is the Inquisition, whom no one expects (CINIT 35) */
	bool inquisition() const { return _inquisition; }

	/** Lord Hawkwind has offered Werdna up (CINIT 27) */
	bool sacrificed() const { return _hawkwindTurn >= 0 && _outcome == kDefeat; }

	/** The herald was among the defeated: his trumpet calls the next party (CINIT 27, 28) */
	bool heraldCalls() const;

	/** Werdna's hit points and his monsters, as the fight left them (CINIT 27) */
	void writeBack();
};

} // End of namespace Wizardry

#endif
