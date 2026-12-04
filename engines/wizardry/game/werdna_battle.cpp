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

	// Words of an adventurer's record that the fight reads besides the character
	kWordPicture = 28,
	kWordNext = 62
};

} // End of anonymous namespace

WerdnaBattle::WerdnaBattle(Party &party, const MonsterList &monsters, const MessageFile &messages,
		MazeState &maze, Dice &dice) :
		_party(party), _monsters(monsters), _messages(messages), _maze(maze), _dice(dice) {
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
			f.hp = f.acModifier = f.level = 0;
			f.status = kStatusLost;
		}
	}
}

Common::Array<WerdnaBattle::Adventurer> WerdnaBattle::adventurerParty(const ScenarioFile &scenario, int first) {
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
		// What earlier fights did to them is not kept yet: all come fresh
		a.c.status = kStatusOk;
		party.push_back(a);
		ids.push_back(id);
		id = a.next;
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
		group.identified = true;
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

void WerdnaBattle::begin(const Common::Array<Adventurer> &adventurers) {
	_adventurers = adventurers;
	_outcome = kUndecided;
	_runFailed = false;

	// CINIT 30: one side may catch the other unawares
	if ((int)_dice.roll(100) > 80)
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
	return _groups[0].members[kWerdnaPlace].status == kStatusOk && _surprise != kAdventurersSurprise;
}

void WerdnaBattle::startOrders() {
	_runFailed = false;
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

bool WerdnaBattle::tryRun() {
	// The strength of each side: Werdna's level three times and the levels
	// of his monsters able to fight, against the levels of the adventurers
	int werdnaSide = werdna().level * 3, adventurerSide = 0;
	for (int g = 1; g < kGroupCount; ++g) {
		for (int i = 0; i < _groups[g].aliveCount; ++i) {
			if (_groups[g].members[i].status == kStatusOk)
				werdnaSide += _groups[g].enemy.hitDice.count;
		}
	}
	for (uint i = 0; i < _adventurers.size(); ++i) {
		if (_groups[0].members[i].status == kStatusOk)
			adventurerSide += _adventurers[i].c.level;
	}

	// The guards of a square hold on to him six times in nine
	const int chance = 75 + (adventurerSide < werdnaSide ? 20 : 0);
	if ((int)_dice.roll(9) >= 6 && (int)_dice.roll(100) <= chance) {
		_outcome = kRanAway;
		return true;
	}

	// CUTIL 44: Werdna and his monsters lose the round
	_runFailed = true;
	werdnaFighter().initiative = -2;
	return false;
}

void WerdnaBattle::adventurersChoose() {
	// CUTIL 28 and 29: the first three fight, the others parry. Thieves
	// stealing, spells and dispelling are still to come.
	for (uint i = 0; i < _adventurers.size(); ++i) {
		Fighter &f = _groups[0].members[i];
		if (_surprise == kWerdnaSurprises) {
			f.initiative = -1;
			continue;
		}

		f.initiative = initiative(_adventurers[i].c);
		f.action = kParry;
		if (f.status != kStatusOk || i >= 3)
			continue;

		const int target = adventurerTarget();
		if (target > 0) {
			f.action = kFight;
			f.target = target;
		}
	}
}

int WerdnaBattle::adventurerTarget() {
	// CUTIL 31: a group from 1 to 3 at random, the next if it is empty
	int g = _dice.roll(4) + 1;
	for (int tries = 0; tries < 4; ++tries) {
		if (_groups[g].aliveCount > 0 && g < 4)
			return g;
		if (++g == kGroupCount)
			g = 1;
	}
	return -1;
}

bool WerdnaBattle::mayAffect(int group, int target) {
	// CINIT 3: an adventurer protected from the kind is reached half the time
	const Character &c = _adventurers[target].c;
	return !((c.protectVs >> _groups[group].enemy.monsterClass) & 1) || (int)_dice.roll(100) < 50;
}

void WerdnaBattle::monstersChoose() {
	// CINIT 2. Spells, breath, calls for help and running are still to come.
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

			f.action = kParry;
			f.target = target;
			if (i <= 4 - g || (int)_dice.roll(100) <= 60 - 10 * g) {
				target %= 3;
				if (target < count && mayAffect(g, target)) {
					f.action = kFight;
					f.target = target;
				} else {
					f.initiative = -1;
				}
			}
		}
	}
}

void WerdnaBattle::runRound(Common::Array<Common::String> &lines) {
	_lines = &lines;
	adventurersChoose();
	monstersChoose();

	// COMBAT 7: ten steps; the adventurers and Werdna first, then the monsters
	for (int step = 1; step <= 10; ++step) {
		for (int i = 0; i <= kWerdnaPlace; ++i) {
			if (i != kWerdnaPlace && i >= _groups[0].aliveCount)
				continue;
			const Fighter &f = _groups[0].members[i];
			if (f.status != kStatusOk || f.initiative != step || f.action != kFight)
				continue;
			if (i == kWerdnaPlace)
				werdnaAttacks();
			else
				adventurerAttacks(i);
		}

		for (int g = 1; g < kGroupCount; ++g) {
			if (_groups[g].monsterId < 0)
				continue;
			for (int i = 0; i < _groups[g].aliveCount; ++i) {
				const Fighter &f = _groups[g].members[i];
				if (f.status == kStatusOk && f.initiative == step && f.action == kFight)
					monsterAttacks(g, i);
			}
		}
	}

	// A surprise lasts one round
	_surprise = kNoSurprise;
	updateGroups();
	sortAdventurers();
	decide();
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

	const Common::String verb = _messages.get(kMsgPartyVerbs + _dice.roll(5));
	const uint message = !hits ? kMsgMisses : (hits == 1 ? kMsgHitsOnce : kMsgHitsTimes);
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
	need = CLIP(need, 1, 19);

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

	int hits = 0, damage = 0;
	for (int i = 0; i < MIN<int>(g.enemy.attackCount, Monster::kMaxAttacks); ++i) {
		if ((int)_dice.roll(20) >= need) {
			damage += rollDice(g.enemy.attackDamage[i]);
			++hits;
		}
	}
	if (victim.status == kStatusAsleep)
		damage *= 2;

	const uint message = !hits ? kMsgMisses : (hits == 1 ? kMsgHitsOnce : kMsgHitsTimes);
	say(format(message, monsterName(gi), verb, c.name, hits, damage));

	// What a blow may bring besides the damage is still to come
	if (damage > 0) {
		victim.hp -= damage;
		if (victim.hp <= 0) {
			victim.hp = 0;
			victim.status = kStatusDead;
			say(format(kMsgIsKilled, c.name));
		}
	}
}

void WerdnaBattle::updateGroups() {
	// Werdna's group shows him as he is
	for (int g = 1; g < kGroupCount; ++g) {
		if (_groups[g].monsterId < 0 && _groups[g].aliveCount > 0) {
			_groups[g].members[0].hp = werdnaFighter().hp;
			_groups[g].members[0].status = werdnaFighter().status;
		}
	}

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
