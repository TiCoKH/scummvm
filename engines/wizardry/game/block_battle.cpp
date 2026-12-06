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
#include "wizardry/game/block_walk.h"

namespace Wizardry {

enum {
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
	kAdventurers = 127,      // a party from the roster (CINIT 19)
	kAdventurerParty = 128,
	kMaxInitiative = 10
};

enum {
	kPersonFlag = 1 << 0,
	kProperName = 1 << 2,
	kNamedAsMonster = 1 << 3,
	kNeverFriendly = 1 << 0,   // in the element resistances
	kAlwaysMelee = 1 << 12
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

BlockBattle::BlockBattle(Party &party, const MonsterList &monsters, const MessageFile &messages, Dice &dice) :
		_party(party), _monsters(monsters), _messages(messages), _dice(dice) {
	memset(_groups, 0, sizeof(_groups));
	memset(_hidden, 0, sizeof(_hidden));
	for (uint g = 0; g < kGroups; ++g)
		_groups[g].monsterId = -1;
	for (uint i = 0; i < Party::kMaxMembers; ++i)
		_place[i] = i;
}

void BlockBattle::begin(int monsterId, int roomKind, const BlockMazeState &maze) {
	_roomKind = roomKind;
	_mazeLevel = maze.level;
	_protect = maze.protect;
	_firstMonster = monsterId;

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

	for (uint g = 1; g < kGroups; ++g) {
		Group &group = _groups[g];
		if (group.monsterId < 0)
			continue;

		const Monster &m = monster(g);
		int count = rollDice(m.groupSize);
		if (monsterId == kAdventurers && g > 1)
			count += rnd(2);
		count = CLIP<int>(MIN<int>(count, 4 + _mazeLevel), 1, kMaxMembers);

		group.alive = group.start = count;
		group.identified = maze.identify > 0;
		for (int i = 0; i < count; ++i) {
			Fighter &f = group.members[i];
			f.level = m.hitDice.count;
			f.hp = rollDice(m.hitDice);
		}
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

void BlockBattle::prepareRound() {
	// CUTIL 37: the dead dropped, the living regain hit points
	for (uint g = 1; g < kGroups; ++g) {
		Group &group = _groups[g];
		if (group.alive <= 0)
			continue;
		const int regeneration = monster(g).regeneration;
		int kept = 0;
		for (int i = 0; i < group.alive; ++i) {
			group.members[kept] = group.members[i];
			if (group.members[kept].status < kStatusDead) {
				group.members[kept].hp += regeneration;
				++kept;
			}
		}
		group.alive = kept;
	}
	compactGroups();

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
}

void BlockBattle::startOrders() {
	for (uint i = 0; i < _party.size(); ++i) {
		const Character &c = _party.member(i);
		Fighter &f = _groups[kParty].members[i];
		f.action = kParry;
		f.target = 0;
		f.initiative = -1;
		if (!canOrder(i))
			continue;

		f.action = kNoAction;
		int initiative = rnd(10);
		const int agility = c.attributes[kAgility];
		if (agility > 13)
			initiative -= agility - 13;
		else if (agility < 8 && _firstMonster != kAdventurerParty)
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

int BlockBattle::reachableGroups(uint member) const {
	int most = CLIP<int>(1 + (member < 3) + _party.member(member).weaponRange, 2, 4);
	while (most > 2 && _groups[most].alive <= 0)
		--most;
	if (_groups[2].alive <= 0)
		most = 1;
	return most;
}

void BlockBattle::orderFight(uint member, int g) {
	Fighter &f = _groups[kParty].members[member];
	f.action = kFight;
	f.target = g;
}

void BlockBattle::orderParry(uint member) {
	_groups[kParty].members[member].action = kParry;
}

void BlockBattle::orderHide(uint member) {
	_groups[kParty].members[member].action = kHide;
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

void BlockBattle::runRound(Common::Array<Common::String> &lines) {
	monsterChoices();

	// COMBAT 6: by initiative, the party first
	for (int step = 1; step <= kMaxInitiative; ++step) {
		for (uint g = 0; g < kGroups; ++g) {
			const int count = (g == kParty) ? (int)_party.size() : _groups[g].alive;
			for (int m = 0; m < count; ++m) {
				const Fighter &f = _groups[g].members[m];
				const int status = (g == kParty) ? _party.member(m).status : f.status;
				if (f.initiative != step)
					continue;
				if (status != kStatusOk && !(status == kStatusAfraid && rnd(8) != 3))
					continue;
				if (f.action != kFight)
					continue;

				if (g == kParty)
					partySwing(m, lines);
				else
					monsterSwing(g, m, lines);
			}
		}
	}

	_surprise = kNoSurprise;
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

int BlockBattle::rewardTable(int &goldFactor) const {
	goldFactor = 1;
	if (_firstMonster < 0 || _firstMonster >= (int)_monsters.size())
		return -1;
	const Monster &m = _monsters[_firstMonster];
	if (_roomKind == kWandering)
		return m.rewardWandering;
	goldFactor = 2;
	return _roomKind == kRoom ? m.rewardWandering : m.rewardLair;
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
	return _monsters[_groups[g].monsterId];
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
			if (group.monsterId == kAdventurerParty)
				initiative -= rnd(3);
			f.initiative = MAX(initiative, 1);

			int target = pickTarget(_party.size());
			f.target = target;
			f.action = kParry;

			int action = kParry;
			if (notProtected(target, g)) {
				// Those in front fight; of the others, some
				if (m <= 4 - (int)g || 60 - 10 * (int)g <= rnd(100)) {
					if (_hidden[target] == -1 || (monster(g).flags & kAlwaysMelee)) {
						action = kFight;
					} else {
						target = pickTarget(3);
						if (canReach(target, 3) && notProtected(target, g))
							action = kFight;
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

void BlockBattle::swapMembers(uint a, uint b) {
	Common::Array<uint> order;
	for (uint i = 0; i < _party.size(); ++i)
		order.push_back(i == a ? b : (i == b ? a : i));
	_party.reorder(order);

	SWAP(_groups[kParty].members[a], _groups[kParty].members[b]);
	SWAP(_hidden[a], _hidden[b]);
	SWAP(_place[a], _place[b]);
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
	// SWINGASW 12, on the party
	const Fighter &f = _groups[g].members[m];
	if (f.target < 0 || f.target >= (int)_party.size())
		return;
	Character &c = _party.member(f.target);
	if (c.status >= kStatusDead)
		return;

	const Monster &mon = monster(g);
	const Fighter &defender = _groups[kParty].members[f.target];
	int threshold = 21 - c.armorClass - (f.level / 2 + 1) + _protect + defender.acModifier +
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
	lines.push_back(attackLine(actor, monsterVerb(mon.monsterClass),
		fillIn(_messages.get(kMsgName), '^', c.name), hits, damage));

	c.hp -= damage;
	if (c.hp <= 0) {
		// SWINGASW 2
		c.hp = 0;
		c.status = kStatusDead;
		c.poison = 0;
		++c.deaths;
		lines.push_back(fillIn(_messages.get(kMsgKilled), '^',
			fillIn(_messages.get(kMsgVictimName), '^', c.name)));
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

Common::String BlockBattle::monsterName(uint g, int count) const {
	// SWINGASW 4
	const Group &group = _groups[g];
	const Monster &m = monster(g);
	if ((m.personFlags & kPersonFlag) && !(m.personFlags & kNamedAsMonster) && m.person >= 0)
		return _messages.get(kMsgPersonNames + m.person);
	return _messages.get(MonsterList::nameMessage(group.monsterId, group.identified, count > 1));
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
