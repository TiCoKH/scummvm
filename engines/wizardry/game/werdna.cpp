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
#include "wizardry/game/werdna.h"

namespace Wizardry {

namespace {

enum {
	kStartLevel = 11,
	kStartX = 10,
	kStartY = 9,
	kLastMageSpell = 21,

	// Words of the character record that SHOPS 6 sets
	kWordInMaze = 16,
	kWordRace = 17,
	kWordClass = 18,
	kWordAge = 19,
	kWordStatus = 20,
	kWordAlignment = 21,
	kWordAttributes = 22,    // two words of three five-bit numbers
	kWordSavingThrows = 24,  // the same
	kWordExperience = 62,    // three words of four decimal digits
	kWordLevel = 66,
	kWordHp = 67,
	kWordHpMax = 68,
	kWordSpellsKnown = 69,   // one bit per spell
	kWordHitBonus = 87,
	kWordArmorClass = 88,
	kWordSwingCount = 91,
	kWordDamage = 92,        // dice, sides, bonus
	kWordLostPosition = 101, // 100 * x + y
	kWordLostLevel = 102
};

void putWord(byte *record, uint word, int value) {
	WRITE_LE_UINT16(record + word * 2, (uint16)value);
}

void putName(byte *dst, const char *name) {
	const uint length = strlen(name);
	dst[0] = length;
	memcpy(dst + 1, name, length);
}

} // End of anonymous namespace

Character Werdna::create() {
	byte record[Character::kRecordSize] = {};

	putName(record, "WERDNA");
	putWord(record, kWordInMaze, 0);
	putWord(record, kWordRace, 1);
	putWord(record, kWordClass, kClassMage);
	putWord(record, kWordAge, 5200);
	putWord(record, kWordStatus, kStatusOk);
	putWord(record, kWordAlignment, kAlignEvil);
	// All six attributes 8, all five saving throws 16
	putWord(record, kWordAttributes, 8 | 8 << 5 | 8 << 10);
	putWord(record, kWordAttributes + 1, 8 | 8 << 5 | 8 << 10);
	putWord(record, kWordSavingThrows, 16 | 16 << 5 | 16 << 10);
	putWord(record, kWordSavingThrows + 1, 16 | 16 << 5);
	// 1,000,000 experience at level 0
	putWord(record, kWordExperience + 1, 100);
	putWord(record, kWordLevel, 0);
	putWord(record, kWordHp, 1);
	putWord(record, kWordHpMax, 1);
	// He knows every mage spell, with no slots to cast them
	for (uint spell = 1; spell <= kLastMageSpell; ++spell)
		record[kWordSpellsKnown * 2 + spell / 8] |= 1 << (spell % 8);
	putWord(record, kWordHitBonus, 1);
	putWord(record, kWordArmorClass, 10);
	putWord(record, kWordSwingCount, 1);
	putWord(record, kWordDamage, 1);
	putWord(record, kWordDamage + 1, 4);
	putWord(record, kWordLostPosition, kStartX * 100 + kStartY);
	putWord(record, kWordLostLevel, kStartLevel);

	Character c;
	c.load(record);
	return c;
}

MazeState Werdna::startPosition() {
	MazeState state;
	state.level = kStartLevel;
	state.x = kStartX;
	state.y = kStartY;
	state.facing = kWest;
	return state;
}

Werdna::Pentagram Werdna::pentagram(int kind, uint monsterCount) {
	// From 275 a fight may come first, with the character group in aux 0;
	// without battles yet, always the way without it
	if (kind >= 275)
		kind -= 75;

	Pentagram p;
	p.strong = kind >= 250;
	p.empty = !p.strong && kind >= 225;
	if (p.strong)
		kind -= 50;
	else if (p.empty)
		kind -= 25;

	const uint lastPage = MAX<uint>((monsterCount + kMonstersPerPage - 1) / kMonstersPerPage, 1);
	p.pages = CLIP<int>(kind - 199, 1, lastPage);
	return p;
}

void Werdna::restore(Character &werdna, int mazeLevel) {
	enum {
		kSlotsPerLevel = 9
	};

	const int power = 12 - mazeLevel;
	if (power != 0 && power > werdna.maxLevel) {
		werdna.maxLevel = power;
		int hpMax = 10 * power;
		if (hpMax <= werdna.hpMax)
			hpMax = werdna.hpMax + 1;
		if (8 + power <= 18) {
			for (uint i = 0; i < ARRAYSIZE(werdna.attributes); ++i)
				werdna.attributes[i] = 8 + power;
			for (uint i = 0; i < ARRAYSIZE(werdna.savingThrows); ++i)
				werdna.savingThrows[i] = 16 - power;
		}
		werdna.hpMax = hpMax;
	}
	if (werdna.maxLevel > werdna.level)
		werdna.level = werdna.maxLevel;

	const int spellLevels = MIN<int>(werdna.level, ARRAYSIZE(werdna.mageSlots));
	for (int i = 0; i < (int)ARRAYSIZE(werdna.mageSlots); ++i) {
		werdna.mageSlots[i] = (i < spellLevels) ? kSlotsPerLevel : 0;
		werdna.priestSlots[i] = 0;
	}
	werdna.hp = werdna.hpMax;
}

Common::Array<SummonedGroup> Werdna::summon(const Common::Array<uint> &chosen,
		const Pentagram &pentagram, const MonsterList &monsters, const MessageFile &messages,
		Dice &dice) {
	enum {
		kMostInGroup = 9,
		kNameLength = 15
	};

	Common::Array<SummonedGroup> groups;
	for (uint i = 0; i < chosen.size(); ++i) {
		const Dice3 &size = monsters[chosen[i]].groupSize;
		SummonedGroup g;
		g.monster = chosen[i];
		g.count = size.bonus;
		for (int d = 0; d < size.count; ++d) {
			if (size.sides > 0)
				g.count += 1 + dice.roll(size.sides);
		}
		g.count = MIN<int16>(g.count, kMostInGroup);
		g.name = messages.get(MonsterList::nameMessage(g.monster, true, g.count != 1));
		if (g.name.size() > kNameLength)
			g.name = Common::String(g.name.c_str(), kNameLength);

		if (pentagram.empty) {
			g.monster = 0;
			g.count = 0;
		} else if (pentagram.strong) {
			g.count += g.count / 2;
		}
		groups.push_back(g);
	}

	for (int swap = 0; swap < 4 && !groups.empty(); ++swap) {
		const uint a = dice.roll(groups.size());
		const uint b = dice.roll(groups.size());
		SWAP(groups[a], groups[b]);
	}
	return groups;
}

void Werdna::placeGhost(Ghost &ghost, Dice &dice) {
	enum {
		kFirstCall = 2500   // "W...E...R...D...N...A..."
	};

	ghost.x = (int)dice.roll(100) - 50;
	ghost.y = (int)dice.roll(100) - 50;
	ghost.message = kFirstCall;
	ghost.reach = 16;
}

Werdna::GhostMove Werdna::moveGhost(Ghost &ghost, const MazeState &werdna, Dice &dice) {
	// Level with Werdna, he still steps on
	if (dice.roll(2) == 0)
		ghost.x += (ghost.x > werdna.x) ? -1 : 1;
	else
		ghost.y += (ghost.y > werdna.y) ? -1 : 1;

	const int distance = ABS(werdna.x - ghost.x) + ABS(werdna.y - ghost.y);
	GhostMove move = kGhostSilent;
	if (distance <= ghost.reach / 2) {
		ghost.reach /= 2;
		++ghost.message;
		move = kGhostCalls;
	} else if (dice.roll(10) == 5) {
		move = kGhostCalls;
	}

	return distance == 0 ? kGhostCatches : move;
}

void Werdna::Patrols::clear() {
	memset(armed, 0, sizeof(armed));
}

namespace {

typedef bool SquareMap[MazeLevel::kSize][MazeLevel::kSize];

enum {
	kPatrolCount = 16,
	kPatrolDepth = 4,   // squares in a line, the first included
	kClearReach = 4
};

int wrap(int at) {
	return (at + MazeLevel::kSize) % MazeLevel::kSize;
}

bool isGuardOrEncounter(const MazeLevel &level, int x, int y) {
	const uint index = level.squareIndex(x, y);
	const uint type = level.squareType(index);
	return type == kSquareEncounter ||
		(type == kSquareSpecial && level.aux(2, index) == Werdna::kGuardSquare);
}

// UTILITIE 6 and 7: out from a square through open sides onto fight
// squares, never straight back
void floodPatrol(SquareMap &marked, const MazeLevel &level, int x, int y) {
	struct Step {
		int8 x, y, back, depth;
	};
	// The sides in the order they are tried, and the side leading back
	static const int SIDES[4] = { kEast, kWest, kSouth, kNorth };
	static const int BACK[4] = { kWest, kEast, kNorth, kSouth };
	static const int DX[4] = { 1, -1, 0, 0 };
	static const int DY[4] = { 0, 0, -1, 1 };

	Common::Array<Step> queue;
	Step first = { (int8)x, (int8)y, -1, kPatrolDepth };
	queue.push_back(first);
	for (uint i = 0; i < queue.size(); ++i) {
		const Step s = queue[i];
		marked[s.x][s.y] = true;
		for (int d = 0; d < 4; ++d) {
			if (s.back == SIDES[d] || level.wall(s.x, s.y, SIDES[d]) != kOpen || s.depth == 1)
				continue;
			const int nx = wrap(s.x + DX[d]), ny = wrap(s.y + DY[d]);
			if (!level.isFightSquare(nx, ny) || marked[nx][ny])
				continue;
			Step next = { (int8)nx, (int8)ny, (int8)BACK[d], (int8)(s.depth - 1) };
			queue.push_back(next);
		}
	}
}

// RUNNER 54
void reach(SquareMap &reached, bool &changed, const MazeLevel &level, int x, int y, uint wall) {
	if (wall != kOpen)
		return;
	x = wrap(x);
	y = wrap(y);
	if (reached[x][y] || isGuardOrEncounter(level, x, y))
		return;
	reached[x][y] = true;
	changed = true;
}

} // End of anonymous namespace

void Werdna::layOutPatrols(Patrols &patrols, const MazeLevel &level, Dice &dice) {
	const int size = MazeLevel::kSize;
	SquareMap marked;
	memset(marked, 0, sizeof(marked));

	for (int n = 0; n < kPatrolCount; ++n) {
		// UTILITIE 5: a fight square not yet marked, scanning on from one
		// at random
		int x = dice.roll(size);
		int y = dice.roll(size);
		bool found = false;
		for (int i = 0; i < size * size && !found; ++i) {
			if (level.isFightSquare(x, y) && !marked[x][y]) {
				found = true;
			} else if (++x == size) {
				x = 0;
				if (++y == size)
					y = 0;
			}
		}
		if (!found)
			break;
		floodPatrol(marked, level, x, y);
	}

	// The traps
	for (int x = 0; x < size; ++x) {
		for (int y = 0; y < size; ++y) {
			if (isGuardOrEncounter(level, x, y) && !marked[x][y])
				floodPatrol(marked, level, x, y);
		}
	}

	memcpy(patrols.armed, marked, sizeof(marked));
}

void Werdna::clearPatrol(Patrols &patrols, const MazeLevel &level, int x, int y, bool fromTrap) {
	SquareMap reached;
	memset(reached, 0, sizeof(reached));
	bool changed = false;
	if (fromTrap)
		reached[x][y] = true;
	else
		reach(reached, changed, level, x, y, kOpen);

	// Spreads through the armed squares near it until nothing changes
	do {
		changed = false;
		for (int dx = -kClearReach; dx <= kClearReach; ++dx) {
			for (int dy = -kClearReach; dy <= kClearReach; ++dy) {
				const int ax = wrap(x + dx), ay = wrap(y + dy);
				if (!reached[ax][ay] || !patrols.armed[ax][ay])
					continue;
				reach(reached, changed, level, ax + 1, ay, level.wall(ax, ay, kEast));
				reach(reached, changed, level, ax - 1, ay, level.wall(ax, ay, kWest));
				reach(reached, changed, level, ax, ay - 1, level.wall(ax, ay, kSouth));
				reach(reached, changed, level, ax, ay + 1, level.wall(ax, ay, kNorth));
				patrols.armed[ax][ay] = false;
			}
		}
	} while (changed);
}

bool Werdna::encounterChance(const Patrols &patrols, const MazeLevel &level,
		const MazeState &werdna, bool stepped, Dice &dice) {
	// The original rolls all three every time
	const bool wandering = dice.roll(99) == 35;
	const bool deep = dice.roll(50) == 35 && werdna.level == kStartLevel;
	const bool fightSquare = dice.roll(8) == 3;

	if (werdna.level >= 12 && werdna.level <= 14)
		return false;
	return wandering || deep || patrols.armed[werdna.x][werdna.y] ||
		(stepped && level.isFightSquare(werdna.x, werdna.y) && fightSquare);
}

void Werdna::Fates::reset(int level) {
	memset(_status, kStatusOk, sizeof(_status));
	if (level == 1 || level >= 12)
		_status[0] = kStatusDead;
}

int Werdna::Fates::status(int record) const {
	return (record >= 0 && record < kRecordCount) ? _status[record] : kStatusOk;
}

void Werdna::Fates::record(int record, int status, bool forget) {
	if (record < 0 || record >= kRecordCount)
		return;
	// Thieves who got away with something are well
	if (forget || status < kStatusDead || status == kStatusLost)
		status = kStatusOk;
	_status[record] = status;
}

void Werdna::Fates::revive(int record) {
	if (record >= 0 && record < kRecordCount)
		_status[record] = kStatusOk;
}

Werdna::Encounter Werdna::meetAdventurers(Patrols &patrols, const MazeLevel &level,
		const MazeState &werdna, bool stepped, int fromX, int fromY,
		const Fates &fates, bool noPatrols, Dice &dice) {
	Encounter met;
	if (werdna.level == 1 || werdna.level >= 12)
		return met;
	if (werdna.level == 5 && !level.isFightSquare(werdna.x, werdna.y))
		return met;
	if (noPatrols)
		return met;

	// Global 33 would give 1, but nothing sets it
	if (patrols.armed[werdna.x][werdna.y])
		met.kind = kPartyFixed;
	else if (stepped && level.isFightSquare(werdna.x, werdna.y) && !level.isFightSquare(fromX, fromY))
		met.kind = kPartyRandomMany;
	else
		met.kind = (dice.roll(10) == 5) ? kPartyRandomMany : kPartyRandomFew;

	for (; met.kind >= 0; --met.kind) {
		int first;
		int tries = 4;
		do {
			first = pickAdventurer(level, met.kind, dice);
		} while (--tries > 0 && fates.isSlain(first));
		if (!fates.isSlain(first) && first >= 0 && first < Fates::kRecordCount) {
			met.first = first;
			return met;
		}
	}

	clearPatrol(patrols, level, werdna.x, werdna.y);
	met.kind = kPartyRandomFew;
	return met;
}

int Werdna::pickAdventurer(const MazeLevel &level, int table, Dice &dice) {
	// MINENEMY, MULTWORS, WORSE01, RANGE0N, PERCWORS
	const int first = level.encounterTable(table, 0), step = level.encounterTable(table, 1);
	const int maxSteps = level.encounterTable(table, 2), range = level.encounterTable(table, 3);
	const int stepChance = level.encounterTable(table, 4);

	int steps = 0;
	while ((int)dice.roll(100) < stepChance && steps < maxSteps)
		++steps;
	return first + (int)dice.roll(MAX(range, 1)) + step * steps;
}

} // End of namespace Wizardry
