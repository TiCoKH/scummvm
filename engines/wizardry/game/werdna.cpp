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
#include "common/file.h"
#include "wizardry/game/werdna.h"
#include "wizardry/game/equip.h"
#include "wizardry/game/random.h"

namespace Wizardry {

namespace {

enum {
	kStartLevel = 11,
	kFumesLevel = 6,
	kFumesCount = 5,

	kItemSpecial = 5,         // kind of item asked about even unequipped
	kItemFive = 5,            // the one item asked about anyway
	kPowerVanishes = 32767,

	// UTILITIE 12
	kMsgWrinkles = 270,
	kMsgFumes = 271,
	kMsgPullPin = 273,
	kMsgDisintegrates = 274,
	kMsgFreshAir = 275,
	kMsgPinPulled = 276,
	kMsgHop = 277,
	kMsgVanishes = 289,
	kMsgHopOverWall = 295,
	kMsgLighterThanAir = 296,
	kMsgGlows = 297,
	kMsgTreborCurseLifts = 298,
	kMsgBootsFlyAway = 299,

	// CAMP 57 and 71
	kFlagGrenade = 6,         // 2036[6]: -1 pin pulled, 5 dropped live
	kFlagGrenadeX = 10,
	kFlagGrenadeY = 11,
	kFlagGrenadeLevel = 12,
	kFlagJailFree = 8,
	kGrenadeLive = 5,
	kItemJeweledFruit = 4,
	kItemMaintenanceCap = 20,
	kItemGetOutOfJail = 87,
	kItemChronicles = 90,
	kItemArrowOfTruth = 108,
	kItemOrbOfDreams = 109,
	kPowerBlackBox = 50,
	kPowerLaugh = 28,
	kMsgLaugh = 290,          // three of them
	kMsgClap = 293,
	kMsgGetOut = 294,
	kMsgChronicles = 410,
	kMsgSlumber = 420,
	kMsgFickleFinger = 440,
	kMsgPowerless = 634,
	kMsgGrenadeCount = 380,   // 384 "4 IS THE NUMBER" down to 380 "KABALAAMMMMOOOO"
	kWallLevel = 2,
	kWallX = 15,
	kWallY = 15,
	kMsgNotEquipped = 635,

