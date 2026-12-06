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

#include "common/endian.h"
#include "wizardry/game/werdna_battle.h"

namespace Wizardry {

namespace {

enum {
	kMsgCountAndName = 1300,   // "# ^"
	kMsgYou = 1042,
	kMsgYouAreKilled = 1045,
	kMsgYouAreDecapitated = 1046,
	kMsgYouMiss = 1051,
	kMsgYouHitOnce = 1052,
	kMsgYouHitTimes = 1053,
	kMsgMisses = 1107,
	kMsgHitsOnce = 1108,
	kMsgHitsTimes = 1109,
	kMsgIsKilled = 1110,
	kMsgDecapitated = 1111,
	kMsgMonsterVerbs = 1150,   // five of them
	kMsgPartyVerbs = 1155,     // five of them
	kMsgAttack = 1160,
	kMsgAttacker = 1330,       // "AN ^", or "A ^" after it

	// The other actions
	kMsgDrainedOne = 1100,
	kMsgDrained = 1101,
	kMsgIsWord = 1102,         // "^ IS &"
	kMsgPoisoned = 1103,
	kMsgParalysed = 1104,
	kMsgStoned = 1105,
	kMsgDecapitatedWord = 1106,
	kMsgNoHelpComes = 1112,
	kMsgHelpComes = 1113,
	kMsgRunsAway = 1114,
	kMsgDispelFails = 1115,
	kMsgDispelsOne = 1116,
	kMsgDispels = 1117,
	kMsgBreathes = 1135,
	kMsgSteals = 1138,
	kMsgStealFails = 1139,
	kMsgCaller = 1390,
	kMsgRunner = 1400,
	kMsgCaster = 1500,
	kMsgBreather = 1510,

	// Lord Hawkwind
	kMsgHawkwindDoes = 25050,  // "LORD HAWKWIND ^!", and what he does after it
	kMsgNoticethNot = 25040,
	kMsgHawkwindFalls = 90,    // four lines
	kMsgOrderHawkwind = 25079, // and his round: BIND, PLACE, ANOINT, SACRIF
	kMsgOrderHawkwindWaits = 25100,
	kMsgOrderDispel = 1029,
	kMsgOrderFight = 1031,
	kMsgOrderParry = 1032,
	kMsgOrderSteal = 1038,

	// Spells: where two are given, the second is for Werdna ("YOU ...")
	kMsgYouAre = 1044,
	kMsgYouAreNot = 1047,
	kMsgYouCannotSpeak = 1048,
	kMsgYouFizzle = 1049,
	kMsgYouCast = 1050,
	kMsgYouTake = 1054,
	kMsgYouAreHealed = 1055,
	kMsgYouAreCured = 1056,
	kMsgYouAreNotCured = 1057,
	kMsgExhausted = 1015,
	kMsgUnknownSpell = 1016,
	kMsgTooWeak = 1060,
	kMsgGodsDoNotHear = 1063,
	kMsgResists = 1118,
	kMsgSpellKilled = 1119,
	kMsgTakesDamage = 1120,
	kMsgIs = 1121,             // "^ IS &"
	kMsgIsNot = 1122,
	kMsgRestored = 1123,
	kMsgHealed = 1124,
	kMsgHeld = 1125,
	kMsgSilenced = 1126,
	kMsgDoesNotWork = 1127,
	kMsgSlain = 1128,
	kMsgSlept = 1129,
	kMsgCured = 1131,
	kMsgNotCured = 1132,
	kMsgCannotSpeak = 1133,
	kMsgFizzles = 1134,
	kMsgCasts = 1136,
	kMsgRestoredOne = 1140,

	// Words of an adventurer's record that the fight reads besides the character
	kWordPicture = 28,
	kWordNext = 62
};

enum {
	kClassUndead = 10,
	kResistSpells = 6,   // spells aimed at this one are wasted
	kElementFire = 1,
	kElementCold = 2,
	kNoTarget = -32767,  // also: a status spell that never works

	kEffectSleep = 0,
	kEffectSilence = 1,
	kEffectDeath = 2,

	// What an adventurer aims a spell or a blow at (CUTIL 31)
	kAimFront = 0,       // groups 1 to 3
	kAimUndead = 1,
	kAimLiving = 2,
	kAimAny = 3,

	// What a monster's blow may do (SWINGASW 14)
	kTouchStone = 0,
	kTouchPoison = 1,
	kTouchParalyse = 2,
	kTouchDecapitate = 3,

	kResistPoison = 3,
	kResistDrain = 4,
	kResistStone = 5,
	kSaveBreath = 3,
	kItemAlwaysChanges = 4,   // this item changes whenever it is used
	kItemMaxSpell = 50,

