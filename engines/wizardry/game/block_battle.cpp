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

#include "wizardry/game/block_battle.h"
#include "common/algorithm.h"
#include "wizardry/game/block_walk.h"

namespace Wizardry {

enum {
	kMsgOrderDispel = 1029,
	kMsgOrderFight = 1031,
	kMsgOrderParry = 1032,
	kMsgOrderHide = 1039,
	kMsgOrderAmbush = 1041,
	kMsgHidden = 1043,       // while no order is given
	kMsgMisses = 1107,       // "^ ? % AND MISSES"
	kMsgHitsOnce = 1108,
	kMsgHitsTimes = 1109,
	kMsgKilled = 1110,       // "^ IS KILLED!"
	kMsgBeheaded = 1111,
	kMsgVerbs = 1150,
	kMsgCountName = 1300,    // "# ^"
	kMsgName = 1320,         // "^"
	kMsgArticle = 1330,      // "AN ^", then "A ^"
	kMsgVictimName = 1350,
	kMsgActorName = 1360,
	kMsgThe = 1380,          // "THE ^"
	kMsgPersonNames = 11000
};

enum {
	kMsgResists = 1118,      // "^ RESISTS THE SPELL"
	kMsgTakesDamage = 1120,
	kMsgIs = 1121,           // "^ IS &"
	kMsgIsNot = 1122,
	kMsgRestored = 1123,     // "# HIT POINTS ARE RESTORED TO ^"
	kMsgHealed = 1124,
	kMsgSpellFails = 1130,
	kMsgCured = 1131,
	kMsgNotCured = 1132,
	kMsgCannotSpeak = 1133,
	kMsgFizzles = 1134,
	kMsgAppears = 1125,       // "AND $ ^ APPEARS!", then the plural
	kMsgGatekeeperReturns = 1140,
	kMsgShieldVaporized = 1141,
	kMsgAdvance = 1050,       // "^ ADVANCE!", then "^ ADVANCES!"
	kMsgGodsDoNotHear = 1063,
	kMsgCasts = 1136,        // "^ CASTS A ?"
	kMsgIsDead = 1199,
	kMsgSilenced = 1270,
	kMsgSlept = 1271,
	kMsgSlain = 1272,
	kMsgCharmed = 1273,
	kMsgConsumed = 1274,
	kMsgSolidified = 1275,
	kMsgStunned = 1276,
	kMsgDisrupted = 1277,
	kMsgMagicDrained = 1278,
	kMsgEtherialized = 1279,
	kMsgParalyzed = 1280,
	kMsgStoned = 1281,
	kMsgFrightened = 1282,
	// The names in the spell lines: a party member or a proper name, else a monster
	kMsgResisterName = 1410,
	kMsgResisterArticle = 1420,
	kMsgAffectedArticle = 1430,
	kMsgAffectedName = 1440,
	kMsgHealedName = 1450,
	kMsgDamagedArticle = 1460,
	kMsgDamagedName = 1470,
	kMsgCuredName = 1480,
	kMsgCasterName = 1490,
	kMsgCasterArticle = 1500,
	kMsgBreatherArticle = 1510
};

enum {
	kMsgDrainedOne = 1100,
	kMsgDrainedLevels = 1101,   // '#' levels
	kMsgBlowIs = 1102,          // "^ IS &"
	kMsgStealFailed = 1192,
	kMsgStealsGold = 1193,
	kMsgStealsItem = 1194,
	kMsgDrained = 1195,         // "^ IS DRAINED $"
	kMsgArmorDestroyed = 1196,
	kMsgAttributes = 10020,
	kMsgPoisoned = 1103,
	kMsgBlowParalyzed = 1104,
	kMsgBlowStoned = 1105,
	kMsgBeheadedWord = 1106,
	kMsgNoHelp = 1112,
	kMsgHelpArrives = 1113,
	kMsgRunsAway = 1114,
	kMsgDispelFails = 1115,
	kMsgDispelsOne = 1116,
	kMsgDispelsMany = 1117,
	kMsgBreathes = 1135,
	kMsgHelperArticle = 1390,
	kMsgRunnerArticle = 1400
};

/** What SWINGASW 17 does to the one hit */
enum BlowKind {
	kBlowKindSleep,
	kBlowKindStone,
	kBlowKindPoison,
	kBlowKindParalyse,
	kBlowKindBehead
};

/** The breaths after the plain ones, with what comes besides (CASTASPE 24) */
enum {
	kBreathPoison = 3,
	kBreathSleep = 4,
	kBreathStone = 5,
	kBreathDeath = 6
};

/** The chances of monster record bytes 108 to 112 */
enum {
	kChanceCast,
	kChanceHelp,
	kChanceBreathe,
	kChanceRun,
	kChanceSteal
};

/** What CASTASPE 10 does to the one it gets */
enum StatusKind {
	kKindSleep,
	kKindSilence,
	kKindKill,
	kKindDisrupt,
	kKindParalyse,
	kKindStone,
	kKindDrain,
	kKindFrighten
};

enum {
	kMaxInitiative = 10
};

enum {
	kPersonFlag = 1 << 0,
	kProperName = 1 << 2,
	kGodsFavour = 1 << 1,      // MAHAMAN offers the great boons only
	kNamedAsMonster = 1 << 3,
	kPartyCopy = 1 << 1,
	kNeverFriendly = 1 << 0,   // in the element resistances
	kBlowSleep = 1 << 0,       // in the flags: what a blow does besides
	kBlowStone = 1 << 1,
	kBlowPoison = 1 << 2,
	kBlowParalyse = 1 << 3,
	kBlowBehead = 1 << 4,
	kBlowArmor = 1 << 5,
	kSteals = 1 << 6,
	kSleepable = 1 << 7,
	kSilenceable = 1 << 8,
	kDisruptable = 1 << 9,
	kMayRun = 1 << 10,
	kCallsHelp = 1 << 11,
	kReachesHidden = 1 << 12   // CINIT 2: may aim at a hidden member
};

enum {
	kElementFire = 1,
	kElementCold = 2,
	kElementLokara = 5,   // bit of those LOKARA does not take
	kElementMagic = 6,
	kClassUndead = 10,
	kClassEtherial = 11,
	kMaxResistBonus = 90,
	kMahamanLevel = 13,
	kFirstSummoned = 116,     // five for BAMORDI, then five for SOCORDI
	kSummonKinds = 5,
	kBoonCount = 7,
	kMalorLevel = 8       // MALOR there goes to the blocks from 9 on
};

/** @p text in place of @p mark */
static Common::String fillIn(const Common::String &message, char mark, const Common::String &text) {
	Common::String result;
	for (uint i = 0; i < message.size(); ++i) {
		if (message[i] == mark)
			result += text;
		else
			result += message[i];
	}
	return result;
}

BlockBattle::BlockBattle(Party &party, const MonsterList &monsters, const BlockSpells &spells,
		const MessageData &messages, Dice &dice) :
		_party(party), _monsters(monsters), _spells(spells), _messages(messages), _dice(dice) {
	memset(_groups, 0, sizeof(_groups));
	memset(_hidden, 0, sizeof(_hidden));
	memset(&_cast, 0, sizeof(_cast));
	memset(_drained, 0, sizeof(_drained));
	memset(_savedHpMax, 0, sizeof(_savedHpMax));
	memset(_itemSlot, -1, sizeof(_itemSlot));
	for (uint i = 0; i < Party::kMaxMembers; ++i)
		_itemBecomes[i] = -1;
	for (uint g = 0; g < kAllGroups; ++g) {
		_groups[g].monsterId = -1;
		_groups[g].copied = false;
	}
	for (uint i = 0; i < Party::kMaxMembers; ++i)
		_place[i] = i;
}

void BlockBattle::begin(int monsterId, int roomKind, BlockMazeState &maze) {
	_maze = &maze;
	_roomKind = roomKind;
	_mazeLevel = maze.level;
	_firstMonster = monsterId;
	_sorn = monsterId == kSorn;
	_abrielSummons = false;

	// CINIT 22: the party
	Group &party = _groups[kParty];
	party.identified = true;
	party.alive = party.start = _party.size();
	for (uint i = 0; i < _party.size(); ++i) {
		const Character &c = _party.member(i);
		Fighter &f = party.members[i];
		f.level = c.level;
		f.hp = c.hp;
		f.status = c.status;
	}

	// CINIT 19 and 20
	if (monsterId >= 0 && monsterId < (int)_monsters.size())
		addGroup(1, monsterId);

	uint taken = 0;
	for (uint g = 1; g < kGroups; ++g) {
		Group &group = _groups[g];
		if (group.monsterId < 0)
			continue;

		const Monster &m = monster(g);
		int count = rollDice(m.groupSize);
		if (_sorn && g > 1)
			count += rnd(2);
		count = CLIP<int>(MIN<int>(count, 4 + _mazeLevel), 1, kMaxMembers);

		group.alive = group.start = count;
		group.identified = maze.identify > 0;
		group.mageLevel = m.mageSpellLevel;
		group.priestLevel = m.priestSpellLevel;
		group.resistChance[0] = m.resistChance[0];
		group.resistChance[1] = m.resistChance[1];
		for (int i = 0; i < count; ++i) {
			Fighter &f = group.members[i];
			f.level = m.hitDice.count;
			f.hp = rollDice(m.hitDice);
		}
		if (m.personFlags & kPartyCopy)
			copyMember(g, taken);
	}

	// CINIT 16: one side may surprise the other, but not a levitating party
	_surprise = kNoSurprise;
	if (_groups[1].monsterId < 100) {
		if (rnd(100) > 80)
			_surprise = kPartySurprises;
		else if (rnd(100) > 80 && maze.levitate == 0)
			_surprise = kMonstersSurprise;
	}

	checkFriendly();
	showGroups();
}

void BlockBattle::answerFriendly(bool fight) {
	// CINIT 24
	for (uint i = 0; i < _party.size(); ++i) {
		Character &c = _party.member(i);
		if (rnd(100) >= 5)
			continue;
		if (fight && c.alignment == kAlignGood)
			c.alignment = kAlignEvil;
		else if (!fight && c.alignment == kAlignEvil)
			c.alignment = kAlignGood;
	}
	_friendly = false;
}

int BlockBattle::picture(uint g) const {
	return _groups[g].monsterId >= 0 ? monster(g).pictureId : -1;
}

int BlockBattle::monsterGroups() const {
	int count = 0;
	for (uint g = 1; g < kGroups; ++g)
		count += _groups[g].alive > 0;
	return count;
}

Common::String BlockBattle::groupLine(uint g, int &able) const {
	const Group &group = _groups[g];
	able = 0;
	for (int i = 0; i < group.alive; ++i)
		able += group.members[i].status < kStatusAsleep;

	const Common::String name = monsterName(g, group.alive);
	return fillIn(withArticle(kMsgCountName, name), '#', Common::String::format("%d", group.alive));
}

Common::String BlockBattle::alliesLine() const {
	const Group &allies = _groups[kAllies];
	if (allies.alive <= 0 || allies.monsterId < 0)
		return Common::String();
	Common::String line = fillIn("1) $ ^", '^', _messages.get(MonsterList::nameMessage(allies.monsterId, true,
		allies.alive > 1)));
	return fillIn(line, '$', Common::String::format("%d", allies.alive));
}

void BlockBattle::prepareRound() {
	for (uint i = 0; i < Party::kMaxMembers; ++i)
		_orderText[i].clear();

	// CUTIL 37: the dead dropped, the living regain hit points
	for (uint g = 1; g < kAllGroups; ++g) {
		Group &group = _groups[g];
		if (group.alive <= 0)
			continue;
		const int regeneration = monster(g).regeneration;
		int kept = 0;
		for (int i = 0; i < group.alive; ++i) {
			Fighter &f = group.members[kept];
			f = group.members[i];
			if (f.status >= kStatusDead)
				continue;

			// CUTIL 36: the longer the spell lies, the likelier it wears off
			if (f.status == kStatusAfraid)
				recover(f.status, 5 * f.level);
			else if (f.status == kStatusAsleep)
				recover(f.status, 8 * f.level);
			else if (f.status == kStatusParalysed)
				recover(f.status, 2 * f.level);
			else if (f.status == kStatusStoned)
				recover(f.status, f.level);
			f.hp += regeneration;
			++kept;
		}
		group.alive = kept;
	}
	compactGroups();
	partyUpkeep();
	groupUpkeep();

	if (monsterGroups() == 0 && _outcome == kUndecided)
		_outcome = kVictory;

	// CUTIL 44: the marching order back, then the fallen to the rear
	const uint size = _party.size();
	for (uint i = 0; i + 1 < size; ++i) {
		for (uint j = i + 1; j < size; ++j) {
			if (_place[j] == i)
				swapMembers(i, j);
		}
	}
	for (uint i = 0; i + 1 < size; ++i) {
		for (uint j = i + 1; j < size; ++j) {
			if (_party.member(i).status > _party.member(j).status)
				swapMembers(i, j);
		}
	}

	_partyStrength = 0;
	_groups[kParty].alive = 0;
	bool standing = false;
	for (uint i = 0; i < size; ++i) {
		const Character &c = _party.member(i);
		if (c.status == kStatusOk)
			_partyStrength += c.level;
		if (c.status < kStatusDead)
			++_groups[kParty].alive;
		standing |= c.status <= kStatusAsleep;

		// A look at the monsters may tell what they are
		if (rnd(99) < c.attributes[kIQ] + c.attributes[kPiety] + c.level)
			_groups[rnd(4) + 1].identified = true;
	}
	if (!standing)
		_outcome = kDefeat;

	// CUTIL 43
	_monsterStrength = 0;
	for (uint g = 1; g < kGroups; ++g) {
		int able = 0;
		if (_groups[g].alive > 0) {
			groupLine(g, able);
			_monsterStrength += able * monster(g).hitDice.count;
		}
	}
	showGroups();
}

void BlockBattle::advanceGroups(Common::Array<Common::String> &lines) {
	// The groups' strength: hit points of those fit to fight, less for
	// the spells left to them
	int strength[kGroups] = {};
	for (uint g = 1; g < kGroups; ++g) {
		const Group &group = _groups[g];
		for (int i = 0; i < group.alive; ++i) {
			if (group.members[i].status == kStatusOk)
				strength[g] += group.members[i].hp - 5 * (group.mageLevel + group.priestLevel);
		}
		strength[g] = CLIP(strength[g], 1, 1000);
	}

	for (uint g = kGroups - 1; g >= 2; --g) {
		if (_groups[g].alive <= 0)
			continue;
		// Both chances are rolled, as Pascal does
		const bool stronger = rnd(100) <= 30 * strength[g] / strength[g - 1];
		const bool chance = rnd(8) < (int)g;
		if (!stronger && !chance)
			continue;

		const Group &group = _groups[g];
		Common::String name = monsterName(g, group.alive);
		if (!(monster(g).personFlags & kProperName))
			name = fillIn(_messages.get(kMsgThe), '^', name);
		lines.push_back(fillIn(_messages.get(group.alive > 1 ? kMsgAdvance : kMsgAdvance + 1), '^', name));
		SWAP(_groups[g], _groups[g - 1]);
		SWAP(strength[g], strength[g - 1]);
	}
}

void BlockBattle::clearOrderTexts() {
	for (uint i = 0; i < _party.size(); ++i) {
		if (_party.member(i).status != kStatusOk)
			_orderText[i].clear();
		else
			_orderText[i] = isHidden(i) ? _messages.get(kMsgHidden) : kNoOrderYet;
	}
}

void BlockBattle::startOrders() {
	clearOrderTexts();
	for (uint i = 0; i < _party.size(); ++i) {
		const Character &c = _party.member(i);
		Fighter &f = _groups[kParty].members[i];
		f.action = kParry;
		f.target = 0;
		f.initiative = -1;
		_itemSlot[i] = -1;
		_itemBecomes[i] = -1;
		if (!canOrder(i))
			continue;

		f.action = kNoAction;
		int initiative = rnd(10);
		const int agility = c.attributes[kAgility];
		if (agility > 13)
			initiative -= agility - 13;
		else if (agility < 8 && _firstMonster != kPartyCopies)
			initiative += 4 - agility / 2;
		if (f.extraSwings > 0)
			initiative -= 2;
		f.initiative = CLIP<int>(initiative, 1, kMaxInitiative);
	}
}

bool BlockBattle::canOrder(uint member) const {
	return member < _party.size() && _party.member(member).status <= kStatusAfraid &&
		_surprise != kMonstersSurprise;
}

bool BlockBattle::mayFight(uint member) const {
	return (member < 3 || _party.member(member).weaponRange > 0) && !isHidden(member);
}

bool BlockBattle::mayDispel(uint member) const {
	const Character &c = _party.member(member);
	return c.classType == kClassPriest || (c.classType == kClassLord && c.level > 8) ||
		(c.classType == kClassBishop && c.level > 3);
}

bool BlockBattle::mayHide(uint member) const {
	const int classType = _party.member(member).classType;
	return classType == kClassThief || classType == kClassNinja;
}

bool BlockBattle::mayCast(uint member) {
	if (_surprise != kNoSurprise)
		return false;
	return !(_groups[kParty].members[member].disrupted > 0 && rnd(100) > 25);
}

int BlockBattle::reachableGroups(uint member) const {
	int most = CLIP<int>(1 + (member < 3) + _party.member(member).weaponRange, 2, 4);
	while (most > 2 && _groups[most].alive <= 0)
		--most;
	if (_groups[2].alive <= 0)
		most = 1;
	return most;
}

int BlockBattle::spellGroups() const {
	int most = 4;
	while (most > 2 && _groups[most].alive <= 0)
		--most;
	if (_groups[2].alive <= 0)
		most = 1;
	return most;
}

BlockBattle::SpellCheck BlockBattle::checkSpell(uint member, int spell) const {
	const Character &c = _party.member(member);
	if (spell == BlockSpells::kNone || !c.knowsSpellWizardry5(spell))
		return kUnknownSpell;
	const int level = _spells.level(spell);
	if (level < 1 || level > 7)
		return kUnknownSpell;
	const int16 slots = BlockSpells::isMage(spell) ? c.mageSlots[level - 1] : c.priestSlots[level - 1];
	return slots > 0 ? kCastable : kExhausted;
}

void BlockBattle::orderFight(uint member, int g) {
	Fighter &f = _groups[kParty].members[member];
	f.action = kFight;
	f.target = g;
	_orderText[member] = _messages.get(isHidden(member) ? kMsgOrderAmbush : kMsgOrderFight);
}

void BlockBattle::orderParry(uint member) {
	_groups[kParty].members[member].action = kParry;
	_orderText[member] = _messages.get(kMsgOrderParry);
}

void BlockBattle::orderHide(uint member) {
	_groups[kParty].members[member].action = kHide;
	_orderText[member] = _messages.get(kMsgOrderHide);
}

void BlockBattle::orderSpell(uint member, int spell, int target) {
	Fighter &f = _groups[kParty].members[member];
	f.action = spell;
	f.target = target;
	_orderText[member] = BlockSpells::name(_messages, spell);
}

void BlockBattle::orderDispel(uint member, int g) {
	Fighter &f = _groups[kParty].members[member];
	f.action = kDispel;
	f.target = g;
	_orderText[member] = _messages.get(kMsgOrderDispel);
}

void BlockBattle::orderItem(uint member, uint slot, const Item &item, int target) {
	orderSpell(member, item.spellPower, target);
	_itemSlot[member] = slot;
	_itemBecomes[member] = (rnd(100) < item.changeChance) ? item.changeTo : -1;
}

void BlockBattle::spendSpells() {
	for (uint i = 0; i < _party.size(); ++i) {
		if (_itemSlot[i] >= 0) {
			// An item spends nothing; it may break, and is not known then
			ItemSlot &slot = _party.member(i).items[_itemSlot[i]];
			if (_itemBecomes[i] >= 0) {
				slot.id = _itemBecomes[i];
				slot.identified = false;
			}
			continue;
		}
		const int spell = _groups[kParty].members[i].action;
		if (spell <= 0 || checkSpell(i, spell) != kCastable)
			continue;
		Character &c = _party.member(i);
		const int level = _spells.level(spell);
		if (BlockSpells::isMage(spell))
			--c.mageSlots[level - 1];
		else
			--c.priestSlots[level - 1];
		// These two are only ever cast once
		if (spell == BlockSpells::kLoktofeit || spell == BlockSpells::kIhalon)
			c.forgetSpellWizardry5(spell);
	}
}

void BlockBattle::endOrders() {
	for (uint i = 0; i < _party.size(); ++i) {
		Fighter &f = _groups[kParty].members[i];
		if (f.action == kParry && rnd(3) == 2)
			_hidden[i] = 0;

		if (f.action == kHide) {
			const int level = _party.member(i).level;
			f.action = kParry;
			if (!(_hidden[i] == -1 && rnd(100) > level * 2) && rnd(level + 2) > 1)
				_hidden[i] = 1;
		}
	}
}

bool BlockBattle::tryRun() {
	clearOrderTexts();

	int chance = 80;
	const int size = _party.size();
	if (size < 4)
		chance += 20 - 5 * size;
	if (_monsterStrength > 0 && _partyStrength > _monsterStrength)
		chance += 5 * (_partyStrength / _monsterStrength);
	chance -= 2 * _mazeLevel;

	if (rnd(100) > chance) {
		// CUTIL 29: the party loses the round
		for (uint i = 0; i < _party.size(); ++i)
			_groups[kParty].members[i].initiative = -1;
		return false;
	}

	for (uint g = 1; g < kGroups; ++g)
		_groups[g].alive = _groups[g].start = 0;
	_outcome = kRanAway;
	return true;
}

bool BlockBattle::runRound(Common::Array<Common::String> &lines) {
	monsterChoices();
	allyChoices();
	_roundStep = 1;
	_roundGroup = 0;
	_roundMember = 0;
	return continueRound(lines);
}

bool BlockBattle::continueRound(Common::Array<Common::String> &lines) {
	// COMBAT 6: by initiative, the party first
	for (; _roundStep <= kMaxInitiative; ++_roundStep, _roundGroup = 0) {
		for (; _roundGroup < kAllGroups; ++_roundGroup, _roundMember = 0) {
			const uint g = _roundGroup;
			for (; _roundMember < ((g == kParty) ? (int)_party.size() : _groups[g].alive); ++_roundMember) {
				const int m = _roundMember;
				const Fighter &f = _groups[g].members[m];
				const int status = (g == kParty) ? _party.member(m).status : f.status;
				if (f.initiative != _roundStep)
					continue;
				if (status != kStatusOk && !(status == kStatusAfraid && rnd(8) != 3))
					continue;
				if (f.action == kFight) {
					if (g == kParty)
						partySwing(m, lines);
					else if (g == kAllies)
						swingAtGroup(g, m, f.target, lines);
					else
						monsterSwing(g, m, lines);
				} else if (g != kParty && g != kAllies && f.action == kSteal) {
					monsterSwing(g, m, lines);
				} else if (f.action == kDispel && g == kParty) {
					dispel(m, lines);
				} else if (g != kParty && f.action == kRun) {
					runAway(g, m, lines);
				} else if (g != kParty && g != kAllies && f.action == kNoAction) {
					breathe(g, m, lines);
				} else if (g != kParty && f.action == kCallHelp) {
					callHelp(g, lines);
				} else if (f.action > 0) {
					castSpell(g, m, lines);
					if (_outcome == kTeleported || _outcome == kRecalled) {
						_surprise = kNoSurprise;
						return true;
					}
					if (_boonPending) {
						++_roundMember;
						return false;
					}
				}
			}
		}
	}

	_surprise = kNoSurprise;
	return true;
}

void BlockBattle::chooseBoon(uint index) {
	// CASTASPE 23
	if (!_boonPending || index >= _boons.size())
		return;
	_boonPending = false;

	switch (_boons[index]) {
	case 0:
		// Health, and life again
		for (uint i = 0; i < _party.size(); ++i) {
			Character &c = _party.member(i);
			if (c.status == kStatusLost)
				continue;
			c.hp = c.hpMax;
			c.status = kStatusOk;
			c.poison = 0;
		}
		break;
	case 1:
		for (uint i = 0; i < _party.size(); ++i)
			_party.member(i).resistChance[0] = _party.member(i).resistChance[1] = 100;
		break;
	case 2:
		// The monsters lose their defences against magic
		for (uint g = 1; g < kGroups; ++g) {
			Group &group = _groups[g];
			group.resistBonus = 0;
			group.resistChance[0] = group.resistChance[1] = 0;
			for (int i = 0; i < group.alive; ++i)
				group.members[i].level = 1;
		}
		_groups[kParty].antiMagic = 0;
		_maze->timers[0] = _maze->timers[1] = 0;
		break;
	case 3:
		// Gone, and worth nothing
		for (uint g = 1; g < kGroups; ++g) {
			Group &group = _groups[g];
			for (int i = 0; i < group.alive; ++i) {
				--group.start;
				group.members[i].status = kStatusDead;
				group.members[i].hp = 0;
			}
		}
		break;
	case 4:
		_maze->protect = 10;
		_maze->protectTime = 2500;
		break;
	case 5:
		for (uint i = 0; i < _party.size(); ++i) {
			Character &c = _party.member(i);
			for (uint l = 0; l < 7; ++l)
				c.mageSlots[l] = c.priestSlots[l] = 9;
		}
		break;
	case 6: {
		// The levels drained in this fight come back, but not the one
		// MAHAMAN took
		const uint caster = _cast.member;
		Character &c = _party.member(caster);
		if (_savedHpMax[caster] == 0)
			_savedHpMax[caster] = c.hpMax;
		++c.level;
		for (uint i = 0; i < _party.size(); ++i) {
			Character &member = _party.member(i);
			if (!_drained[i] || member.level <= 0)
				continue;
			_drained[i] = false;
			if (_savedHpMax[i] > 0)
				member.hpMax = _savedHpMax[i];
			member.level = member.maxLevel;
			_groups[kParty].members[i].level = member.level;
		}
		--c.level;
		_groups[kParty].members[caster].level = c.level;
		_drained[caster] = true;
		break;
	}
	default:
		break;
	}
}

void BlockBattle::teleportPlace(uint &block, int &x, int &y) const {
	block = _teleportBlock;
	x = _teleportX;
	y = _teleportY;
}

int64 BlockBattle::awardExperience() {
	// CINIT 15: who was afraid or asleep is so no longer
	for (uint i = 0; i < _party.size(); ++i) {
		Character &c = _party.member(i);
		if (c.status < kStatusParalysed)
			c.status = kStatusOk;
	}

	int64 total = 0;
	for (uint g = 1; g < kGroups; ++g) {
		if (_groups[g].monsterId >= 0 && _groups[g].start > 0)
			total += _groups[g].start * monster(g).experience();
	}

	int survivors = 0;
	for (uint i = 0; i < _party.size(); ++i)
		survivors += _party.member(i).status < kStatusParalysed;
	if (!survivors)
		return 0;

	const int64 each = total / survivors;
	for (uint i = 0; i < _party.size(); ++i) {
		Character &c = _party.member(i);
		if (c.status < kStatusParalysed)
			c.experience = MIN<int64>(c.experience + each, 999999999999LL);
	}
	return each;
}

Common::Array<uint> BlockBattle::peopleBeaten() const {
	Common::Array<uint> people;
	for (uint g = 1; g < kGroups; ++g) {
		if (_groups[g].monsterId < 0 || _groups[g].start <= 0)
			continue;
		const Monster &m = monster(g);
		if ((m.personFlags & 1) && m.person >= 0)
			people.push_back(m.person);
	}
	return people;
}

int BlockBattle::rewardTable(int &goldFactor) const {
	goldFactor = 1;
	if (_firstMonster < 0 || _firstMonster >= (int)_monsters.size())
		return -1;
	const Monster &m = _monsters[_firstMonster];
	int kind = _roomKind;
	if (_firstMonster == kPartyCopies && _maze) {
		// A lair if just one of level 8's flags 20 to 22 is set
		const uint16 *flags = _maze->flags[BlockMaze::kLevels - 1];
		int set = 0;
		for (uint f = 20; f <= 22; ++f)
			set += (flags[f / 16] >> (f % 16)) & 1;
		kind = set == 1 ? kGuardedRoom : kRoom;
	}
	if (kind == kWandering)
		return m.rewardWandering;
	goldFactor = 2;
	return kind == kRoom ? m.rewardWandering : m.rewardLair;
}

void BlockBattle::wipeOut(Party &party, const BlockMaze &level, const BlockMazeState &maze, int deepestLevel,
		Dice &dice) {
	uint block = 0;
	int bx = 0, by = 0;
	level.findBlock(maze.x, maze.y, block, bx, by);

	for (uint i = 0; i < party.size(); ++i) {
		Character &c = party.member(i);
		if (c.status < kStatusDead) {
			c.hp = 0;
			c.status = kStatusDead;
			++c.deaths;
		}
		c.inMaze = false;
		c.gold = dice.roll((c.gold % 10000) / 2 + 1);
		dropItems(c, dice);

		if ((int)dice.roll(200) < maze.level) {
			c.status = kStatusLost;
			continue;
		}

		if (maze.level < deepestLevel && (int)dice.roll(30) > maze.level) {
			c.lostPosition = bx | (by << 3) | (block << 6);
			c.lostLevel = maze.level;
			continue;
		}

		// Carried off somewhere deeper
		int where = maze.level;
		while (dice.roll(100) < 30)
			++where;
		where = MIN(where, deepestLevel);
		const int x = dice.roll(7) + 1;
		const int y = dice.roll(7) + 1;
		int toBlock = dice.roll(16);
		if (where == deepestLevel)
			toBlock = dice.roll(7) + 9;
		c.lostPosition = x | (y << 3) | (toBlock << 6);
		c.lostLevel = where;
	}

	while (party.size())
		party.remove(party.size() - 1);
}

void BlockBattle::dropItems(Character &c, Dice &dice) {
	enum {
		kAlwaysLost1 = 130,
		kAlwaysLost2 = 131
	};

	// What is not equipped is lost against luck; then the rest close up
	int kept = 0;
	for (int i = 0; i < c.itemCount; ++i) {
		const ItemSlot &slot = c.items[i];
		const bool lost = !slot.equipped && ((int)dice.roll(30) > c.attributes[kLuck] ||
			slot.id == kAlwaysLost1 || slot.id == kAlwaysLost2);
		if (!lost && slot.id > 0)
			c.items[kept++] = slot;
	}
	for (int i = kept; i < c.itemCount; ++i)
		c.items[i] = ItemSlot();
	c.itemCount = kept;
}

int BlockBattle::rnd(int count) {
	return count > 0 ? (int)_dice.roll(count) : 0;
}

int BlockBattle::rollDice(const Dice3 &dice) {
	// CINIT 21
	int total = dice.bonus;
	for (int i = 0; i < dice.count; ++i)
		total += rnd(dice.sides) + 1;
	return total;
}

const Monster &BlockBattle::monster(uint g) const {
	return _groups[g].copied ? _groups[g].record : _monsters[_groups[g].monsterId];
}

void BlockBattle::copyMember(uint g, uint &taken) {
	// Picture and class of the record by the member's class
	static const int16 kPictures[8] = { 48, 11, 12, 9, 12, 29, 48, 39 };
	static const int16 kClassOf[8] = { 0, 1, 2, 3, 2, 0, 0, 4 };

	// The original looks for ever once the party is used up
	if (taken == (1u << _party.size()) - 1)
		return;
	int member;
	do
		member = rnd(_party.size());
	while (taken & (1 << member));
	taken |= 1 << member;

	Group &group = _groups[g];
	const Character &c = _party.member(member);
	const int type = CLIP<int>(c.classType, 0, 7);
	Monster copy = _monsters[group.monsterId];
	copy.person = member;
	copy.pictureId = kPictures[type];
	copy.monsterClass = kClassOf[type];

	int mage = 0, priest = 0, cast = 0;
	switch (c.classType) {
	case kClassMage:
		mage = (c.level - 1) / 2 + 1;
		cast = 100;
		break;
	case kClassPriest:
		priest = (c.level - 1) / 2 + 1;
		cast = 100;
		break;
	case kClassBishop:
		mage = (c.level - 1) / 4 + 1;
		priest = c.level / 4;
		cast = 100;
		break;
	case kClassSamurai:
		mage = (c.level - 1) / 3;
		cast = 80;
		break;
	case kClassLord:
		priest = (c.level - 1) / 2;
		cast = 80;
		break;
	default:
		break;
	}
	copy.mageSpellLevel = MIN(mage, 7);
	copy.priestSpellLevel = MIN(priest, 7);
	copy.actionChances[0] = cast;

	// Hit dice that always come to the member's most hit points
	copy.hitDice.count = c.level;
	copy.hitDice.sides = 1;
	copy.hitDice.bonus = c.hpMax - c.level;
	copy.armorClass = c.armorClass;
	copy.attackCount = MIN<int>(c.swingCount, 9);
	for (int i = 0; i < copy.attackCount && i < Monster::kAttackSlots; ++i)
		copy.attackDamage[i] = c.damage;
	copy.regeneration = c.healPoints;
	if (c.weaponRange > 0)
		copy.flags |= kReachesHidden;
	if (c.criticalHits)
		copy.flags |= kBlowBehead;
	copy.resistChance[0] = c.resistChance[0];
	copy.resistChance[1] = c.resistChance[1];

	group.record = copy;
	group.copied = true;
	group.mageLevel = copy.mageSpellLevel;
	group.priestLevel = copy.priestSpellLevel;
	group.resistChance[0] = copy.resistChance[0];
	group.resistChance[1] = copy.resistChance[1];
	for (int i = 0; i < group.start; ++i) {
		group.members[i].hp = c.hpMax;
		group.members[i].level = c.level;
	}
}

void BlockBattle::addGroup(uint g, int monsterId) {
	// CINIT 20: the groups after the second come along with the second's partners
	_groups[g].monsterId = monsterId;
	const Monster &m = (g > 2) ? monster(2) : _monsters[monsterId];
	const int most = MIN(4, _mazeLevel + (_roomKind == kGuardedRoom));
	if ((int)g >= most || rnd(100) >= m.partnerChance)
		return;

	uint i = 0;
	do {
		if (m.partners[i] > 0)
			++i;
	} while (!(rnd(5) < 3 || i == Monster::kPartners));

	if (i > 0 && m.partners[i - 1] < (int)_monsters.size())
		addGroup(g + 1, m.partners[i - 1]);
}

void BlockBattle::checkFriendly() {
	// CINIT 23: only a party with someone good or evil meets friendly monsters
	_friendly = false;
	if (_groups[1].monsterId < 0 || (monster(1).elementResist & kNeverFriendly))
		return;

	bool good = false, evil = false;
	for (uint i = 0; i < _party.size(); ++i) {
		good |= _party.member(i).alignment == kAlignGood;
		evil |= _party.member(i).alignment == kAlignEvil;
	}
	if (!good && !evil)
		return;

	static const int chances[] = { 10, 10, 15, 5, 5 };
	const int monsterClass = monster(1).monsterClass;
	const bool listed = monsterClass >= 0 && monsterClass < (int)ARRAYSIZE(chances);
	const int chance = listed ? chances[monsterClass] : 25;
	if (rnd(100) > chance)
		return;

	_friendly = true;
	_groups[1].identified = true;
	_surprise = kNoSurprise;
}

int BlockBattle::pickTarget(int front) {
	// CINIT 3: one of the first few still alive
	front = MIN<int>(front, _party.size());
	if (front <= 1)
		return 0;
	int last = front - 1;
	while (last > 0 && _party.member(last).status >= kStatusDead)
		--last;
	return rnd(last + 1);
}

bool BlockBattle::canReach(int &target, int front) {
	// CINIT 5: one who hides may be seen, else another is picked
	if (_hidden[target] == 1 && rnd(10) == 2)
		_hidden[target] = -1;
	if (_hidden[target] == 1) {
		target = pickTarget(front);
		if (_hidden[target] == 1)
			return false;
	}
	return true;
}

bool BlockBattle::notProtected(int target, uint g) const {
	// CINIT 4: protection against a kind of monster halves its chances to act
	const int monsterClass = monster(g).monsterClass;
	const bool protectedFrom = monsterClass >= 0 && monsterClass < 16 &&
		(_party.member(target).protectVs & (1 << monsterClass));
	return !protectedFrom || _dice.roll(100) < 50;
}

void BlockBattle::monsterChoices() {
	// CINIT 2
	for (uint g = 1; g < kGroups; ++g) {
		Group &group = _groups[g];
		for (int m = 0; m < group.alive; ++m) {
			Fighter &f = group.members[m];
			if (f.status >= kStatusAsleep || _surprise == kPartySurprises) {
				f.initiative = -1;
				continue;
			}

			int initiative = rnd(8) + 2;
			if (group.monsterId == kPartyCopies)
				initiative -= rnd(3);
			f.initiative = MAX(initiative, 1);

			int target = pickTarget(_party.size());
			f.target = target;
			f.action = kParry;

			int action = kParry;
			if (notProtected(target, g)) {
				// CINIT 12: the frightened may run
				if (f.status == kStatusAfraid)
					maybeRun(g, m, _partyStrength, _monsterStrength, 50, action);

				// CINIT 7: a spell, perhaps, but not when surprised
				if (action == kParry && _surprise == kNoSurprise) {
					action = monsterSpell(g, m);
					if (action > 0)
						f.initiative += rnd(3);
				}
				if (action > 0 && _hidden[target] == 1 && !(canReach(target, m) && notProtected(target, g)))
					action = kParry;
				f.target = target;

				// CINIT 13, 11 and 12: breath, help, or running
				if (action == kParry && monster(g).breathType > 0 && mayAct(g, m, kChanceBreathe))
					action = kNoAction;
				if (action == kParry && (monster(g).flags & kCallsHelp) && mayAct(g, m, kChanceHelp) &&
						group.alive < 8)
					action = kCallHelp;
				if (action == kParry)
					maybeRun(g, m, _partyStrength, 2 * _monsterStrength, 20, action);

				// With nothing else, those in front fight; of the others, some
				if (action != kParry) {
					// Done
				} else if (m <= 4 - (int)g || 60 - 10 * (int)g <= rnd(100)) {
					if (_hidden[target] == -1 || (monster(g).flags & kReachesHidden)) {
						action = kFight;
					} else {
						target = pickTarget(3);
						const bool reached = canReach(target, 3);
						if (notProtected(target, g) && reached) {
							// CINIT 14
							if ((monster(g).flags & kSteals) && mayAct(g, m, 4))
								action = kSteal;
							else
								action = kFight;
						}
					}
					f.target = target;
				} else {
					f.initiative = -1;
				}
			}

			f.action = action;
			f.initiative = MIN<int16>(f.initiative, 9);
		}
	}
}

void BlockBattle::allyChoices() {
	// CINIT 2: the summoned fight the monsters, a group further back now
	// and then
	Group &allies = _groups[kAllies];
	for (int m = 0; m < allies.alive; ++m) {
		Fighter &f = allies.members[m];
		if (f.status >= kStatusAsleep || _surprise != kNoSurprise) {
			f.initiative = -1;
			continue;
		}
		f.initiative = rnd(8) + 2;
		int target = 1;
		while (target < 4 && rnd(3) == 2) {
			if (_groups[target + 1].alive > 0)
				++target;
		}
		f.target = target;
		f.action = kParry;

		int action = kParry;
		if (f.status == kStatusAfraid)
			maybeRun(kAllies, m, _monsterStrength, _partyStrength / 2, 75, action);
		if (action == kParry && allies.monsterId == kGatekeeper && _sorn && !_abrielSummons)
			action = BlockSpells::kAbriel;
		if (action == kParry)
			action = monsterSpell(kAllies, m);
		if (action == kParry && (monster(kAllies).flags & kCallsHelp) && mayAct(kAllies, m, kChanceHelp) &&
				allies.alive < 8)
			action = kCallHelp;
		if (action == kParry)
			maybeRun(kAllies, m, _monsterStrength, _partyStrength + f.level, 25, action);
		if (action == kParry)
			action = kFight;
		f.action = action;
	}
}

bool BlockBattle::mayAct(uint g, uint m, uint which) {
	// CINIT 6
	if (_groups[g].members[m].disrupted > 0 && rnd(100) > 20)
		return false;
	return rnd(100) < monster(g).actionChances[which];
}

void BlockBattle::maybeRun(uint g, uint m, int stronger, int weaker, int chance, int &action) {
	// CINIT 12: by chance, or from a side much stronger
	if (!(monster(g).flags & kMayRun))
		return;
	if (mayAct(g, m, kChanceRun))
		action = kRun;
	else if (stronger > weaker + rnd(weaker + 1) && rnd(100) < chance)
		action = kRun;
}

int BlockBattle::monsterSpell(uint g, uint m) {
	// CINIT 7: mage spells first, unless the priest's are stronger
	if (!mayAct(g, m, kChanceCast))
		return BlockSpells::kNone;

	Group &group = _groups[g];
	int spell = BlockSpells::kNone;
	if (group.mageLevel > 0 && (group.priestLevel <= group.mageLevel || rnd(2) == 1))
		spell = mageSpell(g, m);
	if (spell == BlockSpells::kNone && group.priestLevel > 0)
		spell = priestSpell(g, m);
	return spell;
}

int BlockBattle::mageSpell(uint g, uint m) {
	// CINIT 9
	Group &group = _groups[g];
	int level = group.mageLevel;
	while (level > 1 && rnd(100) > 75)
		--level;

	const bool first = rnd(100) > 33;
	const bool second = rnd(100) > 33;
	const bool antiMagic = group.antiMagic > rnd(group.members[m].level + 1) ||
		_groups[kParty].resistBonus > 25;
	const bool rare = rnd(5) == 3;
	lowerSpellLevel(g, group.mageLevel);

	switch (level) {
	case 1:
		return first ? BlockSpells::kHalito : (second ? BlockSpells::kKatino : BlockSpells::kMogref);
	case 2:
		return first ? BlockSpells::kMelito : (second ? BlockSpells::kMorlis : BlockSpells::kBolatu);
	case 3:
		return first ? BlockSpells::kMahalito : (second ? BlockSpells::kCortu : BlockSpells::kKantios);
	case 4:
		return first ? BlockSpells::kLahalito : (second ? BlockSpells::kTzalik : BlockSpells::kMahalito);
	case 5:
		if (first)
			return antiMagic ? BlockSpells::kPalios : BlockSpells::kMadalto;
		return second ? BlockSpells::kBacortu : BlockSpells::kVaskyre;
	case 6:
		if (first)
			return antiMagic ? BlockSpells::kPalios : BlockSpells::kLadalto;
		if (second)
			return rare ? BlockSpells::kZilwan : BlockSpells::kVaskyre;
		return BlockSpells::kMamogref;
	case 7:
		return first ? BlockSpells::kTiltowait : (second ? BlockSpells::kLadalto : BlockSpells::kMawxiwtz);
	default:
		return BlockSpells::kNone;
	}
}

int BlockBattle::priestSpell(uint g, uint m) {
	// CINIT 10
	Group &group = _groups[g];
	int level = group.priestLevel;
	while (level > 1 && rnd(100) > 85)
		--level;

	const bool first = rnd(100) > 33;
	const bool second = rnd(100) > 33;
	const bool rare = rnd(5) == 3;
	lowerSpellLevel(g, group.priestLevel);

	switch (level) {
	case 1:
		return first ? BlockSpells::kBadios : (second ? BlockSpells::kKalki : BlockSpells::kPorfic);
	case 2:
		return first ? BlockSpells::kMontino : (second ? BlockSpells::kBadios : BlockSpells::kKatu);
	case 3:
		return first ? BlockSpells::kHakanido : (second ? BlockSpells::kBamatu : BlockSpells::kMontino);
	case 4:
		return first ? BlockSpells::kBadial : (second ? BlockSpells::kBariko : BlockSpells::kHakanido);
	case 5:
		if (first)
			return BlockSpells::kBadi;
		if (second)
			return rare ? BlockSpells::kMogato : BlockSpells::kBariko;
		return BlockSpells::kBadi;
	case 6:
		return first ? BlockSpells::kLabadi : BlockSpells::kKakamen;
	case 7:
		return first ? BlockSpells::kLabadi : BlockSpells::kMabariko;
	case 8:
		return first ? BlockSpells::kMabariko : BlockSpells::kBakadi;
	default:
		return BlockSpells::kNone;
	}
}

void BlockBattle::lowerSpellLevel(uint g, int &spellLevel) {
	// CINIT 8: the more there are, the longer their spells last
	if (rnd(_groups[g].alive + 2) == 1)
		--spellLevel;
}

void BlockBattle::swapMembers(uint a, uint b) {
	Common::Array<uint> order;
	for (uint i = 0; i < _party.size(); ++i)
		order.push_back(i == a ? b : (i == b ? a : i));
	_party.reorder(order);

	SWAP(_groups[kParty].members[a], _groups[kParty].members[b]);
	SWAP(_hidden[a], _hidden[b]);
	SWAP(_place[a], _place[b]);
	SWAP(_drained[a], _drained[b]);
	SWAP(_savedHpMax[a], _savedHpMax[b]);
	SWAP(_itemSlot[a], _itemSlot[b]);
	SWAP(_itemBecomes[a], _itemBecomes[b]);
}

void BlockBattle::compactGroups() {
	// CUTIL 37: no empty group before one still there
	for (uint g = 1; g < kGroups - 1; ++g) {
		for (uint h = g + 1; h < kGroups; ++h) {
			if (_groups[g].alive == 0 && _groups[h].alive > 0)
				SWAP(_groups[g], _groups[h]);
		}
	}
}

void BlockBattle::partySwing(uint member, Common::Array<Common::String> &lines) {
	// SWINGASW 20
	Character &c = _party.member(member);
	const Fighter &f = _groups[kParty].members[member];
	if (f.target < 1 || f.target >= kGroups)
		return;
	Group &group = _groups[f.target];
	if (group.alive <= 0)
		return;
	Fighter &victim = group.members[member % group.alive];
	if (victim.status >= kStatusDead)
		return;

	const Monster &m = monster(f.target);
	const bool hidden = isHidden(member);
	uint verb = kMsgVerbs + 12 + rnd(8);
	if (c.classType == kClassNinja)
		verb = kMsgVerbs + 9 + rnd(9);
	if (c.weaponRange > 1)
		verb = kMsgVerbs + 27 + rnd(3);
	if (hidden)
		verb = kMsgVerbs + 30 + rnd(3);

	int threshold = 21 - m.armorClass - c.hitBonus + victim.acModifier + f.target - 1;
	if (hidden)
		threshold -= 3;
	threshold = CLIP(threshold, 1, 19);

	int damage = 0, hits = 0;
	const int swings = c.swingCount + f.extraSwings;
	for (int s = 0; s < swings; ++s) {
		if (rnd(20) >= threshold) {
			damage += rollDice(c.damage);
			++hits;
		}
	}
	if (victim.status > kStatusAfraid || hidden)
		damage += rnd(damage + 1);
	if (hidden && rnd(100 + c.level) > c.level)
		_hidden[member] = -1;
	if (m.monsterClass >= 0 && m.monsterClass < 16 && (c.doubleDamageVs & (1 << m.monsterClass)))
		damage *= 2;
	// Nothing gets through the Sorn's shield
	if (group.monsterId == kSorn && !_abrielSummons) {
		damage = 0;
		hits = 0;
	}

	const bool proper = (m.personFlags & kProperName) != 0;
	const Common::String name = monsterName(f.target, 1);
	lines.push_back(attackLine(fillIn(_messages.get(kMsgActorName), '^', c.name), verb,
		withArticle(proper ? kMsgName : kMsgArticle, name), hits, damage));

	victim.hp -= damage;
	const Common::String fallen = withArticle(proper ? kMsgVictimName : kMsgThe, name);
	if (c.criticalHits && damage > 0) {
		const int chance = MIN(2 * c.level, 50);
		if (rnd(100) < chance && rnd(35) > m.hitDice.count + 10) {
			lines.push_back(fillIn(_messages.get(kMsgBeheaded), '^', fallen));
			victim.hp = 0;
		}
	}
	if (victim.hp <= 0) {
		// SWINGASW 2
		victim.hp = 0;
		victim.status = kStatusDead;
		lines.push_back(fillIn(_messages.get(kMsgKilled), '^', fallen));
	}
}

void BlockBattle::monsterSwing(uint g, uint m, Common::Array<Common::String> &lines) {
	// SWINGASW 11: now and then at the summoned
	if (_groups[kAllies].alive > 0 && rnd(7) == 2) {
		swingAtGroup(g, m, kAllies, lines);
		return;
	}

	// SWINGASW 12, on the party
	const Fighter &f = _groups[g].members[m];
	if (f.target < 0 || f.target >= (int)_party.size())
		return;
	Character &c = _party.member(f.target);
	if (c.status >= kStatusDead)
		return;

	const Monster &mon = monster(g);
	const Fighter &defender = _groups[kParty].members[f.target];
	int threshold = 21 - c.armorClass - (f.level / 2 + 1) + _maze->protect + defender.acModifier +
		5 * _hidden[f.target];
	if (defender.action == kParry)
		threshold += 2;
	threshold = CLIP(threshold, 1, 19);

	int damage = 0, hits = 0;
	const int attacks = MIN<int>(mon.attackCount, Monster::kAttackSlots);
	for (int a = 0; a < attacks; ++a) {
		if (rnd(20) >= threshold) {
			damage += rollDice(mon.attackDamage[a]);
			++hits;
		}
	}
	if (c.status > kStatusAfraid)
		damage += rnd(damage + 1);

	const bool proper = (mon.personFlags & kProperName) != 0;
	const Common::String actor = withArticle(proper ? kMsgName : kMsgArticle, monsterName(g, 1));
	if (f.action == kSteal) {
		steal(g, m, hits, actor, lines);
		return;
	}
	lines.push_back(attackLine(actor, monsterVerb(mon.monsterClass),
		fillIn(_messages.get(kMsgName), '^', c.name), hits, damage));
	if (damage != 0 && blowEffects(g, m, f.target, lines))
		return;

	c.hp -= damage;
	if (c.hp <= 0) {
		slay(kParty, f.target);
		lines.push_back(fillIn(_messages.get(kMsgKilled), '^',
			fillIn(_messages.get(kMsgVictimName), '^', c.name)));
	}
}

void BlockBattle::swingAtGroup(uint g, uint m, uint target, Common::Array<Common::String> &lines) {
	if (target < 1 || target >= kAllGroups || _groups[target].alive <= 0)
		return;
	const uint i = m % _groups[target].alive;
	Fighter &defender = _groups[target].members[i];
	if (defender.status >= kStatusDead)
		return;

	const Monster &mon = monster(g);
	const Fighter &f = _groups[g].members[m];
	int threshold = 21 - monster(target).armorClass - (f.level / 2 + 1) + defender.acModifier;
	if (defender.action == kParry)
		threshold += 2;
	threshold = CLIP(threshold, 1, 19);

	int damage = 0, hits = 0;
	const int attacks = MIN<int>(mon.attackCount, Monster::kAttackSlots);
	for (int a = 0; a < attacks; ++a) {
		if (rnd(20) >= threshold) {
			damage += rollDice(mon.attackDamage[a]);
			++hits;
		}
	}
	if (defender.status > kStatusAfraid)
		damage += rnd(damage + 1);

	const bool proper = (mon.personFlags & kProperName) != 0;
	const Common::String actor = withArticle(proper ? kMsgName : kMsgArticle, monsterName(g, 1));
	const bool victimProper = (monster(target).personFlags & kProperName) != 0;
	const Common::String name = monsterName(target, 1);
	lines.push_back(attackLine(actor, monsterVerb(mon.monsterClass),
		withArticle(victimProper ? kMsgName : kMsgArticle, name), hits, damage));

	defender.hp -= damage;
	if (defender.hp <= 0) {
		slay(target, i);
		lines.push_back(fillIn(_messages.get(kMsgKilled), '^', withArticle(victimProper ? kMsgVictimName : kMsgThe,
			name)));
	}
}

uint BlockBattle::monsterVerb(int monsterClass) {
	// SWINGASW 18
	switch (monsterClass) {
	case 4:
		return kMsgVerbs + 10 + rnd(8);
	case 5:
		return kMsgVerbs + 12 + rnd(10);
	case 6:
		return kMsgVerbs + 3 + rnd(7);
	case 7:
		return kMsgVerbs + 3 + rnd(6);
	case 8:
	case 9:
		return kMsgVerbs + 3 + rnd(5);
	case 10:
		return kMsgVerbs + rnd(5);
	case 11:
		return kMsgVerbs + 3 + rnd(17);
	case 12:
		return kMsgVerbs + 22 + rnd(5);
	case 13:
		if (rnd(3) == 2)
			return kMsgVerbs + 6 + rnd(4);
		if (rnd(2) == 1)
			return kMsgVerbs + 11 + rnd(3);
		return kMsgVerbs + 20 + rnd(2);
	default:
		return kMsgVerbs + 12 + rnd(8);
	}
}

void BlockBattle::slay(uint g, uint i) {
	// SWINGASW 2
	hpOf(g, i) = 0;
	statusOf(g, i) = kStatusDead;
	if (g == kParty) {
		_party.member(i).poison = 0;
		++_party.member(i).deaths;
	}
}

bool BlockBattle::blowEffects(uint g, uint m, uint target, Common::Array<Common::String> &lines) {
	// SWINGASW 13: what a monster's hit may do besides
	const Monster &mon = monster(g);
	if (mon.flags & kBlowSleep)
		blowStatus(g, m, target, kBlowKindSleep, 0, 0, kMsgSlept, lines);
	if (mon.flags & kBlowPoison)
		blowStatus(g, m, target, kBlowKindPoison, 3, 3, kMsgPoisoned, lines);
	if (mon.flags & kBlowParalyse)
		blowStatus(g, m, target, kBlowKindParalyse, 0, 0, kMsgBlowParalyzed, lines);
	if (mon.flags & kBlowStone)
		blowStatus(g, m, target, kBlowKindStone, 1, 5, kMsgBlowStoned, lines);
	if (mon.flags & kBlowArmor)
		destroyArmor(target, lines);
	if (mon.attributeDrain > 0)
		drainAttribute(g, target, lines);
	if (mon.levelDrain > 0)
		drainLevel(g, target, lines);
	if (mon.flags & kBlowBehead)
		return blowStatus(g, m, target, kBlowKindBehead, 0, 0, kMsgBeheadedWord, lines);
	return false;
}

bool BlockBattle::blowStatus(uint g, uint m, uint target, int kind, uint save, uint element, uint message,
		Common::Array<Common::String> &lines) {
	// SWINGASW 17
	Character &c = _party.member(target);
	if (rnd(24) > c.savingThrows[save] || (element > 0 && ((c.elementResistWizardry5() >> element) & 1)) ||
			c.status >= kStatusDead)
		return false;
	if (kind == kBlowKindBehead && rnd(100) > MIN(2 * monster(g).hitDice.count, 50))
		return false;

	lines.push_back(fillIn(fillIn(_messages.get(kMsgBlowIs), '^', c.name), '&', _messages.get(message)));
	switch (kind) {
	case kBlowKindSleep:
		if (c.status < kStatusAsleep)
			c.status = kStatusAsleep;
		break;
	case kBlowKindStone:
		if (c.status < kStatusStoned)
			c.status = kStatusStoned;
		break;
	case kBlowKindPoison:
		c.poison = _groups[g].members[m].level;
		break;
	case kBlowKindParalyse:
		if (c.status < kStatusParalysed)
			c.status = kStatusParalysed;
		break;
	case kBlowKindBehead:
		slay(kParty, target);
		return true;
	default:
		break;
	}
	return false;
}

void BlockBattle::destroyArmor(uint target, Common::Array<Common::String> &lines) {
	// SWINGASW 16: the body armour worn is gone, and what it gave
	Character &c = _party.member(target);
	if (((c.elementResistWizardry5() >> 5) & 1) || rnd(32) > c.savingThrows[4])
		return;
	for (int i = 0; i < c.itemCount; ++i) {
		ItemSlot &s = c.items[i];
		if (!s.armor || !s.equipped)
			continue;
		s.id = 0;
		s.equipped = s.cursed = s.armor = false;
		c.armorClass += c.bodyArmor;
		lines.push_back(fillIn(_messages.get(kMsgArmorDestroyed), '^', c.name));
	}
}

void BlockBattle::drainAttribute(uint g, uint target, Common::Array<Common::String> &lines) {
	// SWINGASW 15: not below 3
	Character &c = _party.member(target);
	if (((c.elementResistWizardry5() >> 4) & 1) || rnd(32) > c.savingThrows[4] || c.status >= kStatusDead)
		return;
	int attribute = monster(g).attributeDrain - 1;
	if (attribute >= kAttributeCount)
		attribute = rnd(kAttributeCount);
	if (c.attributes[attribute] < 4)
		return;
	--c.attributes[attribute];
	lines.push_back(fillIn(fillIn(_messages.get(kMsgDrained), '^', c.name), '$',
		_messages.get(kMsgAttributes + attribute)));
}

void BlockBattle::drainLevel(uint g, uint target, Common::Array<Common::String> &lines) {
	// SWINGASW 14: once a fight; the hit points shrink with the level
	Character &c = _party.member(target);
	if (_drained[target] || ((c.elementResistWizardry5() >> 4) & 1) || rnd(32) > c.savingThrows[3] ||
			c.status >= kStatusDead)
		return;

	const int drain = monster(g).levelDrain;
	_savedHpMax[target] = c.hpMax;
	c.level -= drain;
	_groups[kParty].members[target].level = c.level;
	Common::String line = _messages.get(drain == 1 ? kMsgDrainedOne : kMsgDrainedLevels);
	line = fillIn(line, '#', Common::String::format("%d", drain));
	lines.push_back(fillIn(line, '^', c.name));

	if (c.level < 1) {
		c.level = 0;
		c.hp = 0;
		c.status = kStatusLost;
		return;
	}
	if (c.maxLevel > 0)
		c.hpMax = c.hpMax / c.maxLevel * c.level;
	if (c.hp > c.hpMax)
		c.hp = c.hpMax;
	_drained[target] = true;
}

void BlockBattle::steal(uint g, uint m, int hits, const Common::String &actor,
		Common::Array<Common::String> &lines) {
	// SWINGASW 19: an item not worn, else gold; the thief is gone with it
	Character &c = _party.member(_groups[g].members[m].target);
	if ((c.protectVs2Wizardry5() >> 3) & 1)
		return;

	int item = 0;
	while (item < c.itemCount && (c.items[item].equipped || rnd(28) > c.savingThrows[4]))
		++item;
	if (rnd(28) > c.savingThrows[4])
		item = c.itemCount;

	uint message = kMsgStealFailed;
	if (rnd(hits + 1) > 0 && (item < c.itemCount || c.gold > 0)) {
		if (item < c.itemCount) {
			ItemSlot &s = c.items[item];
			s.id = 0;
			s.equipped = s.cursed = s.armor = false;
			message = kMsgStealsItem;
		} else {
			const Dice3 dice = { _groups[g].members[m].level, 25, (int16)rnd(20) };
			c.gold -= MIN<int64>(rollDice(dice), c.gold);
			message = kMsgStealsGold;
		}
		--_groups[g].start;
		_groups[g].members[m].hp = 0;
		_groups[g].members[m].status = kStatusDead;
	}
	lines.push_back(fillIn(fillIn(_messages.get(message), '$', c.name), '^', actor));
}

void BlockBattle::runAway(uint g, uint m, Common::Array<Common::String> &lines) {
	// SWINGASW 23: gone, and worth nothing
	const bool proper = (monster(g).personFlags & kProperName) != 0;
	const Common::String name = monsterName(g, 1);
	lines.push_back(fillIn(_messages.get(kMsgRunsAway), '^',
		proper ? fillIn(_messages.get(kMsgActorName), '^', name) : withArticle(kMsgRunnerArticle, name)));

	Group &group = _groups[g];
	--group.start;
	group.members[m].hp = 0;
	group.members[m].status = kStatusDead;
}

void BlockBattle::callHelp(uint g, Common::Array<Common::String> &lines) {
	// SWINGASW 21: one more of them, if any hear
	Group &group = _groups[g];
	const Monster &mon = monster(g);
	const bool proper = (mon.personFlags & kProperName) != 0;
	const Common::String name = monsterName(g, 1);
	const Common::String caller = proper ? fillIn(_messages.get(kMsgActorName), '^', name) :
		withArticle(kMsgHelperArticle, name);

	if (group.alive >= kMaxMembers || rnd(18) > mon.hitDice.count) {
		lines.push_back(fillIn(_messages.get(kMsgNoHelp), '^', caller));
		return;
	}

	// The spells come back halfway
	if (group.mageLevel < mon.mageSpellLevel)
		group.mageLevel = 1 + (mon.mageSpellLevel + group.mageLevel) / 2;
	if (group.priestLevel < mon.priestSpellLevel)
		group.priestLevel = 1 + (mon.priestSpellLevel + group.priestLevel) / 2;

	Fighter &f = group.members[group.alive];
	memset(&f, 0, sizeof(f));
	f.level = mon.hitDice.count;
	f.initiative = -1;
	f.hp = rollDice(mon.hitDice);
	++group.alive;
	++group.start;
	lines.push_back(fillIn(_messages.get(kMsgHelpArrives), '^', caller));
}

void BlockBattle::dispel(uint member, Common::Array<Common::String> &lines) {
	// SWINGASW 24: only the undead go, and those awake
	const Character &c = _party.member(member);
	const int g = _groups[kParty].members[member].target;
	if (g < 1 || g >= kGroups)
		return;
	Group &group = _groups[g];

	int count = 0;
	if (group.alive > 0) {
		int chance = 50 + 5 * c.level - 10 * monster(g).hitDice.count;
		if (c.classType == kClassLord)
			chance -= 30;
		else if (c.classType == kClassBishop)
			chance -= 20;
		chance = MAX(chance, 5);

		for (int i = 0; i < group.alive; ++i) {
			if (group.members[i].status == kStatusOk && rnd(100) < chance &&
					monster(g).monsterClass == kClassUndead) {
				++count;
				--group.start;
				slay(g, i);
			}
		}
	}

	const uint message = count == 0 ? kMsgDispelFails : (count == 1 ? kMsgDispelsOne : kMsgDispelsMany);
	Common::String line = fillIn(_messages.get(message), '^', c.name);
	lines.push_back(fillIn(line, '#', Common::String::format("%d", count)));
}

bool BlockBattle::saves(uint member, uint which, uint sides) {
	// CASTASPE 25 and SWINGASW 17
	return rnd(sides) > _party.member(member).savingThrows[which];
}

void BlockBattle::breathe(uint g, uint m, Common::Array<Common::String> &lines) {
	// CASTASPE 24: half the breather's hit points on everyone
	const Fighter &f = _groups[g].members[m];
	const int breathType = monster(g).breathType;
	_cast.group = g;
	_cast.member = m;
	_cast.level = f.level;
	_cast.target = kParty;
	_cast.victim = 0;
	_cast.spell = BlockSpells::kNone;

	lines.push_back(fillIn(_messages.get(kMsgBreathes), '^', victimName(g, m, kMsgCasterName,
		kMsgBreatherArticle)));
	_groups[kParty].resistBonus /= 2;

	for (uint i = 0; i < _party.size(); ++i) {
		Character &c = _party.member(i);
		if (c.status >= kStatusDead)
			continue;

		int damage = f.hp / 2;
		if (saves(i, 3, 22))
			damage = (damage + 1) / 2;
		if (breathType >= 0 && breathType < 16 && ((c.elementResistWizardry5() >> breathType) & 1))
			damage = (damage + 1) / 2;
		damage = MAX(damage, 1);

		const int before = c.hp;
		spellDamage(kParty, i, damage, lines);
		if (c.hp == before || c.status >= kStatusDead)
			continue;

		uint is = 0, what = 0;
		switch (breathType) {
		case kBreathPoison:
			if (!saves(i, 3, 22) && rnd(100) > 65) {
				is = kMsgIs;
				what = kMsgPoisoned;
				++c.poison;
			}
			break;
		case kBreathSleep:
			if (c.status < kStatusAsleep && !saves(i, 0, 22) && rnd(100) > 60) {
				is = kMsgIs;
				what = kMsgSlept;
				c.status = kStatusAsleep;
			}
			break;
		case kBreathStone:
			if (c.status < kStatusStoned && !saves(i, 1, 22) && rnd(100) > 70) {
				is = kMsgIs;
				what = kMsgStoned;
				c.status = kStatusStoned;
			}
			break;
		case kBreathDeath:
			is = kMsgIsNot;
			what = kMsgSlain;
			if (!saves(i, 4, 22) && rnd(100) > 80) {
				is = kMsgIs;
				spellKill(kParty, i);
			}
			break;
		default:
			break;
		}
		if (is)
			lines.push_back(fillIn(fillIn(_messages.get(is), '^', c.name), '&', _messages.get(what)));
	}
}

void BlockBattle::recover(int16 &status, int chance) {
	// CUTIL 36
	if (rnd(100) <= MIN(chance, 50))
		status = kStatusOk;
}

void BlockBattle::partyUpkeep() {
	// CUTIL 40: poison, healing, and waking up
	for (uint i = 0; i < _party.size(); ++i) {
		Character &c = _party.member(i);
		if (c.status >= kStatusDead)
			continue;

		if (c.poison > 0)
			c.hp -= (c.hp > 50) ? c.hp / 10 : c.poison;
		c.hp = MIN<int16>(c.hp + c.healPoints, c.hpMax);
		if (c.hp <= 0) {
			++c.deaths;
			c.status = kStatusDead;
			c.hp = 0;
			c.poison = 0;
			continue;
		}

		if (c.status == kStatusAfraid)
			recover(c.status, 5 * c.level);
		else if (c.status == kStatusAsleep)
			recover(c.status, 8 * c.level);
	}
}

void BlockBattle::groupUpkeep() {
	// CUTIL 41: silence and disruption wear off, and so do CORTU and BACORTU
	for (uint g = 0; g < kAllGroups; ++g) {
		Group &group = _groups[g];
		for (uint i = 0; i < kMaxMembers; ++i) {
			Fighter &f = group.members[i];
			if (f.silenced > 0)
				--f.silenced;
			if (f.disrupted > 0)
				--f.disrupted;
		}
		if (group.resistBonus > 10)
			group.resistBonus -= rnd(6) + 5;
		if (group.antiMagic > 2)
			group.antiMagic -= rnd(3) + 1;
	}
}

int16 &BlockBattle::hpOf(uint g, uint i) {
	return g == kParty ? _party.member(i).hp : _groups[g].members[i].hp;
}

int16 &BlockBattle::statusOf(uint g, uint i) {
	return g == kParty ? _party.member(i).status : _groups[g].members[i].status;
}

int BlockBattle::levelOf(uint g, uint i) const {
	return g == kParty ? _party.member(i).level : _groups[g].members[i].level;
}

int BlockBattle::monsterClassOf(uint g) const {
	return (g == kParty || _groups[g].monsterId < 0) ? 0 : monster(g).monsterClass;
}

uint BlockBattle::sizeOf(uint g) const {
	return g == kParty ? _party.size() : (uint)MAX(_groups[g].alive, 0);
}

Common::String BlockBattle::victimName(uint g, uint i, uint properBase, uint plainBase) const {
	// CASTASPE 2 and 4: names of the party and proper names go bare
	if (g == kParty)
		return fillIn(_messages.get(properBase), '^', _party.member(i).name);
	const Common::String name = monsterName(g, 1);
	if (monster(g).personFlags & kProperName)
		return fillIn(_messages.get(properBase), '^', name);
	return withArticle(plainBase, name);
}

void BlockBattle::castSpell(uint g, uint m, Common::Array<Common::String> &lines) {
	// CASTASPE 1
	const Fighter &f = _groups[g].members[m];
	_cast.group = g;
	_cast.member = m;
	_cast.spell = f.action;
	_cast.level = levelOf(g, m);
	_cast.victim = 0;
	if (g == kParty || g == kAllies) {
		_cast.target = f.target;
		if (f.target > 0 && f.target < kGroups && _groups[f.target].alive > 0)
			_cast.victim = m % _groups[f.target].alive;
	} else if (_groups[kAllies].alive > 0 && rnd(7) == 5) {
		_cast.target = kAllies;
		_cast.victim = m % _groups[kAllies].alive;
	} else {
		// Monsters cast on the party, on the one they picked
		_cast.target = kParty;
		_cast.victim = f.target;
	}

	const Common::String caster = victimName(g, m, kMsgCasterName, kMsgCasterArticle);
	const Common::String spellName = BlockSpells::name(_messages, _cast.spell);
	const Group &own = _groups[g];
	uint message = kMsgCasts;
	if (f.silenced > 0)
		message = kMsgCannotSpeak;
	else if (_maze->timers[0] > 0 || (_maze->timers[1] > 0 && rnd(100) < 50) ||
			rnd(own.antiMagic + _cast.level + 1) < own.antiMagic)
		message = kMsgFizzles;
	lines.push_back(fillIn(fillIn(_messages.get(message), '^', caster), '?', spellName));
	if (message != kMsgCasts)
		return;

	if (_cast.spell == BlockSpells::kMahaman && g == kParty) {
		mahaman(lines);
		return;
	}

	// What works in the maze as well
	switch (_cast.spell) {
	case BlockSpells::kMilwa:
		_maze->light += 35 + rnd(35);
		break;
	case BlockSpells::kLomilwa:
		_maze->light = 2500;
		break;
	case BlockSpells::kMaporfic:
		_maze->protect = 2;
		_maze->protectTime = 1250;
		break;
	case BlockSpells::kLitofeit:
		_maze->levitate = 1000;
		break;
	case BlockSpells::kKandi:
	case BlockSpells::kDi:
	case BlockSpells::kKadorto:
	case BlockSpells::kIhalon:
		lines.push_back(_messages.get(kMsgSpellFails));
		break;
	default:
		break;
	}

	if (BlockSpells::isMage(_cast.spell))
		mageEffect(lines);
	else
		priestEffect(lines);
}

void BlockBattle::mageEffect(Common::Array<Common::String> &lines) {
	// CASTASPE 19
	const bool byParty = _cast.group == kParty;
	const bool partySide = byParty || _cast.group == kAllies;
	const uint target = (uint)MAX(_cast.target, 0);
	const uint victim = _cast.victim;
	const bool onMonsters = target != kParty && target < kAllGroups && _groups[target].monsterId >= 0;
	const uint16 flags = onMonsters ? monster(target).flags : 0;
	Fighter &caster = _groups[_cast.group].members[_cast.member];

	switch (_cast.spell) {
	case BlockSpells::kKatino:
		groupStatusSpell(target, 50, (flags & kSleepable) != 0, kStatusAsleep, kMsgSlept, kKindSleep, lines);
		break;
	case BlockSpells::kHalito:
		diceDamage(target, victim, 1, 8, lines);
		break;
	case BlockSpells::kMogref:
		caster.acModifier += 4;
		break;
	case BlockSpells::kPonti:
		if (byParty && target < _party.size()) {
			Fighter &f = _groups[kParty].members[target];
			++f.extraSwings;
			++f.acModifier;
		}
		break;
	case BlockSpells::kMelito:
		elementSpell(target, 1, 8, kElementFire, lines);
		break;
	case BlockSpells::kMorlis:
		groupStatusSpell(target, 40, monsterClassOf(target) <= 8, kStatusAsleep, kMsgFrightened, kKindFrighten,
			lines);
		changeArmor(target, -1, 0, sizeOf(target));
		break;
	case BlockSpells::kBolatu:
		if (victim < sizeOf(target) && statusOf(target, victim) < kStatusStoned)
			statusSpell(target, victim, resistChance(target, victim, 60), kMsgSolidified, kKindStone, lines);
		break;
	case BlockSpells::kMahalito:
		elementSpell(target, 4, 6, kElementFire, lines);
		break;
	case BlockSpells::kCortu: {
		Group &own = _groups[_cast.group];
		own.resistBonus = MIN(own.resistBonus / 4 * 3 + 2 * _cast.level, (int)kMaxResistBonus);
		break;
	}
	case BlockSpells::kKantios:
		groupStatusSpell(target, 40, target == kParty || (flags & kDisruptable), kStatusDead, kMsgDisrupted,
			kKindDisrupt, lines);
		break;
	case BlockSpells::kTzalik:
		diceDamage(target, victim, 20, 3, lines);
		break;
	case BlockSpells::kLahalito:
		elementSpell(target, 6, 6, kElementFire, lines);
		break;
	case BlockSpells::kRokdo:
		groupStatusSpell(target, 35, (flags & kSleepable) != 0, kStatusStoned, kMsgStunned, kKindParalyse, lines);
		break;
	case BlockSpells::kMadalto:
		elementSpell(target, 8, 8, kElementCold, lines);
		break;
	case BlockSpells::kPalios:
		for (uint g = 0; g < kAllGroups; ++g) {
			if ((g == kParty || g == kAllies) == partySide)
				_groups[g].antiMagic = 0;
			else
				_groups[g].resistBonus /= 3;
		}
		break;
	case BlockSpells::kVaskyre:
		vaskyre(target, lines);
		break;
	case BlockSpells::kBacortu:
		if (target < kGroups)
			_groups[target].antiMagic += _cast.level;
		break;
	case BlockSpells::kMamogref:
		if (byParty) {
			if (target < _party.size())
				_groups[kParty].members[target].acModifier = 10 + _party.member(target).armorClass -
					_maze->protect;
		} else {
			caster.acModifier = 10 + monster(_cast.group).armorClass;
		}
		break;
	case BlockSpells::kZilwan:
		if (onMonsters && monsterClassOf(target) == kClassUndead)
			diceDamage(target, victim, 10, 200, lines);
		break;
	case BlockSpells::kLokara:
		for (uint g = 1; g < kGroups; ++g) {
			if (_groups[g].alive > 0)
				groupStatusSpell(g, 70, !(monster(g).elementResist & (1 << kElementLokara)), kStatusDead,
					kMsgConsumed, kKindKill, lines);
		}
		break;
	case BlockSpells::kLadalto:
		elementSpell(target, 10, 10, kElementCold, lines);
		break;
	case BlockSpells::kMalor:
		malor();
		break;
	case BlockSpells::kTiltowait:
		if (partySide) {
			for (uint g = 1; g < kGroups; ++g)
				elementSpell(g, 10, 15, kElementMagic, lines);
		} else {
			elementSpell(kParty, 10, 15, kElementMagic, lines);
		}
		break;
	case BlockSpells::kAbriel: {
		// The first one in the Sorn's fight takes her shield, whoever casts it
		if (_sorn && !_abrielSummons) {
			_abrielSummons = true;
			lines.push_back(_messages.get(kMsgShieldVaporized));
			break;
		}
		if (!byParty)
			break;
		_abrielSummons = true;
		const bool strike = _groups[1].alive > 0;
		if (strike && rnd(2) == 0)
			diceDamage(1, _cast.member % _groups[1].alive, 20, 20, lines);
		else
			summon(1, lines);
		break;
	}
	case BlockSpells::kSocordi:
		summon(1, lines);
		break;
	case BlockSpells::kMawxiwtz:
		if (partySide) {
			for (uint g = 1; g < kGroups; ++g)
				vaskyre(g, lines);
		} else {
			vaskyre(kParty, lines);
		}
		break;
	default:
		// The others do nothing in a fight
		break;
	}
}

void BlockBattle::priestEffect(Common::Array<Common::String> &lines) {
	// CASTASPE 17
	const bool byParty = _cast.group == kParty;
	const bool partySide = byParty || _cast.group == kAllies;
	const uint target = (uint)MAX(_cast.target, 0);
	const uint victim = _cast.victim;
	const bool onMonsters = target != kParty && target < kAllGroups && _groups[target].monsterId >= 0;
	const uint16 flags = onMonsters ? monster(target).flags : 0;
	const bool onMember = byParty && target < _party.size();

	switch (_cast.spell) {
	case BlockSpells::kDios:
		if (onMember)
			heal(target, 1, 8, lines);
		break;
	case BlockSpells::kBadios:
		diceDamage(target, victim, 1, 8, lines);
		break;
	case BlockSpells::kKalki:
		sideArmor(1);
		break;
	case BlockSpells::kPorfic:
		_groups[_cast.group].members[_cast.member].acModifier += 4;
		break;
	case BlockSpells::kKatu:
		groupStatusSpell(target, 50, (flags & kSleepable) != 0, kStatusAsleep, kMsgCharmed, kKindSleep, lines);
		changeArmor(target, -1, 0, sizeOf(target));
		break;
	case BlockSpells::kMontino:
		groupStatusSpell(target, 50, (flags & kSilenceable) != 0, kStatusDead, kMsgSilenced, kKindSilence, lines);
		break;
	case BlockSpells::kLatumapic:
		_maze->identify = 2000;
		for (uint g = 1; g < kGroups; ++g)
			_groups[g].identified = true;
		break;
	case BlockSpells::kDialko:
		if (onMember) {
			Character &c = _party.member(target);
			const bool cured = c.status == kStatusAsleep || c.status == kStatusParalysed;
			if (cured)
				c.status = kStatusOk;
			lines.push_back(fillIn(_messages.get(cured ? kMsgCured : kMsgNotCured), '^',
				victimName(kParty, target, kMsgCuredName, kMsgCuredName)));
		}
		break;
	case BlockSpells::kBamatu:
		sideArmor(3);
		break;
	case BlockSpells::kHakanido:
		if (victim < sizeOf(target))
			statusSpell(target, victim, resistChance(target, victim, 35), kMsgMagicDrained, kKindDrain, lines);
		break;
	case BlockSpells::kDial:
		if (onMember)
			heal(target, 2, 8, lines);
		break;
	case BlockSpells::kBadial:
		diceDamage(target, victim, 6, 5, lines);
		break;
	case BlockSpells::kLatumofis:
		if (onMember) {
			lines.push_back(fillIn(_messages.get(kMsgCured), '^',
				victimName(kParty, target, kMsgCuredName, kMsgCuredName)));
			_party.member(target).poison = 0;
		}
		break;
	case BlockSpells::kBariko:
		elementSpell(target, 5, 3, kElementMagic, lines);
		break;
	case BlockSpells::kDialma:
		if (onMember)
			heal(target, 3, 8, lines);
		break;
	case BlockSpells::kBadi:
		if (victim < sizeOf(target))
			statusSpell(target, victim, MAX(resistChance(target, victim, 50),
				25 + 100 * (monsterClassOf(target) >= kClassUndead)), kMsgSlain, kKindKill, lines);
		break;
	case BlockSpells::kMogato:
		if (victim < sizeOf(target))
			statusSpell(target, victim, MAX(resistChance(target, victim, 35),
				100 * (monsterClassOf(target) != kClassEtherial)), kMsgEtherialized, kKindKill, lines);
		break;
	case BlockSpells::kKakamen:
		elementSpell(target, 7, 7, kElementFire, lines);
		break;
	case BlockSpells::kLoktofeit:
		if (rnd(100) > 65 + _cast.level)
			lines.push_back(_messages.get(kMsgSpellFails));
		else
			_outcome = kRecalled;
		break;
	case BlockSpells::kMadi:
		if (onMember) {
			Character &c = _party.member(target);
			c.hp = c.hpMax;
			c.status = kStatusOk;
			c.poison = 0;
			heal(target, 1, 1, lines);
		}
		break;
	case BlockSpells::kLabadi: {
		// What the victim loses, the caster gains
		if (victim >= sizeOf(target))
			break;
		const int before = hpOf(target, victim);
		spellDamage(target, victim, before - rnd(8) - 1, lines);
		const int drained = before - hpOf(target, victim);
		if (drained <= 0)
			break;
		if (byParty) {
			heal(_cast.member, drained, 1, lines);
		} else {
			Fighter &caster = _groups[_cast.group].members[_cast.member];
			caster.hp += drained;
			const int most = rollDice(monster(_cast.group).hitDice);
			if (caster.hp > most)
				caster.hp = most;
		}
		break;
	}
	case BlockSpells::kMabariko:
		if (partySide) {
			for (uint g = 1; g < kGroups; ++g)
				elementSpell(g, 12, 6, kElementMagic, lines);
		} else {
			elementSpell(kParty, 12, 6, kElementMagic, lines);
		}
		break;
	case BlockSpells::kBakadi: {
		const int monsterClass = monsterClassOf(target);
		groupStatusSpell(target, 60, monsterClass < kClassUndead || monsterClass == 12, kStatusDead, kMsgSlain,
			kKindKill, lines);
		break;
	}
	case BlockSpells::kBamordi:
		summon(0, lines);
		break;
	default:
		// The others do nothing in a fight
		break;
	}
}

bool BlockBattle::resists(uint g, uint i, uint which, Common::Array<Common::String> &lines) {
	// CASTASPE 5: the party has only CORTU
	int chance = _groups[g].resistBonus;
	if (g != kParty)
		chance += _groups[g].resistChance[which];
	const bool shield = g != kParty && _groups[g].monsterId == kSorn && !_abrielSummons;
	if (!shield && chance <= rnd(100))
		return false;
	lines.push_back(fillIn(_messages.get(kMsgResists), '^', victimName(g, i, kMsgResisterName,
		kMsgResisterArticle)));
	return true;
}

int BlockBattle::resistChance(uint g, uint i, int base) const {
	// CASTASPE 6
	return base + 5 * (levelOf(g, i) - _cast.level);
}

void BlockBattle::spellDamage(uint g, uint i, int damage, Common::Array<Common::String> &lines) {
	// CASTASPE 8
	if (statusOf(g, i) >= kStatusDead || resists(g, i, 0, lines))
		return;

	int16 &hp = hpOf(g, i);
	hp -= damage;
	lines.push_back(fillIn(fillIn(_messages.get(kMsgTakesDamage), '^',
		victimName(g, i, kMsgDamagedName, kMsgDamagedArticle)), '#', Common::String::format("%d", damage)));
	if (hp <= 0) {
		spellKill(g, i);
		lines.push_back(fillIn(_messages.get(kMsgIsDead), '^', victimName(g, i, kMsgDamagedName, kMsgThe)));
	}
}

void BlockBattle::diceDamage(uint g, uint i, int count, int sides, Common::Array<Common::String> &lines) {
	// CASTASPE 13 and 14
	if (i >= sizeOf(g))
		return;
	int damage = 0;
	for (int d = 0; d < count; ++d)
		damage += rnd(sides) + 1;
	spellDamage(g, i, damage, lines);
}

void BlockBattle::spellKill(uint g, uint i) {
	// CASTASPE 7
	if (_cast.group == kParty)
		++_party.member(_cast.member).marks;

	hpOf(g, i) = 0;
	int16 &status = statusOf(g, i);
	if (status < kStatusDead) {
		status = kStatusDead;
		if (g == kParty) {
			_party.member(i).poison = 0;
			++_party.member(i).deaths;
		}
	}
}

void BlockBattle::changeArmor(uint g, int delta, uint from, uint to) {
	// CASTASPE 9; the higher, the harder to hit
	for (uint i = from; i < to && i < kMaxMembers; ++i)
		_groups[g].members[i].acModifier += delta;
}

void BlockBattle::statusSpell(uint g, uint i, int chance, uint message, int kind,
		Common::Array<Common::String> &lines) {
	// CASTASPE 10: chance is that it does not work
	if (resists(g, i, 1, lines))
		return;

	chance = MAX(chance, 5);
	const int duration = MAX(3, _cast.level - levelOf(g, i));
	const Common::String name = victimName(g, i, kMsgAffectedName, kMsgAffectedArticle);
	if (rnd(100) < chance) {
		lines.push_back(fillIn(fillIn(_messages.get(kMsgIsNot), '^', name), '&', _messages.get(message)));
		return;
	}

	Fighter &f = _groups[g].members[i];
	switch (kind) {
	case kKindSleep:
		statusOf(g, i) = kStatusAsleep;
		break;
	case kKindSilence:
		f.silenced = rnd(duration) + 2;
		break;
	case kKindKill:
		spellKill(g, i);
		break;
	case kKindDisrupt:
		f.disrupted = rnd(duration) + 2;
		break;
	case kKindParalyse:
		statusOf(g, i) = kStatusParalysed;
		break;
	case kKindStone:
		statusOf(g, i) = kStatusStoned;
		break;
	case kKindDrain:
		drainMagic(g, i);
		break;
	case kKindFrighten:
		statusOf(g, i) = kStatusAfraid;
		f.initiative = -1;
		--f.acModifier;
		break;
	default:
		break;
	}
	lines.push_back(fillIn(fillIn(_messages.get(kMsgIs), '^', name), '&', _messages.get(message)));
}

void BlockBattle::drainMagic(uint g, uint i) {
	// CASTASPE 11
	if (g == kParty) {
		Character &c = _party.member(i);
		int level = 7;
		while (level > 0 && c.mageSlots[level - 1] == 0 && c.priestSlots[level - 1] == 0)
			--level;
		if (level == 0)
			return;
		do {
			int16 &mage = c.mageSlots[level - 1];
			int16 &priest = c.priestSlots[level - 1];
			if (mage > 0)
				mage = rnd(mage);
			if (priest > 0)
				priest = rnd(priest);
			--level;
		} while (level != 0 && rnd(100) <= 30);
		return;
	}

	Group &group = _groups[g];
	do {
		if (group.mageLevel > 0)
			group.mageLevel -= rnd(2);
		if (group.priestLevel > 0)
			group.priestLevel -= rnd(2);
	} while (rnd(100) <= 30);
}

void BlockBattle::groupStatusSpell(uint g, int base, bool susceptible, int below, uint message, int kind,
		Common::Array<Common::String> &lines) {
	// CASTASPE 12
	if (g >= kGroups)
		return;
	if (g != kParty && !susceptible)
		base += 1000;
	for (uint i = 0; i < sizeOf(g); ++i) {
		if (statusOf(g, i) < below)
			statusSpell(g, i, resistChance(g, i, base), message, kind, lines);
	}
}

void BlockBattle::elementSpell(uint g, int count, int sides, uint element, Common::Array<Common::String> &lines) {
	// CASTASPE 15: who resists the element takes about half
	if (g >= kGroups)
		return;
	for (uint i = 0; i < sizeOf(g); ++i) {
		const uint16 resisted = (g == kParty) ? _party.member(i).elementResistWizardry5() :
			monster(g).elementResist;
		const bool halved = (resisted >> element) & 1;
		diceDamage(g, i, halved ? count / 2 + 1 : count, sides, lines);
	}
}

void BlockBattle::heal(uint i, int count, int sides, Common::Array<Common::String> &lines) {
	// CASTASPE 18
	Character &c = _party.member(i);
	if (c.status >= kStatusDead)
		return;

	int amount = 0;
	for (int d = 0; d < count; ++d)
		amount += rnd(sides) + 1;
	amount = MAX(amount, 2);
	c.hp = MIN<int>(c.hp + amount, c.hpMax);

	const Common::String name = victimName(kParty, i, kMsgHealedName, kMsgHealedName);
	if (c.hp >= c.hpMax)
		lines.push_back(fillIn(_messages.get(kMsgHealed), '^', name));
	else
		lines.push_back(fillIn(fillIn(_messages.get(kMsgRestored), '#', Common::String::format("%d", amount)),
			'^', name));
}

void BlockBattle::sideArmor(int delta) {
	// CASTASPE 17: the party's side, and the caster's own group
	if (_cast.group == kParty || _cast.group == kAllies)
		changeArmor(kParty, delta, 0, _party.size());
	if (_cast.group != kParty)
		changeArmor(_cast.group, delta, 0, sizeOf(_cast.group));
}

void BlockBattle::vaskyre(uint g, Common::Array<Common::String> &lines) {
	// CASTASPE 20: each one gets something else
	if (g >= kGroups)
		return;
	for (uint i = 0; i < sizeOf(g); ++i) {
		const int status = statusOf(g, i);
		switch (rnd(6)) {
		case 0:
			if (status < kStatusAsleep)
				statusSpell(g, i, resistChance(g, i, 20), kMsgSlept, kKindSleep, lines);
			break;
		case 1:
			if (status < kStatusDead)
				diceDamage(g, i, 7, 7, lines);
			break;
		case 2:
			if (status < kStatusParalysed)
				statusSpell(g, i, resistChance(g, i, 30), kMsgParalyzed, kKindParalyse, lines);
			break;
		case 3:
			if (status < kStatusStoned)
				statusSpell(g, i, resistChance(g, i, 40), kMsgStoned, kKindStone, lines);
			break;
		case 4:
			if (status < kStatusDead)
				statusSpell(g, i, resistChance(g, i, 50), kMsgSlain, kKindKill, lines);
			break;
		default:
			if (status < kStatusAfraid)
				statusSpell(g, i, resistChance(g, i, 10), kMsgFrightened, kKindFrighten, lines);
			break;
		}
	}
}

void BlockBattle::malor() {
	// CASTASPE 19: somewhere on the level, and the fight is over
	_teleportBlock = rnd(16);
	_teleportX = rnd(7) + 1;
	_teleportY = rnd(7) + 1;
	if (_mazeLevel == kMalorLevel)
		_teleportBlock = rnd(6) + 9;
	_outcome = kTeleported;
}

void BlockBattle::mahaman(Common::Array<Common::String> &lines) {
	// CASTASPE 22: a level for three boons to choose from
	Character &c = _party.member(_cast.member);
	if (c.level < kMahamanLevel) {
		lines.push_back(_messages.get(kMsgGodsDoNotHear));
		return;
	}
	--c.level;
	_drained[_cast.member] = true;

	_boons.clear();
	if (_sorn || (_groups[1].monsterId >= 0 && (monster(1).personFlags & kGodsFavour))) {
		_boons.push_back(4);
		_boons.push_back(5);
		_boons.push_back(rnd(2) == 0 ? 6 : 0);
	} else {
		while (_boons.size() < 3) {
			int boon = rnd(kBoonCount);
			while (Common::find(_boons.begin(), _boons.end(), boon) != _boons.end())
				boon = (boon + 1) % kBoonCount;
			_boons.push_back(boon);
		}
	}
	_boonPending = true;
}

void BlockBattle::summon(int kind, Common::Array<Common::String> &lines) {
	// CASTASPE 16: one kind of creature at a time
	Group &allies = _groups[kAllies];
	if (allies.alive > 0) {
		if (!_abrielSummons)
			lines.push_back(_messages.get(kMsgSpellFails));
		return;
	}

	int id = kFirstSummoned + kSummonKinds * kind + rnd(kSummonKinds);
	if (_abrielSummons)
		id = kFirstSummoned + kSummonKinds - 1 + kSummonKinds * rnd(2);
	if (_sorn)
		id = kGatekeeper;
	if (id >= (int)_monsters.size())
		return;

	const Monster &m = _monsters[id];
	memset(&allies, 0, sizeof(allies));
	allies.monsterId = id;
	allies.start = allies.alive = CLIP(rollDice(m.groupSize), 1, (int)kMaxMembers);
	allies.identified = true;
	allies.mageLevel = m.mageSpellLevel;
	allies.priestLevel = m.priestSpellLevel;
	allies.resistChance[0] = m.resistChance[0];
	allies.resistChance[1] = m.resistChance[1];
	for (int i = 0; i < allies.alive; ++i) {
		Fighter &f = allies.members[i];
		f.level = m.hitDice.count;
		f.initiative = -1;
		f.hp = rollDice(m.hitDice);
	}

	if (_sorn) {
		lines.push_back(_messages.get(kMsgGatekeeperReturns));
		return;
	}
	Common::String line = fillIn(_messages.get(allies.alive == 1 ? kMsgAppears : kMsgAppears + 1), '^',
		_messages.get(MonsterList::nameMessage(id, true, allies.alive > 1)));
	lines.push_back(fillIn(line, '$', Common::String::format("%d", allies.alive)));
}

Common::String BlockBattle::monsterName(uint g, int count) const {
	// SWINGASW 4
	const Group &group = _groups[g];
	const Monster &m = monster(g);
	if (group.copied && m.person >= 0 && m.person < (int)_party.size())
		return _party.member(m.person).name;
	if ((m.personFlags & kPersonFlag) && !(m.personFlags & kNamedAsMonster) && m.person >= 0)
		return _messages.get(kMsgPersonNames + m.person);
	return _messages.get(MonsterList::nameMessage(group.monsterId, group.identified, count > 1));
}

void BlockBattle::showGroups() {
	_shown.clear();
	for (uint g = 1; g < kGroups; ++g) {
		if (_groups[g].alive <= 0)
			continue;
		ShownGroup shown;
		shown.group = g;
		shown.line = groupLine(g, shown.able);
		_shown.push_back(shown);
	}
	_shownAllies = alliesLine();
}

Common::String BlockBattle::withArticle(uint base, const Common::String &name) const {
	// WIZARDRY 32: the first form before a vowel, the second before anything else
	const char first = name.empty() ? ' ' : name[0];
	const bool vowel = first == 'A' || first == 'E' || first == 'I' || first == 'O' || first == 'U';
	return fillIn(_messages.get(vowel ? base : base + 1), '^', name);
}

Common::String BlockBattle::attackLine(const Common::String &actor, uint verb, const Common::String &victim,
		int hits, int damage) const {
	const uint message = hits == 0 ? kMsgMisses : (hits == 1 ? kMsgHitsOnce : kMsgHitsTimes);
	Common::String line = fillIn(_messages.get(message), '^', actor);
	line = fillIn(line, '?', _messages.get(verb));
	line = fillIn(line, '%', victim);
	line = fillIn(line, '#', Common::String::format("%d", hits));
	return fillIn(line, '&', Common::String::format("%d", damage));
}

} // End of namespace Wizardry