	// SPECIALS 15 to 51
	kItemWingedBoots = 5,
	kItemDreampainterKa = 6,
	kItemFirstSword = 7,      // to 9
	kItemLastSword = 9,
	kItemLastStone = 3,       // the stones are items 1 to 3
	kItemGoldenPyrite = 88,
	kItemArabicDiary = 101,
	kItemDemonicChimes = 102,
	kItemBlackCandle = 103,
	kItemBlackBox = 104,
	kFlagBootsWork = 1,
	kTextChimes = 63,
	kTextDiary = 64,
	kTextNothingHappens = 76,
	kTextGrenadeInHell = 77,
	kTextKaBurns = 67,
	kTextBootsLift = 48,
	kTextBurns = 66,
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
	state.previousX = kStartX;
	state.previousY = kStartY;
	state.previousLevel = kStartLevel;
	return state;
}

bool Werdna::linesOf24() {
	return Common::File::exists("LINES.24");
}

Werdna::Pentagram Werdna::pentagram(int kind, uint monsterCount) {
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
		const Pentagram &pentagram, const MonsterList &monsters, const MessageData &messages) {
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
				g.count += 1 + roll(size.sides);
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
		const uint a = roll(groups.size());
		const uint b = roll(groups.size());
		SWAP(groups[a], groups[b]);
	}
	return groups;
}

void Werdna::placeGhost(Ghost &ghost) {
	enum {
		kFirstCall = 2500   // "W...E...R...D...N...A..."
	};

	ghost.x = (int)roll(100) - 50;
	ghost.y = (int)roll(100) - 50;
	ghost.message = kFirstCall;
	ghost.reach = 16;
}

void Werdna::Ghost::synchronize(Common::Serializer &s) {
	s.syncAsSint16LE(x);
	s.syncAsSint16LE(y);
	s.syncAsSint16LE(reach);
	s.syncAsUint16LE(message);
}

Werdna::GhostMove Werdna::moveGhost(Ghost &ghost, const MazeState &werdna) {
	// Level with Werdna, he still steps on
	if (roll(2) == 0)
		ghost.x += (ghost.x > werdna.x) ? -1 : 1;
	else
		ghost.y += (ghost.y > werdna.y) ? -1 : 1;

	const int distance = ABS(werdna.x - ghost.x) + ABS(werdna.y - ghost.y);
	GhostMove move = kGhostSilent;
	if (distance <= ghost.reach / 2) {
		ghost.reach /= 2;
		++ghost.message;
		move = kGhostCalls;
	} else if (roll(10) == 5) {
		move = kGhostCalls;
	}

	return distance == 0 ? kGhostCatches : move;
}

void Werdna::Patrols::clear() {
	memset(armed, 0, sizeof(armed));
}

void Werdna::Patrols::synchronize(Common::Serializer &s) {
	for (int x = 0; x < MazeLevel::kSize; ++x) {
		for (int y = 0; y < MazeLevel::kSize; ++y)
			s.syncAsByte(armed[x][y]);
	}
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
	static const int kSides[4] = { kEast, kWest, kSouth, kNorth };
	static const int kBack[4] = { kWest, kEast, kNorth, kSouth };
	static const int kDx[4] = { 1, -1, 0, 0 };
	static const int kDy[4] = { 0, 0, -1, 1 };

	Common::Array<Step> queue;
	Step first = { (int8)x, (int8)y, -1, kPatrolDepth };
	queue.push_back(first);
	for (uint i = 0; i < queue.size(); ++i) {
		const Step s = queue[i];
		marked[s.x][s.y] = true;
		for (int d = 0; d < 4; ++d) {
			if (s.back == kSides[d] || level.wall(s.x, s.y, kSides[d]) != kOpen || s.depth == 1)
				continue;
			const int nx = wrap(s.x + kDx[d]), ny = wrap(s.y + kDy[d]);
			if (!level.isFightSquare(nx, ny) || marked[nx][ny])
				continue;
			Step next = { (int8)nx, (int8)ny, (int8)kBack[d], (int8)(s.depth - 1) };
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

void Werdna::layOutPatrols(Patrols &patrols, const MazeLevel &level) {
	const int size = MazeLevel::kSize;
	SquareMap marked;
	memset(marked, 0, sizeof(marked));

	for (int n = 0; n < kPatrolCount; ++n) {
		// UTILITIE 5: a fight square not yet marked, scanning on from one
		// at random
		int x = roll(size);
		int y = roll(size);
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
		const MazeState &werdna, bool stepped) {
	// The original rolls all three every time
	const bool wandering = roll(99) == 35;
	const bool deep = roll(50) == 35 && werdna.level == kStartLevel;
	const bool fightSquare = roll(8) == 3;

	if (werdna.level >= 12 && werdna.level <= 14)
		return false;
	return wandering || deep || patrols.armed[werdna.x][werdna.y] ||
		(stepped && level.isFightSquare(werdna.x, werdna.y) && fightSquare);
}

void Werdna::Fates::reset(int level) {
	memset(_status, kStatusOk, sizeof(_status));
	memset(_slain, 0, sizeof(_slain));
	if (level == 1 || level >= 12) {
		_status[0] = kStatusDead;
		_slain[0] = true;
	}
}

bool Werdna::Fates::isSlain(int record) const {
	return record >= 0 && record < kRecordCount && _slain[record];
}

int Werdna::Fates::status(int record) const {
	return (record >= 0 && record < kRecordCount) ? _status[record] : kStatusOk;
}

int Werdna::Fates::partyStatus(int record, bool first) const {
	return (first || isSlain(record)) ? status(record) : kStatusOk;
}

void Werdna::Fates::record(int record, int status, bool forget) {
	if (record < 0 || record >= kRecordCount)
		return;
	// Thieves who got away with something are well
	if (forget || status < kStatusDead || status == kStatusLost)
		status = kStatusOk;
	_status[record] = status;
	_slain[record] = status >= kStatusDead;
}

void Werdna::Fates::revive(int record) {
	if (record >= 0 && record < kRecordCount)
		_slain[record] = false;
}

void Werdna::Fates::synchronize(Common::Serializer &s) {
	for (int i = 0; i < kRecordCount; ++i) {
		s.syncAsSByte(_status[i]);
		s.syncAsByte(_slain[i]);
	}
}

bool Werdna::Visit::synchronize(Common::Serializer &s, uint levelCount) {
	ghost.synchronize(s);
	patrols.synchronize(s);
	fates.synchronize(s);
	s.syncAsSint16LE(fortuneX);
	s.syncAsSint16LE(fortuneY);
	s.syncAsByte(spellsFizzle);

	uint16 count = levels.size();
	s.syncAsUint16LE(count);
	if (count != levelCount)
		return false;
	levels.resize(count);
	for (uint i = 0; i < count; ++i)
		levels[i].synchronize(s);
	known = !s.err();
	return known;
}

Werdna::Encounter Werdna::meetAdventurers(Patrols &patrols, const MazeLevel &level,
		const MazeState &werdna, bool stepped, int fromX, int fromY,
		const Fates &fates, bool noPatrols) {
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
		met.kind = (roll(10) == 5) ? kPartyRandomMany : kPartyRandomFew;

	for (; met.kind >= 0; --met.kind) {
		int first;
		int tries = 4;
		do {
			first = pickAdventurer(level, met.kind);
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

int Werdna::pickAdventurer(const MazeLevel &level, int table) {
	// MINENEMY, MULTWORS, WORSE01, RANGE0N, PERCWORS
	const int first = level.encounterTable(table, 0), step = level.encounterTable(table, 1);
	const int maxSteps = level.encounterTable(table, 2), range = level.encounterTable(table, 3);
	const int stepChance = level.encounterTable(table, 4);

	int steps = 0;
	while ((int)roll(100) < stepChance && steps < maxSteps)
		++steps;
	return first + (int)roll(MAX(range, 1)) + step * steps;
}

void Werdna::resetItemPowers(WerdnaSaveGame &game) {
	game.setGlobal(69, 0);
	game.setGlobal(70, 0);
	for (uint element = 17; element <= 19; ++element)
		game.setFlag(element, 0);
	for (uint element = 1; element <= 4; ++element)
		game.setFlag(element, 0);
	game.setFlag(9, 0);
}

bool Werdna::hasItemPower(const Character &c, uint slot, const ItemList &items) {
	const ItemSlot &s = c.items[slot];
	if (s.id < 0 || s.id >= (int)items.size())
		return false;
	const Item &item = items[s.id];
	return item.specialPower > 0 && item.usableBy(c) &&
		(item.kind == kItemSpecial || s.equipped || s.id == kItemFive);
}

int Werdna::invokeItem(Party &party, uint member, uint slot, const ItemList &items,
		MazeState &state, WerdnaSaveGame &game) {
	Character &c = party.member(member);
	ItemSlot &s = c.items[slot];
	const Item &item = items[s.id];
	const int power = item.specialPower;

	if (s.identified && (int)roll(4000) < 40 * item.changeChance) {
		// Items 1 to 5 are kept track of
		if (s.id >= 1 && s.id <= WerdnaSaveGame::kFoundItemCount)
			game.setItemFound(s.id, WerdnaSaveGame::kItemMissing);
		s.id = item.changeTo;
		if (s.id >= 1 && s.id <= WerdnaSaveGame::kFoundItemCount)
			game.setItemFound(s.id, WerdnaSaveGame::kItemCarried);
		return kMsgDisintegrates;
	}
	s.identified = true;

	if (power == kPowerVanishes)
		return kMsgVanishes;
	// Above 200: the hundreds say which of 2036[19] and globals 69 and 70
	// take the rest
	if (power > 400) {
		const int base = (power > 700) ? 700 : ((power - 1) / 100) * 100;
		const int rest = power - base;
		game.setFlag(19, rest);
		if (base == 600 || base == 700)
			game.setGlobal(69, rest);
		if (base == 500 || base == 700)
			game.setGlobal(70, rest);
		return kPowerNoText;
	}
	if (power > 300) {
		game.setGlobal(69, power - 300);
		return kPowerNoText;
	}
	if (power > 200) {
		game.setGlobal(70, power - 200);
		return kPowerNoText;
	}

	switch (power) {
	case 28:
	case 29:
		return kPowerNoText;
	case 30:
		return kPowerScrying;
	case 31:
		// A grenade
		if (game.flag(6) != 0)
			return kMsgPinPulled;
		game.setFlag(6, -1);
		return kMsgPullPin;
	case 32:
		if (state.level == 8 && state.x == 5 && state.y == 8) {
			state.x = (state.x + 1) % MazeLevel::kSize;
			return kMsgHopOverWall;
		}
		return kMsgHop;
	case 33:
		// Boots of levitation, which fly away unless worn
		if (s.equipped) {
			game.setFlag(1, 1);
			return kMsgLighterThanAir;
		}
		s.id = 0;
		return kMsgBootsFlyAway;
	case 34:
	case 35:
	case 36:
		game.setFlag(power - 32, 1);
		return kMsgGlows;
	case 37:
		game.setGlobal(30, 1);
		return kPowerNoText;
	case 38:
		game.setFlag(5, 1);
		return kMsgTreborCurseLifts;
	case 39:
		// Every curse goes, and what was cursed comes off
		for (int i = 0; i < c.itemCount; ++i) {
			if (c.items[i].cursed)
				c.items[i].cursed = c.items[i].equipped = false;
		}
		return kMsgWrinkles;
	case 40:
		if (state.level == kFumesLevel)
			game.setInsectFumes(kFumesCount);
		return kMsgFumes;
	case 41:
		game.setFlag(17, 1);
		return kPowerNoText;
	case 42:
		game.setFlag(9, 1);
		return kMsgFreshAir;
	case 43:
		return kMsgGlows;
	default:
		break;
	}

	// The rest as in the earlier games
	Equip::applyPower(party, member, power);
	return kPowerNoText;
}

void Werdna::itemDropped(int id, const MazeState &state, WerdnaSaveGame &game) {
	if (id != kItemJeweledFruit || game.flag(kFlagGrenade) != -1)
		return;
	game.setFlag(kFlagGrenade, kGrenadeLive);
	game.setFlag(kFlagGrenadeX, state.x);
	game.setFlag(kFlagGrenadeY, state.y);
	game.setFlag(kFlagGrenadeLevel, state.level);
}

Werdna::Grenade Werdna::tickGrenade(const MazeState &state, WerdnaSaveGame &game) {
	Grenade result;
	const int count = game.flag(kFlagGrenade) - 1;
	if (count < 0)
		return result;

	game.setFlag(kFlagGrenade, count);
	result.message = kMsgGrenadeCount + count;
	if (count > 0)
		return result;

	const int x = game.flag(kFlagGrenadeX);
	const int y = game.flag(kFlagGrenadeY);
	const int level = game.flag(kFlagGrenadeLevel);
	if (level == kWallLevel && x == kWallX && y == kWallY) {
		game.setWallBlown();
		result.wallBlown = true;
	}
	result.werdnaKilled = state.x == x && state.y == y && state.level == level;
	return result;
}

void Werdna::blowWall(MazeLevel &level) {
	level.setWall(kWallX, kWallY, kNorth, kOpen);
	level.setWall(kWallX, kWallY + 1, kSouth, kOpen);
}

void Werdna::leaveJail(MazeState &state, const MazeLevel &level, WerdnaSaveGame &game) {
	if (game.flag(kFlagJailFree) != 1)
		return;
	game.setFlag(kFlagJailFree, 0);

	static const int8 kSteps[4][2] = { { 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 } };
	while (level.wall(state.x, state.y, kNorth) == kWall && level.wall(state.x, state.y, kSouth) == kWall &&
			level.wall(state.x, state.y, kEast) == kWall && level.wall(state.x, state.y, kWest) == kWall) {
		const uint d = roll(4);
		state.x = (state.x + kSteps[d][0] + MazeLevel::kSize) % MazeLevel::kSize;
		state.y = (state.y + kSteps[d][1] + MazeLevel::kSize) % MazeLevel::kSize;
	}
}

void Werdna::squareDamage(Character &werdna, const MazeLevel &level, uint index) {
	if (werdna.status >= kStatusDead)
		return;

	const int aux0 = level.aux(0, index);
	const int aux1 = level.aux(1, index);
	const int aux2 = level.aux(2, index);
	int damage;
	if (aux1 >= 0) {
		damage = aux0;
		for (int i = 0; i < ABS(aux2); ++i)
			damage += roll(MAX(ABS(aux1), 1)) + 1;
	} else {
		damage = aux2;
		if (aux0 != 0)
			damage += roll(ABS(aux0));
	}

	werdna.hp -= damage;
	if (werdna.hp <= 0) {
		werdna.hp = 0;
		werdna.status = kStatusDead;
	}
}

bool Werdna::indirectAux(const MessageData &messages, int x, int y, int aux[3]) {
	for (uint id = -aux[2]; messages.contains(id); ++id) {
		const Common::String &record = messages.get(id);
		if (record.size() < 10)
			continue;
		const byte *data = (const byte *)record.c_str();
		if ((int16)READ_LE_UINT16(data) != x || (int16)READ_LE_UINT16(data + 2) != y)
			continue;
		aux[2] = (int16)READ_LE_UINT16(data + 4);
		aux[1] = (int16)READ_LE_UINT16(data + 6);
		aux[0] = (int16)READ_LE_UINT16(data + 8);
		return true;
	}
	return false;
}

bool Werdna::levitates(const MazeState &state, const WerdnaSaveGame &game) {
	return state.level <= 12 && game.flag(1) == 1;
}

int Werdna::fallTarget(int level, int stories) {
	return runnerLevel((level > 12 ? 13 - level : level) + stories);
}

int Werdna::runnerLevel(int level) {
	if (level == 0)
		return 13;
	if (level == -1)
		return 14;
	if (level == 15)
		return 1;
	return level;
}

char Werdna::elevatorButton(int level) {
	// Levels -1 to 14; 0 and -1 are 13 and 14 again
	static const char kButtons[] = "CBA123456789MLBC";
	if (level < -1 || level > 14)
		return '?';
	return kButtons[level + 1];
}

int Werdna::malor(MazeState &state, int east, int north, int up, bool wallBlown,
		int levelCount) {
	enum {
		kTopLevel = 12,
		kStairsX = 10,
		kStairsY = 9
	};
	const int from = state.level;
	int to = (from > kTopLevel ? 13 - from : from) - up;
	if (to < 1)
		to = 13 - to;

	bool open = true;
	if (from == kTopLevel) {
		// The same with the wall blown or not
		if (to > kTopLevel)
			return kMalorOblivion;
		open = to == kStartLevel;
		east = kStairsX - state.x;
		north = kStairsY - state.y;
	} else if (from == kStartLevel) {
		if (to == kTopLevel) {
			open = state.x == kStairsX && state.y == kStairsY;
			east = 0;
			north = -kStairsY;
		} else {
			open = wallBlown && to >= 1 && to < kTopLevel;
		}
	} else if (from > kTopLevel) {
		open = false;
	} else if (wallBlown) {
		open = to >= (from == 1 ? 2 : 1) && to <= kStartLevel;
	} else if (from == 10) {
		open = to == kStartLevel;
	} else if (from >= 5) {
		open = to == 10 || to == kStartLevel;
	} else {
		// Level 1 has no case in the original: anything goes
		open = from == 1;
	}
	if (!open)
		return kMalorBounces;

	// CAMP 20: the square before is the old one up to the top level,
	// else the new one as it was before level 1 put it at 0/0
	int x = state.x + east;
	int y = state.y + north;
	if (to == kTopLevel) {
		state.previousX = state.x;
		state.previousY = state.y;
		state.previousLevel = state.level;
	} else {
		state.previousX = x;
		state.previousY = y;
		state.previousLevel = to;
	}
	if (to == 1)
		x = y = 0;
	state.x = x;
	state.y = y;
	state.level = to;
	if (x < 0 || x >= MazeLevel::kSize || y < 0 || y >= MazeLevel::kSize || to > levelCount - 2)
		return kMalorRock;
	return kMalorLands;
}

Werdna::ItemUse Werdna::useItem(Character &c, uint slot, const ItemList &items,
		WerdnaSaveGame &game) {
	ItemUse use;
	ItemSlot &s = c.items[slot];
	if (s.id < 0 || s.id >= (int)items.size()) {
		use.message = kMsgPowerless;
		return use;
	}
	const Item &item = items[s.id];

	if (item.spellPower == kPowerBlackBox) {
		use.kind = kUseBlackBox;
		return use;
	}
	if (item.spellPower == kPowerLaugh) {
		use.message = kMsgLaugh + roll(3);
		return use;
	}
	if (s.id == kItemMaintenanceCap) {
		use.message = kMsgClap;
		return use;
	}

	static const int16 kPages[][2] = {
		{ kItemChronicles, kMsgChronicles },
		{ kItemArrowOfTruth, kMsgFickleFinger },
		{ kItemOrbOfDreams, kMsgSlumber }
	};
	for (uint i = 0; i < ARRAYSIZE(kPages); ++i) {
		if (s.id == kPages[i][0]) {
			use.kind = kUsePages;
			use.message = kPages[i][1];
			return use;
		}
	}

	if (s.id == kItemGetOutOfJail) {
		game.setFlag(kFlagJailFree, 1);
		use.message = kMsgGetOut;
		return use;
	}
	if (item.spellPower == 0) {
		use.message = kMsgPowerless;
		return use;
	}
	if (item.kind != kItemSpecial && !s.equipped) {
		use.message = kMsgNotEquipped;
		return use;
	}

	if ((int)roll(4000) < 40 * item.changeChance)
		s.id = item.changeTo;
	use.kind = kUseSpell;
	use.spell = item.spellPower;
	return use;
}

void Werdna::openBlackBox(Character &werdna) {
	for (int i = MAX<int>(werdna.itemCount, 0); i < kBoxSlots; ++i)
		werdna.items[i] = ItemSlot();
}

void Werdna::closeBlackBox(Character &werdna) {
	werdna.itemCount = kBoxSlots;
}

bool Werdna::putInBox(Character &werdna, uint slot, WerdnaSaveGame &game) {
	if (slot >= kBoxSlots)
		return false;
	ItemSlot &s = werdna.items[slot];
	if (s.id == 0 || s.cursed || s.equipped)
		return false;

	for (uint place = 1; place <= WerdnaSaveGame::kBoxPlaces; ++place) {
		if (game.boxItem(place) == 0) {
			game.setBoxItem(place, s.id);
			s.id = 0;
			return true;
		}
	}
	return false;
}

bool Werdna::takeFromBox(Character &werdna, uint place, WerdnaSaveGame &game) {
	const int id = game.boxItem(place);
	if (id == 0)
		return false;

	// Only the number changes: the flags of the place stay as they were
	for (uint slot = 0; slot < kBoxSlots; ++slot) {
		if (werdna.items[slot].id == 0) {
			werdna.items[slot].id = id;
			game.setBoxItem(place, 0);
			return true;
		}
	}
	return false;
}

bool Werdna::hasItem(const Character &werdna, int id, bool equipped, const WerdnaSaveGame &game) {
	// The last place that tells counts
	bool result = false;
	for (int slot = 0; slot < MIN<int>(werdna.itemCount, Character::kMaxItems); ++slot) {
		const ItemSlot &s = werdna.items[slot];
		if (s.id == id) {
			result = equipped ? s.equipped : true;
		} else if (s.id == kItemBlackBox) {
			for (uint place = 1; place <= WerdnaSaveGame::kBoxPlaces; ++place) {
				if (game.boxItem(place) == id)
					result = !equipped;
			}
		}
	}
	return result;
}

void Werdna::takeItem(Character &werdna, int id, WerdnaSaveGame &game) {
	const int count = MIN<int>(werdna.itemCount, Character::kMaxItems);
	for (int slot = 0; slot < count; ++slot) {
		if (werdna.items[slot].id == id)
			werdna.items[slot].id = 0;
	}
	for (int slot = 0; slot < count; ++slot) {
		if (werdna.items[slot].id != kItemBlackBox)
			continue;
		for (uint place = 1; place <= WerdnaSaveGame::kBoxPlaces; ++place) {
			if (game.boxItem(place) == id)
				game.setBoxItem(place, 0);
		}
	}
}

Werdna::Wading Werdna::wade(Character &werdna, int pool, WerdnaSaveGame &game) {
	enum {
		kTextTooStained = 139,
		kTextRodFound = 148,
		kTextCleansed = 153,
		kTextAcid = 154,
		kTextEvilAgain = 155,
		kTextLessEvil = 156,
		kTextPleasantDip = 157,
		kItemWitchingRod = 12,
		kItemCrystalRose = 17
	};
	// What the evil pool takes back, in the original's order
	static const int kGoodItems[] = {
		kItemCrystalRose, kItemMaintenanceCap, kItemArrowOfTruth, kItemOrbOfDreams,
		kItemOrbOfDreams + 1, kItemOrbOfDreams + 2
	};

	Wading w;
	switch (pool) {
	case 0:
		if (werdna.alignment == kAlignEvil) {
			w.text = kTextLessEvil;
			werdna.alignment = kAlignNeutral;
		} else {
			w.text = kTextPleasantDip;
		}
		break;
	case 1:
		for (uint i = 0; i < ARRAYSIZE(kGoodItems); ++i)
			takeItem(werdna, kGoodItems[i], game);
		if (werdna.alignment != kAlignEvil) {
			w.text = kTextEvilAgain;
			werdna.alignment = kAlignEvil;
		} else {
			w.text = kTextPleasantDip;
		}
		break;
	case 2:
		w.text = kTextAcid;
		werdna.hp = 1 + werdna.hp / 2;
		w.item = kItemWitchingRod;
		w.itemText = kTextRodFound;
		break;
	case 3:
		if (werdna.alignment == kAlignNeutral) {
			w.text = kTextCleansed;
			werdna.hp = werdna.hpMax;
			werdna.alignment = kAlignGood;
			w.alliesFlee = true;
		} else {
			w.text = (werdna.alignment == kAlignGood) ? kTextPleasantDip : kTextTooStained;
		}
		break;
	default:
		break;
	}
	return w;
}

bool Werdna::alignmentLetsBy(const Character &werdna, int bits) {
	// The values that turn him back, as the original lists them
	switch (werdna.alignment) {
	case kAlignGood:
		return bits != 0 && bits != 2 && bits != 4 && bits != 6;
	case kAlignNeutral:
		return bits != 0 && bits != 1 && bits != 4 && bits != 5;
	case kAlignEvil:
		return bits >= 4;
	default:
		return true;
	}
}

int Werdna::giveItem(Character &werdna, int id, WerdnaSaveGame &game) {
	const int count = CLIP<int>(werdna.itemCount, 0, Character::kMaxItems);
	const bool onlyOnce = id == kItemGoldenPyrite || id == kItemGoldenPyrite + 1 || id <= 20 ||
		(id >= 100 && id <= 200);
	if (onlyOnce) {
		for (uint place = 1; place <= WerdnaSaveGame::kBoxPlaces; ++place) {
			if (game.boxItem(place) == id)
				return kGiveHad;
		}
		for (int slot = 0; slot < count; ++slot) {
			if (werdna.items[slot].id == id)
				return kGiveHad;
		}
	}
	const bool found = id >= 1 && id <= WerdnaSaveGame::kFoundItemCount;
	if (found && game.itemFound(id) != WerdnaSaveGame::kItemMissing)
		return kGiveHad;

	// SPECIALS 17: past the last place, or the first empty one
	int slot = count;
	if (count >= Character::kMaxItems) {
		for (slot = 0; slot < count && werdna.items[slot].id != 0; ++slot)
			;
	}
	if (slot < Character::kMaxItems) {
		werdna.items[slot] = ItemSlot();
		werdna.items[slot].id = id;
		werdna.itemCount = MAX<int>(werdna.itemCount, slot + 1);
		if (found)
			game.setItemFound(id, WerdnaSaveGame::kItemCarried);
		return kGiveCarried;
	}

	for (slot = 0; slot < count; ++slot) {
		if (werdna.items[slot].id != kItemBlackBox)
			continue;
		for (uint place = 1; place <= WerdnaSaveGame::kBoxPlaces; ++place) {
			if (game.boxItem(place) == 0) {
				game.setBoxItem(place, id);
				if (found)
					game.setItemFound(id, WerdnaSaveGame::kItemCarried);
				return kGiveBoxed;
			}
		}
		return kGiveBoxFull;
	}
	return kGiveNoRoom;
}

Common::Array<uint> Werdna::itemChoices(Character &werdna, bool all) {
	const int count = CLIP<int>(werdna.itemCount, 0, Character::kMaxItems);
	int kept = 0;
	for (int slot = 0; slot < count; ++slot) {
		werdna.items[kept] = werdna.items[slot];
		if (werdna.items[kept].id != 0)
			++kept;
	}
	if (kept < werdna.itemCount)
		werdna.itemCount = kept;

	Common::Array<uint> slots;
	for (int slot = 0; slot < werdna.itemCount; ++slot) {
		if (all || !werdna.items[slot].equipped)
			slots.push_back(slot);
	}
	return slots;
}

int Werdna::useAtGates(int id, int &step) {
	if (id == kItemDemonicChimes && step == 0) {
		step = 1;
		return kTextChimes;
	}
	if (id == kItemArabicDiary && step == 1) {
		step = 2;
		return kTextDiary;
	}
	if (id == kItemBlackCandle && step == 2) {
		step = 0;
		return kTextGatesOpen;
	}
	return kTextNothingHappens;
}

int Werdna::hellText(const Character &werdna, const WerdnaSaveGame &game) {
	if (hasItem(werdna, kItemJeweledFruit, false, game))
		return kTextGrenadeInHell;

	const bool rises = hasItem(werdna, kItemWingedBoots, true, game) &&
		game.flag(kFlagBootsWork) == 1;
	if (hasItem(werdna, kItemDreampainterKa, false, game))
		return rises ? kTextFruitPlucked : kTextKaBurns;
	return rises ? kTextBootsLift : kTextBurns;
}

int Werdna::stonesOnAltar(const WerdnaSaveGame &game) {
	int count = 0;
	for (uint item = 1; item <= kItemLastStone; ++item) {
		if (game.itemFound(item) == WerdnaSaveGame::kItemOnAltar)
			++count;
	}
	return count;
}

bool Werdna::hasSword(const Character &werdna, const WerdnaSaveGame &game) {
	for (int slot = 0; slot < MIN<int>(werdna.itemCount, Character::kMaxItems); ++slot) {
		const int id = werdna.items[slot].id;
		if (id >= kItemFirstSword && id <= kItemLastSword)
			return true;
	}
	for (uint place = 1; place <= WerdnaSaveGame::kBoxPlaces; ++place) {
		const int id = game.boxItem(place);
		if (id >= kItemFirstSword && id <= kItemLastSword)
			return true;
	}
	return false;
}

int Werdna::offerItem(Character &werdna, uint slot, WerdnaSaveGame &game) {
	ItemSlot &s = werdna.items[slot];
	const int id = s.id;
	s.id = 0;

	if (id >= 1 && id <= kItemLastStone) {
		// Stone n stays if 2036[n + 1] says its power was used
		if (game.flag(id + 1) != 1)
			return kOfferStruck;
		game.setItemFound(id, WerdnaSaveGame::kItemOnAltar);
		return kOfferPlaced;
	}
	if (id == kItemGoldenPyrite) {
		werdna.status = kStatusDead;
		return kOfferFatal;
	}
	return kOfferVanishes;
}

} // End of namespace Wizardry