	kHawkwindBinds = 22,      // from then on Werdna gives no orders
	kHawkwindLastTurn = 25,   // he sacrifices Werdna
	kNeverHits = 100,
	kDinkStab = 1313          // the damage of a dink's blow at Hawkwind
};

enum Boon {
	kBoonCure,
	kBoonSilence,
	kBoonAugment,
	kBoonTeleport,
	kBoonHeal,
	kBoonProtect,
	kBoonRaise,
	kBoonCount
};

} // End of anonymous namespace

WerdnaBattle::WerdnaBattle(Party &party, const MonsterList &monsters, const ItemList &items,
		const MessageFile &messages, MazeState &maze, const WerdnaSaveGame &game, Dice &dice) :
		_party(party), _monsters(monsters), _items(items), _messages(messages), _maze(maze),
		_game(game), _dice(dice) {
	for (int g = 0; g < kGroupCount; ++g) {
		Group &group = _groups[g];
		group.identified = true;
		group.aliveCount = group.startCount = 0;
		group.monsterId = -1;
		for (int i = 0; i < kMaxInGroup; ++i) {
			Fighter &f = group.members[i];
			f.target = 0;
			f.action = kNotChosen;
			f.initiative = -1;
			f.hp = f.acModifier = f.level = f.silenced = 0;
			f.status = kStatusLost;
		}
	}
}

Common::Array<WerdnaBattle::Adventurer> WerdnaBattle::adventurerParty(const ScenarioFile &scenario, int first,
		const Werdna::Fates &fates) {
	Common::Array<Adventurer> party;
	Common::Array<int> ids;

	for (int id = first; party.size() < kMaxAdventurers; ) {
		bool again = false;
		for (uint i = 0; i < ids.size(); ++i)
			again |= ids[i] == id;
		const byte *record = (id >= 0) ? scenario.record(kRecordCharacter, id) : nullptr;
		if (again || !record)
			break;

		Adventurer a;
		a.c.load(record);
		a.picture = READ_LE_INT16(record + kWordPicture * 2);
		a.next = READ_LE_INT16(record + kWordNext * 2);
		a.number = id;
		a.c.status = fates.partyStatus(id, party.empty());
		party.push_back(a);
		ids.push_back(id);
		id = a.next;
	}

	return party;
}

Common::Array<WerdnaBattle::Adventurer> WerdnaBattle::randomParty(const ScenarioFile &scenario,
		const MazeLevel &level, int kind, int first, const Werdna::Fates &fates, Dice &dice) {
	Common::Array<Adventurer> party;
	Common::Array<int> ids;
	const int count = 2 * kind + 1 + (int)dice.roll(2);

	// The original keeps the tries in the variable it also puts the kind
	// in, so a party of the first table is one adventurer
	int tries = 3 * count;
	for (int id = first; (int)party.size() < count; ) {
		if (--tries < 0)
			break;
		if (Common::find(ids.begin(), ids.end(), id) != ids.end())
			continue;

		const int drawn = id;
		tries = kind;
		id = Werdna::pickAdventurer(level, kind, dice);

		const byte *record = (drawn >= 0) ? scenario.record(kRecordCharacter, drawn) : nullptr;
		if (!record || fates.isSlain(drawn))
			continue;
		Adventurer a;
		a.c.load(record);
		if (a.c.name == "UNSET")
			continue;
		a.picture = READ_LE_INT16(record + kWordPicture * 2);
		a.next = READ_LE_INT16(record + kWordNext * 2);
		a.number = drawn;
		a.c.status = fates.status(drawn);
		party.push_back(a);
		ids.push_back(drawn);
	}

	return party;
}

int WerdnaBattle::rollDice(const Dice3 &dice) {
	int result = dice.bonus;
	for (int i = 0; i < dice.count; ++i) {
		if (dice.sides > 0)
			result += _dice.roll(dice.sides) + 1;
	}
	return result;
}

void WerdnaBattle::say(const Common::String &line) {
	if (_lines)
		_lines->push_back(line);
}

Common::String WerdnaBattle::format(uint message, const Common::String &name, const Common::String &verb,
		const Common::String &victim, int hits, int damage) const {
	// ^ who, ? what is done, % to whom, # how often, & how much
	const Common::String &text = _messages.get(message);
	Common::String result;
	for (uint i = 0; i < text.size(); ++i) {
		switch (text[i]) {
		case '^':
			result += name;
			break;
		case '?':
			result += verb;
			break;
		case '%':
			result += victim;
			break;
		case '#':
			result += Common::String::format("%d", hits);
			break;
		case '&':
			result += Common::String::format("%d", damage);
			break;
		default:
			result += text[i];
			break;
		}
	}
	return result;
}

Common::String WerdnaBattle::groupLine(int group, int &able) const {
	const Group &g = _groups[group];

	able = 0;
	for (int i = 0; i < g.aliveCount; ++i)
		able += g.members[i].status == kStatusOk;

	const Common::String &name = _messages.get(
		MonsterList::nameMessage(g.monsterId, g.identified, g.aliveCount > 1));
	return format(kMsgCountAndName, name, Common::String(), Common::String(), g.aliveCount);
}

Common::String WerdnaBattle::adventurersName() const {
	Common::String name;
	for (uint i = 0; i < _adventurers.size(); ++i)
		name += _adventurers[i].c.password;
	return name;
}

Common::String WerdnaBattle::monsterName(int group) const {
	const Group &g = _groups[group];
	if (g.monsterId < 0)
		return _messages.get(kMsgYou);
	return _messages.get(MonsterList::nameMessage(g.monsterId, g.identified, false));
}

Common::String WerdnaBattle::withArticle(uint base, const Common::String &name) const {
	// WIZARDRY 29: "AN" before a vowel
	const char first = name.empty() ? ' ' : name[0];
	const bool vowel = first == 'A' || first == 'E' || first == 'I' || first == 'O' || first == 'U';
	return format(vowel ? base : base + 1, name);
}

int WerdnaBattle::agilityBonus(const Character &c) {
	const int agility = c.attributes[4];
	if (agility < 3 || agility > 18)
		return 0;
	if (agility <= 7)
		return (agility == 3) ? 3 : (agility <= 5 ? 2 : 1);
	if (agility <= 14)
		return 0;
	return 14 - agility;
}

int WerdnaBattle::initiative(const Character &c) {
	return CLIP<int>(_dice.roll(10) + agilityBonus(c), 1, 10);
}

void WerdnaBattle::setUpAdventurer(uint place) {
	// CINIT 40: the blows come from class and level, not from the record
	Character &c = _adventurers[place].c;
	if (c.classType == kClassFighter || c.classType == kClassPriest || c.classType >= kClassSamurai)
		c.hitBonus = 2 + c.level / 3;
	else
		c.hitBonus = c.level / 5;

	if (c.classType == kClassFighter || c.classType == kClassSamurai || c.classType == kClassLord) {
		c.swingCount = 1 + c.level / 5;
	} else if (c.classType == kClassNinja) {
		c.criticalHits = true;
		c.swingCount = 2 + c.level / 5;
	} else {
		c.swingCount = 1;
	}

	Fighter &f = _groups[0].members[place];
	f.level = c.level;
	f.acModifier = 0;
	f.status = c.status;
	f.hp = (c.status != kStatusDead) ? c.hp : 0;
}

void WerdnaBattle::loadMonsterGroups() {
	// CINIT 31 and 32: the groups summoned, up to the first empty one,
	// and Werdna after them
	const Common::Array<SummonedGroup> &summoned = _party.summoned();
	int g = 1;
	for (; g < kGroupCount - 1; ++g) {
		if (g > (int)summoned.size() || summoned[g - 1].count == 0 ||
				summoned[g - 1].monster >= (int)_monsters.size())
			break;

		Group &group = _groups[g];
		group.monsterId = summoned[g - 1].monster;
		group.enemy = _monsters[group.monsterId];
		// CINIT 31/32 leave word 0 as it was; the adventurers learn the
		// names round by round (CUTIL 50)
		group.identified = false;
		group.aliveCount = group.startCount = MIN<int>(summoned[g - 1].count, kMaxInGroup);
		for (int i = 0; i < group.aliveCount; ++i) {
			Fighter &f = group.members[i];
			f.level = group.enemy.hitDice.count;
			f.hp = rollDice(group.enemy.hitDice);
			f.acModifier = 0;
			f.status = kStatusOk;
			f.initiative = -1;
		}
	}
	addWerdnaGroup(g);
}

void WerdnaBattle::addWerdnaGroup(int g) {
	// CINIT 34: Werdna as a monster of class 1 with his own figures
	const Character &w = werdna();
	Group &group = _groups[g];
	group.monsterId = -1;
	group.identified = true;
	group.aliveCount = group.startCount = 1;
	group.enemy = Monster();
	group.enemy.hitDice.count = w.level;
	group.enemy.monsterClass = 1;
	group.enemy.armorClass = w.armorClass;
	group.enemy.attackCount = MIN<int>(w.swingCount, Monster::kMaxAttacks);
	for (int i = 0; i < group.enemy.attackCount; ++i)
		group.enemy.attackDamage[i] = w.damage;
	group.enemy.regeneration = w.healPoints;
	group.enemy.elementResist = w.resist;

	Fighter &f = group.members[0];
	f.level = w.level;
	f.hp = w.hp;
	f.acModifier = 0;
	f.status = kStatusOk;
	f.initiative = -1;
}

void WerdnaBattle::begin(const Common::Array<Adventurer> &adventurers, bool wandering) {
	_adventurers = adventurers;
	_wandering = wandering;
	_outcome = kUndecided;
	_runFailed = false;
	const int first = _adventurers.empty() ? -1 : _adventurers[0].number;
	_hawkwindTurn = (first == kCharHawkwind) ? 0 : -1;
	_inquisition = first >= kCharInquisitionFirst && first <= kCharInquisitionLast;

	// CINIT 30: one side may catch the other unawares, but not Hawkwind.
	// The Inquisition is announced as a surprise, but that is rolled anew.
	if (_hawkwindTurn >= 0)
		_surprise = kNoSurprise;
	else if ((int)_dice.roll(100) > 80)
		_surprise = kAdventurersSurprise;
	else if ((int)_dice.roll(100) > 80)
		_surprise = kWerdnaSurprises;
	else
		_surprise = kNoSurprise;

	loadMonsterGroups();

	Group &party = _groups[0];
	party.monsterId = -1;
	party.aliveCount = party.startCount = _adventurers.size();
	for (uint i = 0; i < _adventurers.size(); ++i)
		setUpAdventurer(i);

	Fighter &w = werdnaFighter();
	w.level = werdna().level;
	w.acModifier = 0;
	w.status = werdna().status;
	w.hp = (w.status != kStatusDead) ? werdna().hp : 0;

	sortAdventurers();
}

bool WerdnaBattle::werdnaMayAct() const {
	return _groups[0].members[kWerdnaPlace].status == kStatusOk && _surprise != kAdventurersSurprise &&
		_hawkwindTurn < kHawkwindBinds;
}

Common::String WerdnaBattle::orderText(uint index) const {
	const int action = _groups[0].members[index].action;
	if (action > 0)
		return Spells::name(_messages, action);

	uint message;
	switch (action) {
	case kFight:
		message = kMsgOrderFight;
		break;
	case kParry:
		message = kMsgOrderParry;
		break;
	case kDispel:
		message = kMsgOrderDispel;
		break;
	case kSteal:
		message = kMsgOrderSteal;
		break;
	case kHawkwindActs:
		message = (_hawkwindTurn < kHawkwindBinds) ? (uint)kMsgOrderHawkwindWaits :
			kMsgOrderHawkwind + MIN<int>(_hawkwindTurn, kHawkwindLastTurn);
		break;
	default:
		return Common::String();
	}
	return _messages.get(message);
}

void WerdnaBattle::startOrders() {
	_runFailed = false;
	_itemSlot = _itemBreaksTo = -1;
	Fighter &w = werdnaFighter();
	w.action = kParry;
	w.initiative = werdnaMayAct() ? initiative(werdna()) : -1;
}

void WerdnaBattle::orderFight(int target) {
	werdnaFighter().action = kFight;
	werdnaFighter().target = target;
}

void WerdnaBattle::orderParry() {
	werdnaFighter().action = kParry;
}

Common::Array<int> WerdnaBattle::findSpells(const Common::String &typed) const {
	return Spells::find(_messages, werdna(), typed);
}

uint WerdnaBattle::orderSpell(int spell) {
	const Character &w = werdna();
	const int level = Spells::level(spell);
	if (!level || !w.knowsSpell(spell))
		return kMsgUnknownSpell;

	// Out of castings: too low a level to have any, or used up
	const int left = Spells::isMage(spell) ? w.mageSlots[level - 1] : w.priestSlots[level - 1];
	if (left <= 0)
		return w.level < level ? kMsgTooWeak : kMsgExhausted;

	Fighter &f = werdnaFighter();
	f.action = spell;
	f.target = (Spells::target(spell) == Spells::kTargetMember) ? kWerdnaPlace : -1;
	return 0;
}

Common::Array<uint> WerdnaBattle::usableItems() const {
	// A spell, and equipped unless a special item or another thing
	Common::Array<uint> usable;
	const Character &w = werdna();
	for (int i = 0; i < w.itemCount; ++i) {
		const ItemSlot &slot = w.items[i];
		if (slot.id < 0 || slot.id >= (int)_items.size())
			continue;
		const Item &item = _items[slot.id];
		if (item.usableInFight(slot) && item.spellPower < kItemMaxSpell)
			usable.push_back(i);
	}
	return usable;
}

void WerdnaBattle::orderUseItem(uint slot) {
	const Character &w = werdna();
	if ((int)slot >= w.itemCount || w.items[slot].id < 0 || w.items[slot].id >= (int)_items.size())
		return;
	const int16 id = w.items[slot].id;
	const Item &item = _items[id];

	// As for a spell of his own, but no casting is spent
	Fighter &f = werdnaFighter();
	f.action = item.spellPower;
	f.target = (Spells::target(item.spellPower) == Spells::kTargetMember) ? kWerdnaPlace : -1;
	_itemSlot = slot;
	_itemBreaksTo = -1;
	if (id == kItemAlwaysChanges || (int)_dice.roll(4000) < 40 * item.changeChance)
		_itemBreaksTo = item.changeTo;
}

int WerdnaBattle::werdnaStrength() const {
	// CUTIL 49: Werdna's level three times and the levels of his monsters
	// able to fight
	int strength = werdna().level * 3;
	for (int g = 1; g < kGroupCount; ++g) {
		for (int i = 0; i < _groups[g].aliveCount; ++i) {
			if (_groups[g].members[i].status == kStatusOk)
				strength += _groups[g].enemy.hitDice.count;
		}
	}
	return strength;
}

int WerdnaBattle::adventurerStrength() const {
	// CUTIL 50
	int strength = 0;
	for (uint i = 0; i < _adventurers.size(); ++i) {
		if (_groups[0].members[i].status == kStatusOk)
			strength += _adventurers[i].c.level;
	}
	return strength;
}

bool WerdnaBattle::tryRun() {
	// Global 20 clear: the guards of a square hold on to him six times in nine
	const bool held = !_wandering && (int)_dice.roll(9) < 6;
	const int chance = 75 + (adventurerStrength() < werdnaStrength() ? 20 : 0);
	if (!held && (int)_dice.roll(100) <= chance) {
		_outcome = kRanAway;
		return true;
	}

	// CUTIL 44: Werdna and his monsters lose the round
	_runFailed = true;
	werdnaFighter().initiative = -2;
	return false;
}

void WerdnaBattle::adventurersChoose() {
	// CUTIL 28
	for (uint i = 0; i < _adventurers.size(); ++i) {
		Fighter &f = _groups[0].members[i];
		if (isHawkwind(i)) {
			++_hawkwindTurn;
			f.action = kHawkwindActs;
			f.initiative = 10;
			continue;
		}
		if (_surprise == kWerdnaSurprises) {
			f.initiative = -1;
			continue;
		}

		f.action = kNotChosen;
		f.initiative = initiative(_adventurers[i].c);
		if (f.status == kStatusOk)
			adventurerChooses(i);
	}
}

void WerdnaBattle::adventurerChooses(int index) {
	// CUTIL 29. A thief may steal; then a spell of the highest level, from
	// pairs by level; a priest dispels the undead; the first three fight.
	static const uint8 MAGE[7][2] = {
		{ HALITO, KATINO }, { HALITO, KATINO }, { MAHALITO, MOLITO }, { DALTO, LAHALITO },
		{ MAKANITO, MADALTO }, { LAKANITO, ZILWAN }, { TILTOWAIT, TILTOWAIT }
	};
	static const uint8 PRIEST[7][2] = {
		{ DIOS, BADIOS }, { MONTINO, MONTINO }, { MONTINO, DIOS }, { DIAL, BADIAL },
		{ LITOKAN, DIALMA }, { LORTO, MADI }, { MALIKTO, MADI }
	};

	const Character &c = _adventurers[index].c;
	Fighter &f = _groups[0].members[index];

	if (c.classType == kClassThief && werdna().itemCount > 0 && (int)_dice.roll(100) < 75) {
		f.action = kSteal;
		f.target = 0;
		return;
	}

	// Having surprised Werdna, they cast nothing
	if (_surprise != kAdventurersSurprise) {
		for (int level = 7; level >= 1; --level) {
			if (!chance(90))
				continue;
			if (c.classType == kClassSamurai || c.classType == kClassLord) {
				if (!chance(50))
					continue;
			}
			if (tryPair(index, MAGE[level - 1][0], MAGE[level - 1][1]) ||
					tryPair(index, PRIEST[level - 1][0], PRIEST[level - 1][1]))
				return;
		}
	}

	if (c.classType == kClassPriest) {
		const int target = adventurerTarget(kAimUndead);
		if (target != kNoTarget) {
			f.action = kDispel;
			f.target = target;
			return;
		}
	}

	f.action = kParry;
	f.target = 0;
	if (index < 3) {
		const int target = adventurerTarget(kAimFront);
		if (target != kNoTarget) {
			f.action = kFight;
			f.target = target;
		}
	}
}

int WerdnaBattle::adventurerTarget(int kind) {
	// CUTIL 31: a group at random, or the next one that will do
	int g = _dice.roll(4) + 1;
	for (int tries = 0; tries < 4; ++tries) {
		const Group &group = _groups[g];
		if (group.aliveCount > 0) {
			const int monsterClass = group.enemy.monsterClass;
			switch (kind) {
			case kAimFront:
				if (g < 4)
					return g;
				break;
			case kAimUndead:
				if (monsterClass == kClassUndead)
					return g;
				break;
			case kAimLiving:
				if (monsterClass < kClassUndead && monsterClass != 6)
					return g;
				break;
			default:
				return g;
			}
		}
		if (++g == kGroupCount)
			g = 1;
	}
	return kNoTarget;
}

bool WerdnaBattle::chance(int percent) {
	// CUTIL 32
	return (int)_dice.roll(10000) < 100 * percent;
}

bool WerdnaBattle::tryPair(int index, int first, int second) {
	// CUTIL 35: either one first
	if (chance(50))
		return trySpell(index, first) || trySpell(index, second);
	return trySpell(index, second) || trySpell(index, first);
}

bool WerdnaBattle::trySpell(int index, int spell) {
	// CUTIL 36: a casting of the spell's level left, and someone to aim at
	Character &c = _adventurers[index].c;
	const int level = Spells::level(spell);
	if (!level)
		return false;
	int16 &left = Spells::isMage(spell) ? c.mageSlots[level - 1] : c.priestSlots[level - 1];
	if (left <= 0)
		return false;

	int target;
	if (spell == MAKANITO || spell == LAKANITO) {
		target = adventurerTarget(kAimLiving);
	} else if (spell == ZILWAN) {
		target = adventurerTarget(kAimUndead);
	} else {
		switch (Spells::target(spell)) {
		case Spells::kTargetNone:
			target = -1;
			break;
		case Spells::kTargetMember:
			target = spellPerson(spell);
			break;
		default:
			target = adventurerTarget(kAimAny);
			break;
		}
	}
	if (target == kNoTarget)
		return false;

	--left;
	Fighter &f = _groups[0].members[index];
	f.action = spell;
	f.target = target;
	return true;
}

int WerdnaBattle::spellPerson(int spell) {
	// CUTIL 33, 34: healing for one badly hurt, KADORTO for one dead;
	// the other spells for one person are never cast
	const bool raise = spell == KADORTO;
	if (spell != DIOS && spell != DIAL && !raise)
		return kNoTarget;

	const int count = _adventurers.size();
	int m = _dice.roll(count);
	for (int n = 0; n < count; ++n) {
		const Fighter &f = _groups[0].members[m];
		if (raise ? f.status >= kStatusDead :
				(f.status == kStatusOk && f.hp < _adventurers[m].c.hpMax / 2))
			return m;
		m = (m + 1) % count;
	}
	return kNoTarget;
}

bool WerdnaBattle::mayAffect(int group, int target) {
	// CINIT 3: an adventurer protected from the kind is reached half the time
	const Character &c = _adventurers[target].c;
	return !((c.protectVs >> _groups[group].enemy.monsterClass) & 1) || (int)_dice.roll(100) < 50;
}

void WerdnaBattle::monstersChoose() {
	// CINIT 2
	for (int g = 1; g < kGroupCount; ++g) {
		for (int i = 0; i < kMaxInGroup; ++i)
			_groups[g].members[i].initiative = -1;
	}
	if (_runFailed)
		return;

	const int count = _adventurers.size();
	bool taken[kMaxAdventurers + 1] = {};
	for (int g = 1; g < kGroupCount; ++g) {
		Group &group = _groups[g];
		if (group.monsterId < 0)
			continue;

		for (int i = 0; i < group.aliveCount; ++i) {
			Fighter &f = group.members[i];
			if (f.status != kStatusOk || _surprise == kAdventurersSurprise)
				continue;

			f.initiative = _dice.roll(8) + 2;
			int target = 0;
			if (count > 1) {
				target = count - 1;
				while (target > 0 && _groups[0].members[target].status >= kStatusParalysed)
					--target;
				int pick = _dice.roll(target + 1);
				if (taken[pick])
					pick = _dice.roll(target + 1);
				target = pick;
				taken[target] = true;
			}
			f.target = target;

			int action = kParry;
			if (mayAffect(g, target)) {
				if (_surprise == kNoSurprise)
					action = monsterSpell(g);

				// CINIT 13, 11, 12: breath, a call for help, running away
				const Monster &m = group.enemy;
				if (action == kParry && m.breathType > 0 && (int)_dice.roll(100) < 60)
					action = kBreathe;
				if (action == kParry && (m.flags & Monster::kMayCallHelp) && group.aliveCount < 8 &&
						(int)_dice.roll(100) < 75)
					action = kCallHelp;
				if (action == kParry && (m.flags & Monster::kMayRun)) {
					const bool outmatched = (int)_dice.roll(100) > 95;
					if ((outmatched || adventurerStrength() > werdnaStrength()) && (int)_dice.roll(100) < 30)
						action = kRun;
				}

				// A spell at one who withstands spells is not cast
				if (action > 0 && ((_adventurers[target].c.resist >> kResistSpells) & 1))
					f.initiative = -1;

				if (action == kParry && (i <= 4 - g || (int)_dice.roll(100) >= 60 - 10 * g)) {
					target %= 3;
					if (target < count && mayAffect(g, target)) {
						action = kFight;
						f.target = target;
					} else {
						f.initiative = -1;
					}
				}
			}
			f.action = action;
		}
	}
}

int WerdnaBattle::monsterSpell(int group) {
	// CINIT 4: a mage's spell, or else a priest's
	const Monster &m = _groups[group].enemy;
	int action = kParry;
	if (m.mageSpellLevel > 0 && (m.monsterClass == 1 || (int)_dice.roll(100) < 75))
		action = pickMage(group, m.mageSpellLevel);
	if (action == kParry && m.priestSpellLevel > 0 && (m.monsterClass == 2 || (int)_dice.roll(100) < 75))
		action = pickPriest(group, m.priestSpellLevel);
	return action;
}

int WerdnaBattle::pickMage(int group, int level) {
	// CINIT 8: often a lower level; now and then the group loses its
	// highest. Then the first of four that comes up.
	static const uint8 LISTS[7][4] = {
		{ KATINO, HALITO, HALITO, MOGREF },
		{ DILTO, DILTO, SOPIC, SOPIC },
		{ MAHALITO, MOLITO, MAHALITO, MAHALITO },
		{ LAHALITO, DALTO, MORLIS, DALTO },
		{ MADALTO, MAKANITO, MADALTO, MAMORLIS },
		{ LAKANITO, MASOPIC, MASOPIC, MASOPIC },
		{ TILTOWAIT, TILTOWAIT, TILTOWAIT, TILTOWAIT }
	};
	static const uint8 CHANCES[7] = { 50, 50, 50, 60, 60, 90, 100 };

	Group &g = _groups[group];
	while (level > 1 && (int)_dice.roll(100) > 70)
		--level;
	if ((int)_dice.roll(g.aliveCount + 9) == 4)
		--g.enemy.mageSpellLevel;

	if (level < 1 || level > 7)
		return kParry;
	for (int i = 0; i < 4; ++i) {
		if ((int)_dice.roll(100) <= CHANCES[level - 1])
			return LISTS[level - 1][i];
	}
	return kParry;
}

int WerdnaBattle::pickPriest(int group, int level) {
	// CINIT 9: as for mages, but some spells only when Werdna needs them
	static const uint8 CHANCES[7] = { 50, 50, 60, 50, 60, 55, 100 };

	Group &g = _groups[group];
	while (level > 1 && (int)_dice.roll(100) > 70)
		--level;
	if ((int)_dice.roll(g.aliveCount + 9) == 4)
		--g.enemy.priestSpellLevel;
	if (level < 1 || level > 7)
		return kParry;

	const Fighter &w = werdnaFighter();
	const bool hurt = werdnaNeedsHealing(level);
	const int light = _maze.lightDuration;
	const bool bright = _maze.level == 8;
	int spells[4];
	bool usable[4] = { true, true, true, true };

	switch (level) {
	case 1:
		spells[0] = DIOS;
		usable[0] = hurt;
		spells[1] = MILWA;
		usable[1] = light < 15 && !bright;
		spells[2] = BADIOS;
		spells[3] = KALKI;
		break;
	case 2:
		spells[0] = DIOS;
		usable[0] = hurt;
		spells[1] = MONTINO;
		spells[2] = MATU;
		spells[3] = MONTINO;
		break;
	case 3:
		spells[0] = DIOS;
		usable[0] = hurt;
		spells[1] = DIALKO;
		usable[1] = w.status == kStatusAsleep || w.status == kStatusParalysed;
		spells[2] = BAMATU;
		spells[3] = LOMILWA;
		usable[3] = light < 100 && !bright;
		break;
	case 4:
		spells[0] = DIAL;
		usable[0] = hurt;
		spells[1] = LATUMOFIS;
		usable[1] = werdna().poison > 0;
		spells[2] = BADIAL;
		spells[3] = MAPORFIC;
		usable[3] = _maze.acBonus == 0;
		break;
	case 5:
		spells[0] = DIALMA;
		usable[0] = hurt;
		spells[1] = BADI;
		spells[2] = LITOKAN;
		spells[3] = BADIALMA;
		break;
	case 6:
		spells[0] = MADI;
		usable[0] = hurt;
		spells[1] = MABADI;
		spells[2] = LORTO;
		spells[3] = LORTO;
		break;
	default:
		spells[0] = spells[1] = spells[2] = spells[3] = MALIKTO;
		break;
	}

	for (int i = 0; i < 4; ++i) {
		if ((int)_dice.roll(100) <= CHANCES[level - 1] && usable[i])
			return spells[i];
	}
	return kParry;
}

bool WerdnaBattle::werdnaNeedsHealing(int level) {
	// CINIT 10
	const int hp = werdnaFighter().hp, hpMax = werdna().hpMax;
	return hp != hpMax && (hp < 30 || hpMax - hp > level || _dice.roll(4) == 3);
}

void WerdnaBattle::prepareRound() {
	// CINIT 19: poison, Werdna's healing and waking up
	for (int i = 0; i <= kWerdnaPlace; ++i) {
		if (i != kWerdnaPlace && i >= (int)_adventurers.size())
			continue;
		Fighter &f = _groups[0].members[i];
		if (f.status >= kStatusDead)
			continue;

		const Character &c = (i == kWerdnaPlace) ? werdna() : _adventurers[i].c;
		if (c.poison > 0)
			f.hp -= (f.hp > 50) ? f.hp / 10 : c.poison;
		if (i == kWerdnaPlace)
			f.hp += c.healPoints;
		f.hp = MIN<int>(f.hp, c.hpMax);

		int wake = 0;
		if (f.hp <= 0) {
			f.hp = 0;
			f.status = kStatusDead;
		} else if (f.status == kStatusAfraid) {
			wake = 5 * c.level;
		} else if (f.status == kStatusAsleep) {
			wake = 10 * c.level;
		}

		// CINIT 17: Werdna wakes more easily
		if (wake) {
			if (i == kWerdnaPlace)
				wake += 25;
			if ((int)_dice.roll(100) <= MIN(wake, 50))
				f.status = kStatusOk;
		}
	}

	// CINIT 25: silence wears off
	for (int g = 0; g < kGroupCount - 1; ++g) {
		const int count = (g == 0) ? (int)_adventurers.size() : _groups[g].aliveCount;
		for (int i = 0; i < count; ++i) {
			if (_groups[g].members[i].silenced > 0)
				--_groups[g].members[i].silenced;
		}
	}
	if (werdnaFighter().silenced > 0)
		--werdnaFighter().silenced;

	identifyGroups();
	mirrorWerdna();
	sortAdventurers();
	decide();
}

void WerdnaBattle::identifyGroups() {
	// CUTIL 50: each adventurer not lost may tell one of groups 1 to 4,
	// rand % 99 < IQ + piety + level
	for (uint i = 0; i < _adventurers.size(); ++i) {
		if (_groups[0].members[i].status == kStatusLost)
			continue;
		const Character &c = _adventurers[i].c;
		if ((int)_dice.roll(99) < c.attributes[kIQ] + c.attributes[kPiety] + c.level)
			_groups[1 + _dice.roll(4)].identified = true;
	}
}

void WerdnaBattle::runRound(Common::Array<Common::String> &lines) {
	_lines = &lines;

	// Werdna's spell is paid for now, cast or not; an item may change
	// (CUTIL 47)
	const Fighter &w = werdnaFighter();
	if (w.action > 0 && w.initiative > 0 && _itemSlot < 0)
		Spells::spend(werdna(), w.action);
	if (_itemSlot >= 0 && _itemSlot < werdna().itemCount && _itemBreaksTo >= 0) {
		ItemSlot &slot = werdna().items[_itemSlot];
		slot.id = _itemBreaksTo;
		slot.identified = false;
	}

	adventurersChoose();
	monstersChoose();

	_step = 1;
	_stepGroup = 0;
	_stepIndex = 0;
	continueRound();
	_lines = nullptr;
}

void WerdnaBattle::continueRound() {
	// COMBAT 7: ten steps; the adventurers and Werdna first, then the monsters
	for (; _step <= 10; ++_step, _stepGroup = 0) {
		for (; _stepGroup < kGroupCount; ++_stepGroup, _stepIndex = 0) {
			const int gi = _stepGroup;
			if (gi > 0 && _groups[gi].monsterId < 0)
				continue;

			for (; _stepIndex < kMaxInGroup; ++_stepIndex) {
				const int i = _stepIndex;
				if (gi == 0 ? (i != kWerdnaPlace && i >= _groups[0].aliveCount) : i >= _groups[gi].aliveCount)
					continue;
				const Fighter &f = _groups[gi].members[i];
				if (f.status != kStatusOk || f.initiative != _step)
					continue;

				if (f.action > 0)
					castSpell(gi, i);
				else if (f.action == kFight && gi > 0)
					monsterAttacks(gi, i);
				else if (f.action == kFight && i == kWerdnaPlace)
					werdnaAttacks();
				else if (f.action == kFight)
					adventurerAttacks(i);
				else if (gi > 0 && f.action == kBreathe)
					breathe(gi, i);
				else if (gi > 0 && f.action == kCallHelp)
					callForHelp(gi, i);
				else if (gi > 0 && f.action == kRun)
					runAway(gi, i);
				else if (gi == 0 && f.action == kDispel)
					dispel(i);
				else if (gi == 0 && f.action == kSteal)
					steal(i);
				else if (gi == 0 && f.action == kHawkwindActs)
					hawkwindActs();

				// The gods offer their boons: the round waits for the choice
				if (!_boons.empty()) {
					++_stepIndex;
					return;
				}
			}
		}
	}

	endRound();
}

void WerdnaBattle::endRound() {
	// A surprise lasts one round
	_surprise = kNoSurprise;
	updateGroups();
	sortAdventurers();
	decide();
}

void WerdnaBattle::chooseBoon(uint which, Common::Array<Common::String> &lines) {
	if (_boons.empty())
		return;
	const int boon = _boons[MIN<uint>(which, _boons.size() - 1)];
	_boons.clear();
	_lines = &lines;

	// CASTASPE 10-16: for Werdna's side, or against the adventurers
	Group &adventurers = _groups[0];
	switch (boon) {
	case kBoonCure:
		for (int g = 1; g < kGroupCount; ++g) {
			for (int i = 0; i < _groups[g].aliveCount; ++i) {
				if (_groups[g].members[i].status < kStatusDead)
					_groups[g].members[i].status = kStatusOk;
			}
		}
		werdnaFighter().status = kStatusOk;
		break;
	case kBoonSilence:
		for (int i = 0; i < adventurers.aliveCount; ++i)
			adventurers.members[i].silenced += 5 + _dice.roll(5);
		break;
	case kBoonAugment:
		for (int i = 0; i < adventurers.aliveCount; ++i)
			adventurers.members[i].level = 1;
		adventurers.enemy.magicResistance = 0;
		break;
	case kBoonTeleport:
		for (int i = 0; i < adventurers.aliveCount; ++i) {
			adventurers.members[i].status = kStatusDead;
			adventurers.members[i].hp = 0;
		}
		break;
	case kBoonProtect:
		for (int g = 1; g < kGroupCount; ++g)
			_groups[g].enemy.armorClass = -10;
		werdna().armorClass = -10;
		break;
	case kBoonRaise:
		for (int g = 1; g < kGroupCount; ++g) {
			for (int i = 0; i < _groups[g].aliveCount; ++i) {
				if (_groups[g].members[i].status != kStatusLost)
					_groups[g].members[i].status = kStatusOk;
			}
		}
		// fall through: and Werdna is healed
	case kBoonHeal:
		werdnaFighter().hp = werdna().hpMax;
		break;
	default:
		break;
	}

	continueRound();
	_lines = nullptr;
}

void WerdnaBattle::adventurerAttacks(int index) {
	// SWINGASW 18
	const Character &c = _adventurers[index].c;
	const int gi = _groups[0].members[index].target;
	if (gi < 1 || gi >= kGroupCount || _groups[gi].aliveCount == 0)
		return;

	const Group &g = _groups[gi];
	const bool atWerdna = g.monsterId < 0;
	Fighter &victim = atWerdna ? werdnaFighter() : _groups[gi].members[index % g.aliveCount];
	if (victim.status >= kStatusDead)
		return;

	// Werdna counts as group 0 for how far back he stands
	int need = 21 - g.enemy.armorClass - c.hitBonus + _maze.acBonus + victim.acModifier + (atWerdna ? 0 : gi);
	if (victim.action == kParry)
		need += 2;
	need = CLIP(need, 1, 19);

	// One die of the size in word 65 for each blow
	int hits = 0, damage = 0;
	for (int i = 0; i < c.swingCount; ++i) {
		if ((int)_dice.roll(20) >= need) {
			damage += 1 + (c.maxLevel > 0 ? _dice.roll(c.maxLevel) : 0);
			++hits;
		}
	}
	if (victim.status == kStatusAsleep)
		damage *= 2;
	if (!atWerdna && ((c.doubleDamageVs >> g.enemy.monsterClass) & 1))
		damage *= 2;
	// Global 70, from Werdna's items, cuts the blows at him by that much
	// in a hundred; what comes to nothing reads as a miss
	if (atWerdna)
		damage = damage * (100 - _game.global(70)) / 100;

	const Common::String verb = _messages.get(kMsgPartyVerbs + _dice.roll(5));
	const uint message = !damage ? kMsgMisses : (hits == 1 ? kMsgHitsOnce : kMsgHitsTimes);
	const Common::String victimName = monsterName(gi);
	say(format(message, c.name, verb, victimName, hits, damage));

	victim.hp -= damage;
	uint killed = atWerdna ? kMsgYouAreKilled : kMsgIsKilled;
	if (c.criticalHits && damage > 0 && (int)_dice.roll(100) < MIN(c.level * 2, 50) &&
			(int)_dice.roll(35) > g.enemy.hitDice.count + 10) {
		killed = atWerdna ? kMsgYouAreDecapitated : kMsgDecapitated;
		victim.hp = 0;
	}
	if (victim.hp <= 0) {
		victim.hp = 0;
		victim.status = kStatusDead;
		say(format(killed, victimName));
	}
}

void WerdnaBattle::werdnaAttacks() {
	// SWINGASW 18, Werdna's part: the adventurer's word 19 stands for armour
	const Character &w = werdna();
	const int target = werdnaFighter().target;
	if (target < 0 || target >= (int)_adventurers.size())
		return;

	const Character &c = _adventurers[target].c;
	Fighter &victim = _groups[0].members[target];
	if (victim.status >= kStatusDead)
		return;

	int need = 21 - c.age - w.hitBonus + victim.acModifier;
	if (victim.action == kParry)
		need += 2;
	need = isHawkwind(target) ? kNeverHits : CLIP(need, 1, 19);

	int hits = 0, damage = 0;
	for (int i = 0; i < w.swingCount; ++i) {
		if ((int)_dice.roll(20) >= need) {
			damage += rollDice(w.damage);
			++hits;
		}
	}
	if (victim.status == kStatusAsleep)
		damage *= 2;

	const uint message = !hits ? kMsgYouMiss : (hits == 1 ? kMsgYouHitOnce : kMsgYouHitTimes);
	say(format(message, _messages.get(kMsgYou), _messages.get(kMsgAttack), c.name, hits, damage));

	victim.hp -= damage;
	uint killed = kMsgIsKilled;
	if (w.criticalHits && damage > 0 && (int)_dice.roll(100) < MIN(w.level * 2 + 25, 50)) {
		killed = kMsgDecapitated;
		victim.hp = 0;
	}
	if (victim.hp <= 0) {
		victim.hp = 0;
		victim.status = kStatusDead;
		say(format(killed, c.name));
	}
}

void WerdnaBattle::monsterAttacks(int gi, int index) {
	// SWINGASW 11
	const Group &g = _groups[gi];
	const int target = g.members[index].target;
	if (target < 0 || target >= (int)_adventurers.size())
		return;

	const Character &c = _adventurers[target].c;
	Fighter &victim = _groups[0].members[target];
	if (victim.status >= kStatusDead)
		return;

	// SWINGASW 15: the verbs go by the kind of monster
	uint verbs = kMsgPartyVerbs;
	switch (g.enemy.monsterClass) {
	case 6:
	case 8:
	case 12:
	case 13:
		verbs = kMsgMonsterVerbs;
		break;
	case 7:
	case 9:
		verbs = (_dice.roll(2) == 1) ? kMsgMonsterVerbs : kMsgPartyVerbs;
		break;
	default:
		break;
	}
	const Common::String verb = _messages.get(verbs + _dice.roll(5));

	int need = 20 - c.age - g.enemy.hitDice.count + victim.acModifier;
	if (victim.action == kParry)
		need += 2;
	need = CLIP(need, 1, 19);
	// Only a dink can reach Lord Hawkwind, and its stab is his end
	const bool hawkwind = isHawkwind(target);
	if (hawkwind && g.monsterId != 0)
		need = kNeverHits;

	int hits = 0, damage = 0;
	for (int i = 0; i < MIN<int>(g.enemy.attackCount, Monster::kMaxAttacks); ++i) {
		if ((int)_dice.roll(20) >= need) {
			damage += rollDice(g.enemy.attackDamage[i]);
			++hits;
		}
	}
	if (victim.status == kStatusAsleep)
		damage *= 2;
	if (hawkwind && damage > 0)
		damage = kDinkStab;

	const uint message = !hits ? kMsgMisses : (hits == 1 ? kMsgHitsOnce : kMsgHitsTimes);
	say(format(message, withArticle(kMsgAttacker, monsterName(gi)), verb, c.name, hits, damage));

	if (damage > 0) {
		hitEffects(gi, target);
		victim.hp -= damage;
		if (victim.hp <= 0) {
			victim.hp = 0;
			victim.status = kStatusDead;
			say(format(kMsgIsKilled, c.name));
			if (damage == kDinkStab) {
				for (uint line = 0; line < 4; ++line)
					say(_messages.get(kMsgHawkwindFalls + line));
			}
		}
	}
}

void WerdnaBattle::hawkwindActs() {
	// SWINGASW 27: a line for each round, the last one Werdna's end
	const int turn = CLIP(_hawkwindTurn, 1, (int)kHawkwindLastTurn);
	say(format(kMsgHawkwindDoes, _messages.get(kMsgHawkwindDoes + turn)));
	if (turn == kHawkwindLastTurn)
		spellKill(0, kWerdnaPlace);
}

bool WerdnaBattle::heraldCalls() const {
	if (_outcome != kVictory)
		return false;
	for (uint i = 0; i < _adventurers.size(); ++i) {
		if (_adventurers[i].number == kCharHerald)
			return true;
	}
	return false;
}

void WerdnaBattle::hitEffects(int gi, int target) {
	// SWINGASW 12
	const Monster &m = _groups[gi].enemy;
	if (m.flags & Monster::kPoisons)
		touch(gi, target, kTouchPoison, 0, kResistPoison, kMsgPoisoned);
	if (m.flags & Monster::kParalyses)
		touch(gi, target, kTouchParalyse, 0, 0, kMsgParalysed);
	if (m.flags & Monster::kStones)
		touch(gi, target, kTouchStone, 1, kResistStone, kMsgStoned);
	if (m.levelDrain > 0)
		drainLevels(gi, target);
	if (m.flags & Monster::kKillsOutright)
		touch(gi, target, kTouchDecapitate, 0, 0, kMsgDecapitatedWord);
}

void WerdnaBattle::touch(int gi, int target, int effect, int save, int resistBit, uint word) {
	// SWINGASW 14: a saving throw, then a chance by level for the
	// beheading, and what the adventurer withstands
	const Character &c = _adventurers[target].c;
	Fighter &victim = _groups[0].members[target];
	if ((int)_dice.roll(20) > c.savingThrows[save])
		return;
	if (effect == kTouchDecapitate &&
			(int)_dice.roll(100) > MIN(_groups[gi].enemy.hitDice.count * 2, 50))
		return;
	if (resistBit > 0 && ((c.resist >> resistBit) & 1))
		return;
	if (victim.status >= kStatusDead)
		return;

	say(aboutWord(kMsgIsWord, kMsgYouAre, 0, target, word));
	switch (effect) {
	case kTouchStone:
		victim.status = MAX<int16>(victim.status, kStatusStoned);
		break;
	case kTouchPoison:
		*poisonOf(target) = 1;
		break;
	case kTouchParalyse:
		victim.status = MAX<int16>(victim.status, kStatusParalysed);
		break;
	default:
		spellKill(0, target);
		break;
	}
}

void WerdnaBattle::drainLevels(int gi, int target) {
	// SWINGASW 13: the levels are not taken, but half the hit points are
	const Character &c = _adventurers[target].c;
	if ((c.resist >> kResistDrain) & 1)
		return;
	Fighter &victim = _groups[0].members[target];
	victim.hp = 1 + victim.hp / 2;

	const int levels = _groups[gi].enemy.levelDrain;
	say(format(levels == 1 ? kMsgDrainedOne : kMsgDrained, c.name, Common::String(), Common::String(), levels));
}

void WerdnaBattle::breathe(int gi, int index) {
	// CASTASPE 35: half the breather's hit points at each adventurer,
	// halved by a saving throw and again by withstanding the element
	const Monster &m = _groups[gi].enemy;
	const int hp = _groups[gi].members[index].hp;
	say(format(kMsgBreathes, withArticle(kMsgBreather, monsterName(gi))));

	_casterGroup = gi;
	_casterIndex = index;
	for (uint i = 0; i < _adventurers.size(); ++i) {
		if (_groups[0].members[i].status >= kStatusDead)
			continue;
		const Character &c = _adventurers[i].c;
		int damage = hp / 2;
		if ((int)_dice.roll(20) >= c.savingThrows[kSaveBreath])
			damage /= 2;
		if ((c.resist >> m.breathType) & 1)
			damage /= 2;
		spellDamage(0, i, isHawkwind(i) ? 0 : MAX(damage, 1));
	}
}

void WerdnaBattle::callForHelp(int gi, int index) {
	// SWINGASW 20, 21: the stronger the monster, the likelier
	Group &g = _groups[gi];
	const Common::String caller = withArticle(kMsgCaller, monsterName(gi));
	if (g.aliveCount >= kMaxInGroup || (int)_dice.roll(200) > 50 + 6 * g.enemy.hitDice.count) {
		say(format(kMsgNoHelpComes, caller));
		return;
	}

	// The group is as new, but keeps some of the spell levels it used up
	const int mage = g.enemy.mageSpellLevel, priest = g.enemy.priestSpellLevel;
	g.enemy = _monsters[g.monsterId];
	if (priest < g.enemy.priestSpellLevel)
		g.enemy.priestSpellLevel = 1 + (g.enemy.priestSpellLevel + priest) / 2;
	if (mage < g.enemy.mageSpellLevel)
		g.enemy.mageSpellLevel = 1 + (g.enemy.mageSpellLevel + mage) / 2;

	Fighter &f = g.members[g.aliveCount];
	f.target = 0;
	f.action = kParry;
	f.initiative = -1;
	f.hp = rollDice(g.enemy.hitDice);
	f.acModifier = 0;
	f.level = g.enemy.hitDice.count;
	f.status = kStatusOk;
	f.silenced = g.members[index].silenced;
	++g.aliveCount;
	++g.startCount;
	say(format(kMsgHelpComes, caller));
}

void WerdnaBattle::runAway(int gi, int index) {
	// SWINGASW 22
	say(format(kMsgRunsAway, withArticle(kMsgRunner, monsterName(gi))));
	Fighter &f = _groups[gi].members[index];
	f.hp = 0;
	f.status = kStatusLost;
}

void WerdnaBattle::dispel(int index) {
	// SWINGASW 23: harder against high levels, and for bishops and lords
	const Character &c = _adventurers[index].c;
	const int gi = _groups[0].members[index].target;
	if (gi < 1 || gi >= kGroupCount || _groups[gi].monsterId < 0)
		return;
	Group &g = _groups[gi];

	int chance = 50 + 5 * c.level - 10 * g.enemy.hitDice.count;
	if (c.classType == kClassBishop)
		chance -= 20;
	else if (c.classType == kClassLord)
		chance -= 40;
	chance = MAX(chance, 5);

	int count = 0;
	for (int i = 0; i < g.aliveCount; ++i) {
		if (g.members[i].status == kStatusOk && (int)_dice.roll(100) < chance &&
				g.enemy.monsterClass == kClassUndead) {
			++count;
			spellKill(gi, i);
		}
	}
	const uint message = !count ? kMsgDispelFails : (count == 1 ? kMsgDispelsOne : kMsgDispels);
	say(format(message, c.name, Common::String(), Common::String(), count));
}

void WerdnaBattle::steal(int index) {
	// SWINGASW 24, 26: an item Werdna does not wear, and the thief is off.
	// The original leaves item 0 in its place; here the place is freed.
	Character &w = werdna();
	Adventurer &thief = _adventurers[index];
	if (w.itemCount > 0) {
		const int slot = _dice.roll(w.itemCount);
		if (w.items[slot].id != 0 && !w.items[slot].equipped) {
			w.removeItem(slot);
			_groups[0].members[index].status = kStatusLost;
			thief.c.status = kStatusLost;
			say(format(kMsgSteals, thief.c.name));
			return;
		}
	}
	say(format(kMsgStealFails, thief.c.name));
}

bool WerdnaBattle::validTarget(int group, int index) const {
	return group >= 0 && group < kGroupCount && index >= 0 && index < kMaxInGroup;
}

int WerdnaBattle::aliveIn(int group) const {
	return (group >= 0 && group < kGroupCount) ? _groups[group].aliveCount : 0;
}

Common::String WerdnaBattle::fighterName(int group, int index) const {
	if (group != 0)
		return monsterName(group);
	if (index == kWerdnaPlace)
		return _messages.get(kMsgYou);
	return (index >= 0 && index < (int)_adventurers.size()) ? _adventurers[index].c.name : Common::String();
}

Common::String WerdnaBattle::about(uint other, uint werdnaMessage, int group, int index,
		const Common::String &what, int number) const {
	return format(isWerdna(group, index) ? werdnaMessage : other, fighterName(group, index), what,
		Common::String(), number);
}

Common::String WerdnaBattle::aboutWord(uint other, uint werdnaMessage, int group, int index, uint word) const {
	const Common::String &text = _messages.get(isWerdna(group, index) ? werdnaMessage : other);
	Common::String line;
	for (uint i = 0; i < text.size(); ++i) {
		if (text[i] == '^')
			line += fighterName(group, index);
		else if (text[i] == '&')
			line += _messages.get(word);
		else
			line += text[i];
	}
	return line;
}

int16 *WerdnaBattle::poisonOf(int index) {
	if (index == kWerdnaPlace)
		return &werdna().poison;
	return (index >= 0 && index < (int)_adventurers.size()) ? &_adventurers[index].c.poison : nullptr;
}

int WerdnaBattle::hpMaxOf(int index) const {
	if (index == kWerdnaPlace)
		return werdna().hpMax;
	return (index >= 0 && index < (int)_adventurers.size()) ? _adventurers[index].c.hpMax : 0;
}

int WerdnaBattle::levelOf(int index) const {
	if (index == kWerdnaPlace)
		return werdna().level;
	return (index >= 0 && index < (int)_adventurers.size()) ? _adventurers[index].c.level : 0;
}

void WerdnaBattle::castSpell(int gi, int index) {
	// CASTASPE 1
	const Fighter &f = _groups[gi].members[index];
	const int spell = f.action;
	if (spell < 1 || spell > kSpellCount)
		return;
	const Common::String what = Spells::name(_messages, spell);

	if (f.silenced > 0) {
		say(about(kMsgCannotSpeak, kMsgYouCannotSpeak, gi, index, what));
		return;
	}
	if (_maze.spellsFizzle) {
		say(about(kMsgFizzles, kMsgYouFizzle, gi, index, what));
		return;
	}
	if (gi == 0)
		say(about(kMsgCasts, kMsgYouCast, gi, index, what));
	else
		say(format(kMsgCasts, withArticle(kMsgCaster, monsterName(gi)), what));

	// An adventurer aims at a group, and at the monster of it opposite;
	// Werdna and the monsters at an adventurer, or at all of them
	_casterGroup = gi;
	_casterIndex = index;
	int targetGroup = 0, targetIndex = f.target;
	if (gi == 0 && index != kWerdnaPlace) {
		_casterLevel = _adventurers[index].c.level;
		targetGroup = f.target;
		targetIndex = 0;
		if (aliveIn(targetGroup) > 0)
			targetIndex = index % aliveIn(targetGroup);
	} else if (gi == 0) {
		// Werdna: an adventurer at random, past the dead, if none was named
		_casterLevel = werdna().level;
		const int count = _adventurers.size();
		if (targetIndex != kWerdnaPlace && (targetIndex < 0 || targetIndex >= count) && count > 0) {
			targetIndex = _dice.roll(count);
			for (int n = 0; n < count; ++n) {
				if (_groups[0].members[targetIndex].status >= kStatusDead)
					targetIndex = (targetIndex + 1) % count;
			}
		}
		// CASTASPE 36
		if (isHawkwind(targetIndex)) {
			say(_messages.get(kMsgNoticethNot));
			return;
		}
	} else {
		_casterLevel = f.level;
	}

	castPriest(spell, targetGroup, targetIndex);
	castMage(spell, targetGroup, targetIndex);
}

void WerdnaBattle::castMage(int spell, int tg, int tm) {
	// CASTASPE 33
	const int last = (int)_adventurers.size() - 1;
	const bool byAdventurer = _casterGroup == 0 && _casterIndex != kWerdnaPlace;

	switch (spell) {
	case HALITO:
		spellDamageDice(tg, tm, 1, 8);
		break;
	case MOGREF:
		adjustAC(0, 2, _casterIndex, _casterIndex);
		break;
	case KATINO:
		katino(tg);
		break;
	case DILTO:
		adjustAC(tg, -2, 0, aliveIn(tg) - 1);
		break;
	case SOPIC:
		adjustAC(0, 4, _casterIndex, _casterIndex);
		break;
	case MAHALITO:
		spellDamageGroup(tg, 4, 6, kElementFire);
		break;
	case MOLITO:
		spellDamageGroup(tg, 3, 6, 0);
		break;
	case MORLIS:
		adjustAC(tg, -3, 0, aliveIn(tg) - 1);
		break;
	case DALTO:
		spellDamageGroup(tg, 6, 6, kElementCold);
		break;
	case LAHALITO:
		spellDamageGroup(tg, 6, 6, kElementFire);
		break;
	case MAMORLIS:
		if (byAdventurer) {
			for (int g = 1; g < kGroupCount; ++g)
				adjustAC(g, -4, 0, aliveIn(g) - 1);
		} else {
			adjustAC(0, -4, 0, aliveIn(0) - 1);
		}
		break;
	case MAKANITO:
		deathSpell(false, tg);
		break;
	case MADALTO:
		spellDamageGroup(tg, 8, 8, kElementCold);
		break;
	case LAKANITO:
		deathSpell(true, tg);
		break;
	case ZILWAN:
		if (tg >= 0 && tg < kGroupCount && _groups[tg].enemy.monsterClass == kClassUndead)
			spellDamageDice(tg, tm, 10, 200);
		break;
	case MASOPIC:
		if (_casterIndex != kWerdnaPlace)
			adjustAC(0, 4, 0, last);
		else
			adjustAC(0, 4, kWerdnaPlace, kWerdnaPlace);
		break;
	case HAMAN:
	case MAHAMAN:
		castWish(spell);
		break;
	case MALOR:
		banish();
		break;
	case TILTOWAIT:
		if (byAdventurer) {
			for (int g = 1; g < kGroupCount; ++g)
				spellDamageGroup(g, 10, 15, 0);
		} else {
			spellDamageGroup(0, 10, 15, 0);
		}
		break;
	default:
		break;
	}
}

void WerdnaBattle::castPriest(int spell, int tg, int tm) {
	// CASTASPE 32. A spell for one person carries the adventurer in the
	// place of the group.
	const int last = (int)_adventurers.size() - 1;
	const bool byAdventurer = _casterGroup == 0 && _casterIndex != kWerdnaPlace;

	switch (spell) {
	case KALKI:
		adjustAC(0, 1, 0, last);
		break;
	case DIOS:
		heal(0, tg, 1, 8);
		break;
	case BADIOS:
		spellDamageDice(tg, tm, 1, 8);
		break;
	case MILWA:
		_maze.lightDuration += 30 + _dice.roll(15);
		break;
	case PORFIC:
		adjustAC(0, 4, _casterIndex, _casterIndex);
		break;
	case MATU:
		adjustAC(0, 2, 0, last);
		break;
	case MANIFO:
		for (int i = 0; i < aliveIn(tg); ++i) {
			const Fighter &f = _groups[tg].members[i];
			if (f.status < kStatusAsleep)
				statusAttack(tg, i, 50 - 5 * (f.level - _casterLevel), kMsgHeld, kEffectSleep);
		}
		break;
	case MONTINO:
		for (int i = 0; i < aliveIn(tg); ++i)
			statusAttack(tg, i, 40 - 5 * (_groups[tg].members[i].level - _casterLevel), kMsgSilenced, kEffectSilence);
		break;
	case LOMILWA:
		_maze.lightDuration = 10000;
		break;
	case DIALKO: {
		// The monsters cure Werdna
		const int m = (_casterGroup != 0) ? (int)kWerdnaPlace : tg;
		if (!validTarget(0, m))
			break;
		Fighter &f = _groups[0].members[m];
		const bool cured = f.status == kStatusParalysed || f.status == kStatusAsleep;
		if (cured)
			f.status = kStatusOk;
		say(cured ? about(kMsgCured, kMsgYouAreCured, 0, m) : about(kMsgNotCured, kMsgYouAreNotCured, 0, m));
		break;
	}
	case LATUMAPIC:
		for (int g = 1; g < kGroupCount; ++g)
			_groups[g].identified = true;
		_maze.monstersIdentified = 0x7fff;
		break;
	case BAMATU:
		adjustAC(0, 4, 0, last);
		break;
	case DIAL:
		heal(0, tg, 2, 8);
		break;
	case BADIAL:
		spellDamageDice(tg, tm, 2, 8);
		break;
	case LATUMOFIS: {
		const int m = (_casterGroup != 0) ? (int)kWerdnaPlace : tg;
		int16 *poison = poisonOf(m);
		if (!poison)
			break;
		say(about(kMsgCured, kMsgYouAreCured, 0, m));
		*poison = 0;
		break;
	}
	case MAPORFIC:
		_maze.acBonus = 2;
		break;
	case DIALMA:
		heal(0, tg, 3, 8);
		break;
	case BADIALMA:
		spellDamageDice(tg, tm, 3, 8);
		break;
	case LITOKAN:
		spellDamageGroup(tg, 3, 8, kElementFire);
		break;
	case KANDI:
	case DI:
	case KADORTO:
		say(_messages.get(kMsgDoesNotWork));
		break;
	case BADI:
		badi(tg, tm);
		break;
	case LORTO:
		spellDamageGroup(tg, 6, 6, 0);
		break;
	case MADI: {
		// The monsters, and Werdna himself, heal Werdna
		const int m = (_casterGroup != 0 || _casterIndex == kWerdnaPlace) ? (int)kWerdnaPlace : tg;
		if (!validTarget(0, m) || !hpMaxOf(m))
			break;
		Fighter &f = _groups[0].members[m];
		if (f.status < kStatusDead) {
			f.hp = hpMaxOf(m);
			f.status = kStatusOk;
			*poisonOf(m) = 0;
			heal(0, m, 1, 1);
		}
		break;
	}
	case MABADI:
		// Leaves the victim with one to eight hit points
		if (validTarget(tg, tm))
			spellDamage(tg, tm, _groups[tg].members[tm].hp - (int)_dice.roll(8) - 1);
		break;
	case LOKTOFEIT:
		banish();
		break;
	case MALIKTO:
		if (byAdventurer) {
			for (int g = 1; g < kGroupCount; ++g)
				spellDamageGroup(g, 12, 6, 0);
		} else {
			spellDamageGroup(0, 12, 6, 0);
		}
		break;
	default:
		break;
	}
}

void WerdnaBattle::redirect(int &group, int &index, bool keep) const {
	// CASTASPE 5: what an adventurer aims at Werdna's group, and what the
	// monsters cast for their own side unless it is kept, goes to Werdna
	if (_casterGroup == 0 && (_casterIndex == kWerdnaPlace ||
			(group >= 0 && group < kGroupCount && (group == 0 || _groups[group].monsterId >= 0))))
		return;
	if (_casterGroup != 0 && keep)
		return;
	group = 0;
	index = kWerdnaPlace;
}

bool WerdnaBattle::spellMisses(int group, int index) {
	// CASTASPE 6: nothing more befalls the dead; monsters may resist
	if (_groups[group].members[index].status >= kStatusDead)
		return true;
	if (group >= 1 && (int)_dice.roll(100) < _groups[group].enemy.magicResistance) {
		say(format(kMsgResists, fighterName(group, index)));
		return true;
	}
	return false;
}

void WerdnaBattle::spellKill(int group, int index) {
	Fighter &f = _groups[group].members[index];
	f.hp = 0;
	if (f.status < kStatusDead)
		f.status = kStatusDead;
}

void WerdnaBattle::spellDamage(int group, int index, int damage) {
	// CASTASPE 7
	redirect(group, index, true);
	if (!validTarget(group, index) || spellMisses(group, index))
		return;

	// Werdna's items: global 69 cuts what hits him by that much in a
	// hundred, 2036[19] adds to what he casts
	damage = MAX(damage, 0);
	if (group == 0 && index == kWerdnaPlace && _game.global(69) > 0)
		damage = damage * (100 - _game.global(69)) / 100;
	if (_casterGroup == 0 && _casterIndex == kWerdnaPlace && _game.flag(19) != 0)
		damage = damage * (100 + _game.flag(19)) / 100;

	Fighter &f = _groups[group].members[index];
	f.hp -= damage;
	if (f.hp <= 0) {
		spellKill(group, index);
		say(about(kMsgSpellKilled, kMsgYouAreKilled, group, index));
	} else {
		say(about(kMsgTakesDamage, kMsgYouTake, group, index, Common::String(), damage));
	}
}

void WerdnaBattle::spellDamageDice(int group, int index, int count, int sides) {
	// CASTASPE 18, 21
	const Dice3 dice = { (int16)count, (int16)sides, 0 };
	spellDamage(group, index, rollDice(dice));
}

void WerdnaBattle::spellDamageGroup(int group, int count, int sides, int element) {
	// CASTASPE 26: half the dice against one who withstands the kind
	for (int i = 0; i < aliveIn(group); ++i) {
		uint resist = _groups[group].enemy.elementResist;
		if (group == 0)
			resist = (i < (int)_adventurers.size()) ? _adventurers[i].c.resist : 0;
		if ((resist >> element) & 1)
			spellDamageDice(group, i, count / 2 + 1, sides);
		else
			spellDamageDice(group, i, count, sides);
	}
}

void WerdnaBattle::statusAttack(int group, int index, int chance, uint word, int effect) {
	// CASTASPE 17: unlike the earlier games, the chance is that it works
	redirect(group, index, true);
	if (!validTarget(group, index) || spellMisses(group, index))
		return;

	chance = (chance == kNoTarget) ? 0 : MAX(chance, 5);
	bool works = false;
	if ((int)_dice.roll(100) < chance) {
		Fighter &f = _groups[group].members[index];
		switch (effect) {
		case kEffectSleep:
			if (f.status >= kStatusAsleep)
				return;
			f.status = kStatusAsleep;
			break;
		case kEffectSilence:
			f.silenced = _dice.roll(4) + 2;
			break;
		default:
			if (f.status >= kStatusDead)
				return;
			spellKill(group, index);
			break;
		}
		works = true;
	}
	say(works ? aboutWord(kMsgIs, kMsgYouAre, group, index, word) :
		aboutWord(kMsgIsNot, kMsgYouAreNot, group, index, word));
}

void WerdnaBattle::adjustAC(int group, int by, int first, int last) {
	// CASTASPE 19: what helps, the monsters cast for Werdna
	redirect(group, first, by < 0);
	if (group < 0 || group >= kGroupCount || first < 0)
		return;
	if (first > last)
		last = first;
	for (int i = first; i <= last && i < kMaxInGroup; ++i)
		_groups[group].members[i].acModifier += by;
}

void WerdnaBattle::heal(int group, int index, int count, int sides) {
	// CASTASPE 20: Werdna heals himself, the monsters heal Werdna
	if (isWerdna(_casterGroup, _casterIndex)) {
		group = 0;
		index = kWerdnaPlace;
	} else {
		redirect(group, index, false);
	}
	if (group != 0 || !validTarget(group, index) || !hpMaxOf(index))
		return;

	Fighter &f = _groups[0].members[index];
	if (f.status >= kStatusDead || f.hp <= 0)
		return;

	const Dice3 dice = { (int16)count, (int16)sides, 0 };
	const int amount = rollDice(dice);
	const int hpMax = hpMaxOf(index);
	f.hp = MIN(f.hp + amount, hpMax);
	if (f.hp == hpMax)
		say(about(kMsgHealed, kMsgYouAreHealed, 0, index));
	else
		say(format(amount == 1 ? kMsgRestoredOne : kMsgRestored, fighterName(0, index),
			Common::String(), Common::String(), amount));
}

void WerdnaBattle::katino(int group) {
	// CASTASPE 25: monsters that cannot sleep hardly ever do
	for (int i = 0; i < aliveIn(group); ++i) {
		const Fighter &f = _groups[group].members[i];
		if (f.status >= kStatusAsleep)
			continue;
		int chance = 50 - 5 * (f.level - _casterLevel);
		if (group != 0 && !(_groups[group].enemy.flags & Monster::kCanSleep))
			chance -= 100;
		statusAttack(group, i, chance, kMsgSlept, kEffectSleep);
	}
}

void WerdnaBattle::badi(int group, int index) {
	// CASTASPE 24: Werdna's is surer, up to three times in four
	redirect(group, index, true);
	if (!validTarget(group, index) || _groups[group].members[index].status >= kStatusDead)
		return;

	int chance = 50 - 5 * (_groups[group].members[index].level - _casterLevel);
	if (isWerdna(_casterGroup, _casterIndex))
		chance += 50;
	statusAttack(group, index, MIN(chance, 75), kMsgSlain, kEffectDeath);
}

void WerdnaBattle::deathSpell(bool lakanito, int targetGroup) {
	// CASTASPE 27: an adventurer's MAKANITO strikes every group
	if (_casterGroup == 0 && _casterIndex != kWerdnaPlace) {
		if (lakanito) {
			deathSpellGroup(targetGroup, true);
		} else {
			for (int g = 1; g < kGroupCount; ++g)
				deathSpellGroup(g, false);
		}
	} else {
		deathSpellGroup(0, lakanito);
	}
}

void WerdnaBattle::deathSpellGroup(int group, bool lakanito) {
	// CASTASPE 28-30: the living below level 8 (16 for LAKANITO) die,
	// the others one time in twenty
	for (int i = 0; i < aliveIn(group); ++i) {
		int g = group, m = i;
		redirect(g, m, true);
		if (!validTarget(g, m) || (g != 0 && _groups[g].enemy.monsterClass == kClassUndead))
			continue;
		const int level = (g == 0) ? levelOf(m) : _groups[g].enemy.hitDice.count;
		int chance = level < (lakanito ? 16 : 8) ? 100 : 5;
		// 2036[9], item power 42: fresh air keeps Werdna alive
		if (g == 0 && m == kWerdnaPlace && _game.flag(9) == 1)
			chance = kNoTarget;
		statusAttack(g, m, chance, kMsgSlain, kEffectDeath);
	}
}

void WerdnaBattle::banish() {
	// CASTASPE 31: MALOR and LOKTOFEIT, whoever casts them, take all the
	// adventurers away one time in four
	if ((int)_dice.roll(100) > 25)
		return;
	for (uint i = 0; i < _adventurers.size(); ++i)
		_groups[0].members[i].status = kStatusLost;
}

void WerdnaBattle::castWish(int spell) {
	// CASTASPE 9: it costs Werdna a level, which the pentagram gives back
	Character &w = werdna();
	if (!isWerdna(_casterGroup, _casterIndex) || w.level < 13) {
		say(_messages.get(kMsgGodsDoNotHear));
		return;
	}
	--w.level;

	// Three boons; HAMAN draws from the first four, though one already
	// drawn moves on to the next free one, past them if need be
	bool drawn[kBoonCount] = {};
	for (int n = 0; n < 3; ++n) {
		int b = _dice.roll(spell == MAHAMAN ? 7 : 4);
		while (drawn[b])
			b = (b + 1) % kBoonCount;
		drawn[b] = true;
	}
	_boons.clear();
	for (int b = 0; b < kBoonCount; ++b) {
		if (drawn[b])
			_boons.push_back(b);
	}
}

void WerdnaBattle::mirrorWerdna() {
	// Werdna's group shows him as he is
	for (int g = 1; g < kGroupCount; ++g) {
		if (_groups[g].monsterId < 0 && _groups[g].aliveCount > 0) {
			_groups[g].members[0].hp = werdnaFighter().hp;
			_groups[g].members[0].status = werdnaFighter().status;
		}
	}
}

void WerdnaBattle::updateGroups() {
	mirrorWerdna();

	for (int gi = 1; gi < kGroupCount; ++gi) {
		Group &g = _groups[gi];
		if (g.monsterId < 0)
			continue;

		// The fallen are cleared away and the others close up
		int kept = 0;
		for (int i = 0; i < g.aliveCount; ++i) {
			if (g.members[i].status < kStatusDead && g.members[i].hp > 0)
				g.members[kept++] = g.members[i];
		}
		g.aliveCount = kept;

		for (int i = 0; i < kept; ++i) {
			Fighter &f = g.members[i];
			int chance = 0;
			if (f.status == kStatusAfraid)
				chance = g.enemy.hitDice.count * 10;
			else if (f.status == kStatusAsleep)
				chance = g.enemy.hitDice.count * 20;
			else if (f.status == kStatusParalysed)
				chance = g.enemy.hitDice.count * 7;
			if (chance && (int)_dice.roll(100) <= MIN(chance, 50))
				f.status = kStatusOk;
			f.hp += g.enemy.regeneration;
		}
	}

	// Groups with nobody left move behind the others
	for (int gi = 1; gi < kGroupCount - 1; ++gi) {
		if (_groups[gi].aliveCount > 0)
			continue;
		for (int next = gi + 1; next < kGroupCount; ++next) {
			if (_groups[next].aliveCount > 0) {
				SWAP(_groups[gi], _groups[next]);
				break;
			}
		}
	}
}

void WerdnaBattle::sortAdventurers() {
	// The healthiest go to the front; those of the same health keep their
	// order. The ones not dead can be fought.
	Common::Array<uint> order;
	for (int status = kStatusOk; status <= kStatusLost; ++status) {
		for (uint i = 0; i < _adventurers.size(); ++i) {
			if (_groups[0].members[i].status == status)
				order.push_back(i);
		}
	}
	if (order.size() != _adventurers.size())
		return;

	Common::Array<Adventurer> adventurers;
	Fighter fighters[kMaxAdventurers];
	for (uint i = 0; i < order.size(); ++i) {
		adventurers.push_back(_adventurers[order[i]]);
		fighters[i] = _groups[0].members[order[i]];
	}
	_adventurers = adventurers;

	int standing = 0;
	for (uint i = 0; i < order.size(); ++i) {
		_groups[0].members[i] = fighters[i];
		if (fighters[i].status < kStatusDead)
			++standing;
	}
	_groups[0].aliveCount = standing;
}

bool WerdnaBattle::anyAdventurerStanding() const {
	// CUTIL 51: the afraid still count
	for (uint i = 0; i < _adventurers.size(); ++i) {
		if (_groups[0].members[i].status < kStatusAsleep)
			return true;
	}
	return false;
}

void WerdnaBattle::decide() {
	if (_outcome != kUndecided)
		return;

	// CUTIL 1: Werdna dead, or alone and unable to act
	const int status = _groups[0].members[kWerdnaPlace].status;
	if (status >= kStatusDead || (_groups[1].monsterId < 0 && status > kStatusAsleep))
		_outcome = kDefeat;
	else if (!anyAdventurerStanding())
		_outcome = kVictory;
}

void WerdnaBattle::writeBack() {
	// CINIT 27: Werdna's hit points, and the groups as they are now
	Character &w = werdna();
	const Fighter &f = _groups[0].members[kWerdnaPlace];
	w.hp = MAX<int>(f.hp, 0);
	w.status = f.status;
	if (w.status <= kStatusAsleep)
		w.status = kStatusOk;

	Common::Array<SummonedGroup> groups;
	for (int g = 1; g < kGroupCount - 1; ++g) {
		SummonedGroup s;
		const Group &group = _groups[g];
		if (group.monsterId >= 0 && group.aliveCount > 0) {
			s.monster = group.monsterId;
			s.count = group.aliveCount;
			s.name = _messages.get(MonsterList::nameMessage(s.monster, true, s.count != 1));
			if (s.name.size() > 15)
				s.name = Common::String(s.name.c_str(), 15);
		}
		groups.push_back(s);
	}
	_party.setSummoned(groups);
}

} // End of namespace Wizardry
