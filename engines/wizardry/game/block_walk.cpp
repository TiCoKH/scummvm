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

#include "wizardry/game/block_walk.h"
#include "wizardry/data/format/dragon_format.h"
#include "wizardry/data/scenario_data.h"
#include "wizardry/game/block_battle.h"
#include "wizardry/game/maze.h"
#include "wizardry/game/party.h"
#include "wizardry/data/message_data.h"

namespace Wizardry {

enum {
	kRaceChance = 3,     // REWARDS 20: added for each step of the race number
	kThiefChance = 20,
	kMostChance = 95     // REWARDS 32, 33
};

// A person's record
enum {
	kOfsPersonLevel = 2,
	kOfsPersonFlags = 8,
	kPersonGang = 1 << 0
};

// The levels' flags as one array of bits (global 988)
static uint16 *flagWord(BlockMazeState &state, int level, uint flag) {
	const uint w = level * BlockMaze::kFlagWords + flag / 16;
	if (level < 0 || w >= BlockMaze::kLevels * BlockMaze::kFlagWords)
		return nullptr;
	return &state.flags[0][0] + w;
}

static bool flagAt(BlockMazeState &state, int level, uint flag) {
	const uint16 *word = flagWord(state, level, flag);
	return word && (*word >> (flag % 16)) & 1;
}

// SPECIAL 4
static void kill(Character &c) {
	c.hp = 0;
	c.status = kStatusDead;
	c.poison = 0;
	++c.deaths;
}

static bool isThief(const Character &c) {
	return c.classType == kClassThief || c.classType == kClassNinja;
}

uint16 *BlockMazeState::levelFlags() {
	return flags[CLIP<int>(level, 1, BlockMaze::kLevels) - 1];
}

const uint16 *BlockMazeState::levelFlags() const {
	return flags[CLIP<int>(level, 1, BlockMaze::kLevels) - 1];
}

void BlockMazeState::setFlag(uint flag, bool on) {
	uint16 &word = levelFlags()[flag / 16 % BlockMaze::kFlagWords];
	if (on)
		word |= 1 << (flag % 16);
	else
		word &= ~(1 << (flag % 16));
}

void BlockMazeState::synchronize(Common::Serializer &s) {
	s.syncAsSint16LE(x);
	s.syncAsSint16LE(y);
	s.syncAsSint16LE(level);
	s.syncAsSint16LE(facing);
	s.syncAsSint16LE(previousX);
	s.syncAsSint16LE(previousY);
	s.syncAsSint16LE(previousLevel);
	s.syncAsSint16LE(light);
	s.syncAsSint16LE(protectTime);
	s.syncAsSint16LE(protect);
	s.syncAsSint16LE(identify);
	s.syncAsSint16LE(levitate);
	for (int i = 0; i < 3; ++i)
		s.syncAsSint16LE(timers[i]);
	s.syncAsByte(windowsOff);
	s.syncAsByte(partyShown);
	for (int l = 0; l < BlockMaze::kLevels; ++l)
		for (int w = 0; w < BlockMaze::kFlagWords; ++w)
			s.syncAsUint16LE(flags[l][w]);
	s.syncBytes(locks, sizeof(locks));
	s.syncAsByte(flagsKept);
}

BlockLevels::BlockLevels() : _killed(0) {
	memset(_flags, 0, sizeof(_flags));
	memset(_isChanged, 0, sizeof(_isChanged));
}

void BlockLevels::reset(const ScenarioData &scenario) {
	for (uint i = 0; i < BlockMaze::kLevels; ++i)
		_isChanged[i] = false;
	for (uint i = 0; i < kMostPeople; ++i)
		_people[i].clear();

	_killed = scenario.killedPeople & (((uint64)1 << kMostKilled) - 1);
	for (uint i = 0; i < BlockMaze::kLevels; ++i) {
		for (uint w = 0; w < BlockMaze::kFlagWords; ++w)
			_flags[i][w] = scenario.levelFlags[i][w];
	}
}

void BlockLevels::apply(BlockMaze &level, int number) const {
	if (number >= 1 && number <= BlockMaze::kLevels && _isChanged[number - 1])
		level = _changed[number - 1];
}

void BlockLevels::keep(const BlockMaze &level, int number, const BlockMazeState &state) {
	enum {
		kLastLevel = 8
	};

	if (number < 1 || number > BlockMaze::kLevels)
		return;
	_changed[number - 1] = level;
	_isChanged[number - 1] = true;
	if (number == kLastLevel)
		memcpy(_flags[kLastLevel - 1], state.flags[kLastLevel - 1], sizeof(_flags[0]));
}

void BlockLevels::enterLevel(BlockMazeState &state) const {
	if (state.flagsKept) {
		state.flagsKept = false;
		return;
	}
	memcpy(state.levelFlags(), _flags[CLIP<int>(state.level, 1, BlockMaze::kLevels) - 1], sizeof(_flags[0]));
}

void BlockLevels::setFlag(BlockMazeState &state, uint flag, bool kept) {
	const uint16 bit = 1 << (flag % 16);
	state.levelFlags()[flag / 16 % BlockMaze::kFlagWords] |= bit;
	if (kept)
		_flags[CLIP<int>(state.level, 1, BlockMaze::kLevels) - 1][flag / 16 % BlockMaze::kFlagWords] |= bit;
}

void BlockLevels::changeFlag(BlockMazeState &state, uint level, uint flag, uint how, bool kept) {
	uint16 *word = flagWord(state, level, flag);
	if (!word)
		return;
	const uint16 bit = 1 << (flag % 16);
	if (how == 0)
		*word &= ~bit;
	else if (how == 1)
		*word |= bit;
	else if (how == 2)
		*word ^= bit;
	if (!kept)
		return;
	uint16 &keptWord = (&_flags[0][0])[word - &state.flags[0][0]];
	keptWord = (keptWord & ~bit) | (*word & bit);
}

bool BlockLevels::person(const ScenarioData &scenario, uint number, byte *record) const {
	if (number < kMostPeople && _people[number].size() == kPersonSize) {
		memcpy(record, _people[number].data(), kPersonSize);
		return true;
	}

	if (number >= scenario.people.size())
		return false;
	memcpy(record, scenario.people[number].data(), kPersonSize);
	return true;
}

int BlockLevels::personLevel(const ScenarioData &scenario, uint number) const {
	byte record[kPersonSize];
	return person(scenario, number, record) ? READ_LE_INT16(record + kOfsPersonLevel) : 0;
}

void BlockLevels::keepPerson(uint number, const byte *record) {
	if (number >= kMostPeople)
		return;
	_people[number].resize(kPersonSize);
	memcpy(_people[number].data(), record, kPersonSize);
}

bool BlockLevels::killed(uint number) const {
	return number < kMostKilled && (_killed & ((uint64)1 << number));
}

void BlockLevels::killPerson(const ScenarioData &scenario, uint number) {
	byte record[kPersonSize];
	if (number >= kMostKilled || !person(scenario, number, record))
		return;
	if (!(READ_LE_UINT16(record + kOfsPersonFlags) & kPersonGang))
		_killed |= (uint64)1 << number;
}

void BlockLevels::raisePerson(uint number) {
	if (number < kMostKilled)
		_killed &= ~((uint64)1 << number);
}

bool BlockLevels::synchronize(Common::Serializer &s) {
	for (uint i = 0; i < BlockMaze::kLevels; ++i) {
		// The level as the original's records, or nothing if unchanged
		uint16 size = _isChanged[i] ? BlockMaze::kDataSize : 0;
		s.syncAsUint16LE(size);
		if (size != 0 && size != BlockMaze::kDataSize)
			return false;
		if (size) {
			byte records[BlockMaze::kDataSize];
			if (s.isSaving())
				DragonFormat::writeLevel(_changed[i], records);
			s.syncBytes(records, size);
			if (s.isLoading())
				DragonFormat::readLevel(records, _changed[i]);
		}
		_isChanged[i] = size != 0;
		for (uint w = 0; w < BlockMaze::kFlagWords; ++w)
			s.syncAsUint16LE(_flags[i][w]);
	}

	// The people met
	for (uint i = 0; i < kMostPeople; ++i) {
		uint16 size = _people[i].size();
		s.syncAsUint16LE(size);
		if (size != 0 && size != kPersonSize)
			return false;
		_people[i].resize(size);
		if (size)
			s.syncBytes(_people[i].data(), size);
	}

	// The people killed
	uint32 low = (uint32)_killed;
	uint32 high = (uint32)(_killed >> 32);
	s.syncAsUint32LE(low);
	s.syncAsUint32LE(high);
	_killed = ((uint64)high << 32 | low) & (((uint64)1 << kMostKilled) - 1);
	return true;
}

BlockAreas::BlockAreas() {
	memset(_bits, 0, sizeof(_bits));
}

void BlockAreas::fill(const BlockMaze &level, uint block, int bx, int by, uint area, bool often) {
	bx = (bx + 8) % 8;
	by = (by + 8) % 8;
	byte &row = _bits[area][block][bx];
	if (row & (1 << by))
		return;
	row |= 1 << by;
	if (area == kAreaFight && often)
		_bits[kAreaFightOften][block][bx] |= 1 << by;

	// Through open walls, without leaving the block
	const int x = level.blockX(block) + bx, y = level.blockY(block) + by;
	if (by < 7 && level.wall(x, y, kNorth) == kOpen)
		fill(level, block, bx, by + 1, area, often);
	if (bx < 7 && level.wall(x, y, kEast) == kOpen)
		fill(level, block, bx + 1, by, area, often);
	if (by > 0 && level.wall(x, y, kSouth) == kOpen)
		fill(level, block, bx, by - 1, area, often);
	if (bx > 0 && level.wall(x, y, kWest) == kOpen)
		fill(level, block, bx - 1, by, area, often);
}

void BlockAreas::build(const BlockMaze &level, Dice &dice) {
	memset(_bits, 0, sizeof(_bits));

	// Between 2 and 3 in 6 of the fight areas have fights more often
	const int spread = 12 + dice.roll(9);
	static const uint kSets[] = { kAreaFight, kAreaUnknown, kAreaDark };
	for (uint block = 0; block < BlockMaze::kBlocks; ++block) {
		for (uint i = 0; i < 5; ++i) {
			for (uint set = 0; set < ARRAYSIZE(kSets); ++set) {
				int bx, by;
				if (!level.areaSeed(set, block, i, bx, by))
					continue;
				const bool often = set == 0 && (int)dice.roll(100) < 100 / (40 / spread);
				fill(level, block, bx, by, kSets[set], often);
			}
		}
	}
}

bool BlockAreas::has(uint area, const BlockMaze &level, int x, int y) const {
	uint block;
	int bx, by;
	if (area >= kAreaCount || !level.findBlock(x, y, block, bx, by))
		return false;
	return (_bits[area][block][bx] >> by) & 1;
}

void BlockAreas::set(uint area, const BlockMaze &level, int x, int y, bool on) {
	uint block;
	int bx, by;
	if (area >= kAreaCount || !level.findBlock(x, y, block, bx, by))
		return;
	if (on)
		_bits[area][block][bx] |= 1 << by;
	else
		_bits[area][block][bx] &= ~(1 << by);
}

void BlockWalk::offset(int &x, int &y, int facing, int right, int forward) {
	Maze::shift(x, y, facing, right, forward);
}

uint BlockWalk::wall(const BlockMaze &level, int x, int y, int direction) {
	if (inRock(level, x, y))
		return kWall;
	return level.wall(x, y, direction & 3);
}

bool BlockWalk::inRock(const BlockMaze &level, int x, int y) {
	uint block;
	int bx, by;
	return !level.findBlock(x, y, block, bx, by);
}

void BlockWalk::enter(BlockMazeState &state, Party &party) {
	state = BlockMazeState();
	state.x = state.previousX = kStartX;
	state.y = state.previousY = kStartY;
	state.level = state.previousLevel = 1;

	for (uint i = 0; i < party.size(); ++i) {
		Character &c = party.member(i);
		c.lostPosition = 0;
		c.lostLevel = 0;
	}
}

bool BlockWalk::step(BlockMazeState &state, const BlockMaze &level) {
	state.previousX = state.x;
	state.previousY = state.y;
	state.previousLevel = state.level;
	memset(state.locks, 0, sizeof(state.locks));

	int x = state.x, y = state.y;
	offset(x, y, state.facing, 0, 1);
	state.x = x;
	state.y = y;
	tickSpells(state);
	return !inRock(level, x, y);
}

void BlockWalk::turn(BlockMazeState &state, int by) {
	state.facing = (state.facing + by) % 4;
	tickSpells(state);
}

void BlockWalk::tickSpells(BlockMazeState &state) {
	int16 *const counters[] = {
		&state.light, &state.protectTime, &state.identify, &state.levitate,
		&state.timers[0], &state.timers[1], &state.timers[2]
	};
	for (uint i = 0; i < ARRAYSIZE(counters); ++i) {
		if (*counters[i] > 0)
			--*counters[i];
	}
	if (state.protectTime == 0)
		state.protect = 0;
}

void BlockWalk::darkness(BlockMazeState &state, const BlockMaze &level, const BlockAreas &areas) {
	if (areas.has(BlockAreas::kAreaDark, level, state.x, state.y))
		state.light = 0;
}

void BlockWalk::upkeep(Party &party, Dice &dice, Common::Array<uint> &died) {
	for (uint i = 0; i < party.size(); ++i) {
		Character &c = party.member(i);
		if (dice.roll(8) != 1 || c.status >= kStatusDead)
			continue;

		const bool comesRound = (int)dice.roll(100) < c.level;
		if (c.status <= kStatusAsleep && comesRound)
			c.status = kStatusOk;

		if (c.poison > 0)
			c.hp -= (c.hp > 50) ? c.hp / 10 : c.poison;
		c.hp += c.healPoints;

		if (c.hp <= 0) {
			c.hp = 0;
			c.poison = 0;
			if (c.status < kStatusDead) {
				c.status = kStatusDead;
				++c.deaths;
				died.push_back(i);
			}
		} else if (c.hp > c.hpMax) {
			c.hp = c.hpMax;
		}
	}
}

void BlockWalk::lostInRock(Party &party) {
	for (uint i = 0; i < party.size(); ++i) {
		Character &c = party.member(i);
		c.inMaze = false;
		c.status = kStatusLost;
	}
}

bool BlockWalk::encounterDue(const BlockMaze &level, const BlockAreas &areas, const BlockMazeState &state,
		bool kicked, Dice &dice) {
	if (dice.roll(99) == 35 || areas.has(BlockAreas::kAreaFightOften, level, state.x, state.y))
		return true;
	return kicked && areas.has(BlockAreas::kAreaFight, level, state.x, state.y) && dice.roll(8) == 3;
}

int BlockWalk::encounterMonster(const BlockMaze &level, const BlockMazeState &state, Dice &dice) {
	uint block;
	int bx, by;
	if (!level.findBlock(state.x, state.y, block, bx, by))
		return -1;

	int r = dice.roll(100);
	uint which = 0;
	while (which < 2 && r >= (int)level.encounterChance(block, which)) {
		r -= level.encounterChance(block, which);
		++which;
	}

	return tableMonster(level, level.encounterTableOf(block, which), dice);
}

int BlockWalk::tableMonster(const BlockMaze &level, uint table, Dice &dice) {
	// First monster, step, most steps, range, chance of a step
	int e[5];
	for (uint i = 0; i < 5; ++i)
		e[i] = level.encounterTable(table, i);

	const int offset = e[3] > 0 ? (int)dice.roll(e[3]) : 0;
	int steps = 0;
	while ((int)dice.roll(100) < e[4] && steps < e[2])
		++steps;
	return e[0] + offset + e[1] * steps;
}

int BlockWalk::roomKind(const BlockMaze &level, const BlockAreas &areas, const BlockMazeState &state) {
	if (areas.has(BlockAreas::kAreaFightOften, level, state.x, state.y) || state.level == 8)
		return BlockBattle::kGuardedRoom;
	if (areas.has(BlockAreas::kAreaFight, level, state.x, state.y))
		return BlockBattle::kRoom;
	return BlockBattle::kWandering;
}

uint BlockWalk::search(const BlockMaze &level, const BlockMazeState &state, byte reached[BlockMaze::kBlockSize]) {
	memset(reached, 0, BlockMaze::kBlockSize);
	uint block, count = 0;
	int bx, by;
	if (level.findBlock(state.x, state.y, block, bx, by))
		searchFrom(level, block, bx, by, reached, count);
	return count;
}

Common::Array<uint> BlockWalk::bodiesFound(const Party &party, const BlockMaze &level, const BlockMazeState &state,
		const byte reached[BlockMaze::kBlockSize]) {
	Common::Array<uint> found;
	uint block;
	int bx, by;
	if (!level.findBlock(state.x, state.y, block, bx, by))
		return found;

	for (uint i = 0; i < party.rosterSize() && found.size() < kMaxFound; ++i) {
		const Character &c = party.rosterEntry(i);
		const int x = c.lostPosition & 7, y = (c.lostPosition >> 3) & 7;
		if (c.status != kStatusLost && !c.inMaze && c.lostLevel == state.level &&
				(uint)((c.lostPosition >> 6) & 15) == block && (reached[x] & (1 << y)))
			found.push_back(i);
	}
	return found;
}

bool BlockWalk::pickUp(Party &party, uint rosterIndex) {
	if (party.isFull() || !party.size())
		return false;

	Character &c = party.rosterEntry(rosterIndex);
	const Character &last = party.member(party.size() - 1);
	c.lostPosition = last.lostPosition;
	c.lostLevel = last.lostLevel;
	for (uint i = 0; i < Character::kMazeStateWords; ++i)
		c.setMazeStateWizardry5(i, last.mazeStateWizardry5(i));
	party.add(rosterIndex);
	return true;
}

void BlockWalk::quit(Party &party, const BlockMaze &level, const BlockMazeState &state) {
	uint block = 0;
	int bx = 0, by = 0;
	level.findBlock(state.x, state.y, block, bx, by);

	const uint16 words[] = {
		(uint16)state.light, (uint16)state.protectTime, (uint16)state.protect, (uint16)state.identify,
		(uint16)state.levitate, (uint16)((state.timers[0] << 8) + state.timers[1]), (uint16)state.timers[2], 0
	};
	for (uint i = 0; i < party.size(); ++i) {
		Character &c = party.member(i);
		c.lostPosition = bx | (by << 3) | (block << 6);
		c.lostLevel = state.level;
		for (uint w = 0; w < BlockMaze::kFlagWords; ++w)
			c.setMazeStateWizardry5(w, state.levelFlags()[w]);
		for (uint w = 0; w < ARRAYSIZE(words); ++w)
			c.setMazeStateWizardry5(BlockMaze::kFlagWords + w, words[w]);
	}

	// Emptying the party clears "with a party" for everyone
	while (party.size())
		party.remove(party.size() - 1);
}

Common::Array<uint> BlockWalk::outCharacters(const Party &party) {
	Common::Array<uint> out;
	for (uint i = 0; i < party.rosterSize() && out.size() < kMaxListed; ++i) {
		const Character &c = party.rosterEntry(i);
		if (c.status <= kStatusAsleep && c.lostLevel > 0)
			out.push_back(i);
	}
	return out;
}

Common::Array<uint> BlockWalk::samePlace(const Party &party, uint first) {
	const Character &f = party.rosterEntry(first);
	Common::Array<uint> listed;
	for (uint i = 0; i < party.rosterSize() && listed.size() < kMaxListed; ++i) {
		const Character &c = party.rosterEntry(i);
		if (c.status != kStatusLost && c.lostPosition == f.lostPosition && c.lostLevel == f.lostLevel)
			listed.push_back(i);
	}
	return listed;
}

void BlockWalk::restart(Party &party, uint first, const Common::Array<uint> &others, const BlockMaze &level,
		BlockMazeState &state) {
	while (party.size())
		party.remove(party.size() - 1);
	party.add(first);
	for (uint i = 0; i < others.size(); ++i)
		party.add(others[i]);

	// REWARDS 82 takes the state from the first, as quitting kept it
	const Character &c = party.member(0);
	const uint block = (c.lostPosition >> 6) & 15;
	state = BlockMazeState();
	state.level = state.previousLevel = c.lostLevel;
	state.x = state.previousX = level.blockX(block) + (c.lostPosition & 7);
	state.y = state.previousY = level.blockY(block) + ((c.lostPosition >> 3) & 7);
	state.light = c.mazeStateWizardry5(4);
	state.protectTime = c.mazeStateWizardry5(5);
	state.protect = c.mazeStateWizardry5(6);
	state.identify = c.mazeStateWizardry5(7);
	state.levitate = c.mazeStateWizardry5(8);
	state.timers[0] = c.mazeStateWizardry5(9) / 256;
	state.timers[1] = c.mazeStateWizardry5(9) % 256;
	state.timers[2] = c.mazeStateWizardry5(10);
	for (uint w = 0; w < BlockMaze::kFlagWords; ++w)
		state.levelFlags()[w] = c.mazeStateWizardry5(w);
	state.flagsKept = true;

	// REWARDS 82 then writes the place into everyone; it is cleared on
	// the way back to town, as on going in
	for (uint i = 0; i < party.size(); ++i) {
		Character &m = party.member(i);
		m.lostPosition = 0;
		m.lostLevel = 0;
	}
}

bool BlockWalk::exits(const BlockMaze &level, BlockLevels &levels, BlockMazeState &state, uint index) {
	const BlockMaze::Square &s = level.square(index);
	for (uint side = 0; side < 4; ++side)
		state.locks[side] = (s.c >> (side * 2)) & 3;

	// b bits 6-7: the square is off from now on, for good at 2
	const uint off = (s.b >> 6) & 3;
	if (off > 0)
		levels.setFlag(state, s.flag, off > 1);
	return (s.b & (1 << 5)) != 0;
}

int BlockWalk::searchRoll(const Party &party, int base, Dice &dice) {
	for (uint i = 0; i < party.size(); ++i) {
		const Character &c = party.member(i);
		if (c.status != kStatusOk)
			continue;
		int chance = MAX(5 + base + c.level + (c.attributes[5] - 14) * 2 + c.race * kRaceChance, 0);
		if (isThief(c))
			chance += kThiefChance;
		if ((int)dice.roll(100) < chance)
			return i;
	}
	return -1;
}

int BlockWalk::hiddenItem(const BlockMaze &level, const BlockMazeState &state) {
	uint indices[BlockMaze::kSquares];
	const uint count = level.squaresAt(state.x, state.y, indices, BlockMaze::kSquares, state.levelFlags());
	for (uint i = 0; i < count; ++i) {
		if (level.square(indices[i]).type == BlockMaze::kSpecialMessage)
			return indices[i];
	}
	return -1;
}

void BlockWalk::reveal(const BlockMaze &level, BlockLevels &levels, BlockMazeState &state, uint index) {
	const BlockMaze::Square &s = level.square(index);
	state.setFlag(s.c & 0xff, (s.c >> 10) & 1);
	const uint off = (s.c >> 8) & 3;
	if (off > 0)
		levels.setFlag(state, s.flag, off > 1);
}

bool BlockWalk::secretDoorAhead(const BlockMaze &level, const BlockMazeState &state) {
	if (wall(level, state.x, state.y, state.facing) != kHiddenDoor)
		return false;

	// The south and west sides at the block's edge belong to the next block
	uint block;
	int bx, by;
	if (!level.findBlock(state.x, state.y, block, bx, by) ||
			(state.facing == kSouth && by == 0) || (state.facing == kWest && bx == 0))
		return false;

	// REWARDS 24: a square of kind 7 may keep it from being found
	uint indices[BlockMaze::kSquares];
	const uint count = level.squaresAt(state.x, state.y, indices, BlockMaze::kSquares, state.levelFlags());
	for (uint i = 0; i < count; ++i) {
		const BlockMaze::Square &s = level.square(indices[i]);
		if (s.type == BlockMaze::kSpecialExits && ((s.c >> (8 + state.facing * 2)) & 3) == 2)
			return false;
	}
	return true;
}

void BlockWalk::openSecretDoor(BlockMaze &level, const BlockMazeState &state) {
	level.setWall(state.x, state.y, state.facing, kDoor);
}

int BlockWalk::lockedSquare(const BlockMaze &level, const BlockMazeState &state) {
	uint indices[BlockMaze::kSquares];
	const uint count = level.squaresAt(state.x, state.y, indices, BlockMaze::kSquares, state.levelFlags());
	for (uint i = 0; i < count; ++i) {
		const BlockMaze::Square &s = level.square(indices[i]);
		if (s.type == BlockMaze::kSpecialExits && ((s.c >> (state.facing * 2)) & 3) == 1)
			return indices[i];
	}
	return -1;
}

void BlockWalk::unlock(BlockMaze &level, BlockMazeState &state, int square) {
	state.locks[state.facing & 3] = 0;
	if (square >= 0)
		level.setSquareC(square, level.square(square).c & ~(3 << (state.facing * 2)));
}

int BlockWalk::lockChance(const BlockMaze &level, const BlockMazeState &state, int square, const Character &c,
		bool desto) {
	int lockLevel = square >= 0 ? level.square(square).b & 31 : 0;
	if (lockLevel == 0)
		lockLevel = state.level;

	int chance = c.level - lockLevel;
	if (desto)
		chance = chance * 10 + 20 + c.attributes[1] - 12;
	else if (isThief(c))
		chance = chance * 10 + 30 + (c.attributes[4] - 12) * 2;
	return MIN<int>(chance, kMostChance);
}

bool BlockWalk::setWalls(BlockMaze &level, const BlockMazeState &state, uint index) {
	const BlockMaze::Square &s = level.square(index);
	const int bx = s.c & 7;
	const int by = (s.c >> 3) & 7;
	const uint block = (s.c >> 6) & 15;
	const int x = level.blockX(block) + bx;
	const int y = level.blockY(block) + by;
	for (int side = 0; side < 4; ++side)
		level.setWall(x, y, side, (s.b >> (side * 2)) & 3);
	return state.x == x && state.y == y;
}

void BlockWalk::changeFlag(const BlockMaze &level, BlockLevels &levels, BlockMazeState &state, uint index) {
	const BlockMaze::Square &s = level.square(index);
	const bool want = (s.c >> 15) & 1;
	// The flags are one array: a number past 63 reaches the next level
	if (flagAt(state, state.level - 1, (uint16)s.a) != want || flagAt(state, state.level - 1, s.b) != want)
		return;

	int target = ((s.c >> 8) & 15) - 1;
	if (target < 0)
		target = state.level - 1;
	levels.changeFlag(state, target, s.c & 0xff, (s.c >> 12) & 3, (s.c >> 14) & 1);
}

void BlockWalk::setEncounterTables(BlockMaze &level, const BlockMazeState &state, uint index) {
	const BlockMaze::Square &s = level.square(index);
	uint block;
	int bx, by;
	if (!level.findBlock(state.x, state.y, block, bx, by))
		return;
	// The original takes no bits for the first, so it is always 0
	level.setEncounterTableOf(block, 0, 0);
	level.setEncounterTableOf(block, 1, (s.c >> 8) & 0xff);
}

void BlockWalk::antiMagic(const BlockMaze &level, BlockMazeState &state, uint index) {
	const BlockMaze::Square &s = level.square(index);
	state.timers[0] = MAX<int16>(state.timers[0], s.c & 0xff);
	state.timers[1] = MAX<int16>(state.timers[1], (s.c >> 8) & 0xff);
	if (s.a & 1)
		state.light = 0;
	if (s.a & 2) {
		state.protectTime = 0;
		state.protect = 0;
	}
	if (s.a & 4)
		state.identify = 0;
	if (s.a & 8)
		state.levitate = 0;
	if (s.a & 16)
		state.timers[0] = 0;
	if (s.a & 32)
		state.timers[1] = 0;
}

bool BlockWalk::conveyor(const BlockMaze &level, BlockMazeState &state, uint index, Dice &dice) {
	const BlockMaze::Square &s = level.square(index);
	const uint ways = (s.c >> 8) & 15;
	if (ways == 0)
		return false;

	bool carried = false;
	const uint pushes = s.c & 0xff;
	for (uint p = 0; p < pushes; ++p) {
		int way = dice.roll(4);
		while (!((ways >> way) & 1))
			way = (way + 1) % 4;
		state.facing = way;
		if (s.b == 0)
			continue;

		state.previousX = state.x;
		state.previousY = state.y;
		state.previousLevel = state.level;
		memset(state.locks, 0, sizeof(state.locks));
		int x = state.x, y = state.y;
		offset(x, y, way, 0, dice.roll(s.b) + 1);
		uint block;
		int bx, by;
		if (level.findBlock(x, y, block, bx, by)) {
			state.x = x;
			state.y = y;
		}
		carried = true;
	}
	return carried;
}

int BlockWalk::useSite(const BlockMaze &level, const BlockMazeState &state) {
	enum {
		kUseItem = 4
	};

	uint indices[BlockMaze::kSquares];
	const uint count = level.squaresAt(state.x, state.y, indices, BlockMaze::kSquares, state.levelFlags());
	for (uint i = 0; i < count; ++i) {
		const BlockMaze::Square &s = level.square(indices[i]);
		if (s.type == BlockMaze::kSpecialOther && s.b == kUseItem)
			return indices[i];
	}
	return -1;
}

bool BlockWalk::partyHas(const Party &party, int16 id) {
	for (uint i = 0; i < party.size(); ++i) {
		if (party.member(i).carries(id))
			return true;
	}
	return false;
}

void BlockWalk::stepBack(BlockMazeState &state, const BlockMaze &level) {
	int x = state.x;
	int y = state.y;
	offset(x, y, state.facing, 0, -1);
	uint block;
	int bx, by;
	if (!level.findBlock(x, y, block, bx, by))
		return;
	state.x = x;
	state.y = y;
}

void BlockWalk::pit(Party &party, const BlockMaze &level, const BlockMazeState &state, uint index, Dice &dice) {
	enum {
		kMaxMembers = 16
	};

	const BlockMaze::Square &s = level.square(index);
	const int sides = (s.c & 15) + 1;
	const int count = (s.c >> 4) & 15;
	const int status = (s.c >> 8) & 15;
	const uint size = MIN<uint>(party.size(), kMaxMembers);
	const uint falling = MIN<uint>((s.c >> 13) & 7, size);
	if (size == 0)
		return;

	bool chosen[kMaxMembers] = {};
	for (uint n = 0; n < falling;) {
		const uint i = dice.roll(size);
		if (!chosen[i]) {
			chosen[i] = true;
			++n;
		}
	}

	for (uint i = 0; i < size; ++i) {
		Character &c = party.member(i);
		if (!chosen[i] || (c.attributes[kAgility] >= (int)dice.roll(26) + state.level && status != kStatusAshes))
			continue;
		if ((int)dice.roll(20) < c.savingThrows[3] && c.status < status && c.status < kStatusDead) {
			if (status > kStatusStoned)
				kill(c);
			c.status = status;
		}
		if (c.status >= kStatusDead)
			continue;

		int damage = 0;
		for (int d = 0; d < count; ++d)
			damage += dice.roll(sides);
		c.hp -= damage;
		if (s.b > 0 && (int)dice.roll(20) < c.savingThrows[3])
			c.poison = MAX<int16>(c.poison, s.b);
		if (c.hp <= 0)
			kill(c);
	}
}

int BlockWalk::giveItem(Party &party, int16 id, bool always, Dice &dice) {
	enum {
		kMaxMembers = 16,
		kForcedItem = 131
	};

	const uint size = MIN<uint>(party.size(), kMaxMembers);
	if (size == 0)
		return -1;
	if (always || !partyHas(party, id)) {
		bool tried[kMaxMembers] = {};
		for (uint n = 0; n < size;) {
			const uint i = dice.roll(size);
			if (tried[i])
				continue;
			tried[i] = true;
			++n;
			Character &c = party.member(i);
			if (c.status < kStatusAsleep && c.addItem(id, true))
				return i;
		}
	}
	if (id != kForcedItem)
		return -1;
	// The last place of the first member is taken for it
	Character &first = party.member(0);
	first.itemCount = Character::kMaxItems - 1;
	first.addItem(id, true);
	return 0;
}

int BlockWalk::fightSquare(const BlockMaze &level, BlockLevels &levels, BlockMazeState &state, uint index,
		Common::Array<BlockStalker> &stalkers, Dice &dice) {
	enum {
		kMaxStalkers = 3
	};

	const BlockMaze::Square &s = level.square(index);
	int monster = s.b;
	int message = 0;
	if (monster == 0) {
		monster = tableMonster(level, (s.c >> 14) & 3, dice);
		if (s.a > 0)
			message = dice.roll(3);
	}
	const uint off = (s.c >> 12) & 3;
	if (off > 0)
		levels.setFlag(state, s.flag, off > 1);

	const int away = (s.c >> 7) & 7;
	if (away == 0)
		return monster;
	if (stalkers.size() >= kMaxStalkers)
		return -1;

	BlockStalker stalker;
	stalker.monster = monster;
	stalker.message = s.a + message;
	stalker.life = (s.c & 15) * 4;
	stalker.delay = (s.c >> 4) & 7;
	if (stalker.delay > 0)
		stalker.delay += dice.roll(stalker.delay);
	stalker.distance = away + dice.roll(away + 1);
	stalker.direction = (s.c >> 10) & 3;
	stalkers.push_back(stalker);
	return -1;
}

int BlockWalk::stalk(Common::Array<BlockStalker> &stalkers, const BlockMazeState &state, bool stepped, Dice &dice,
		Common::Array<int16> &messages) {
	for (uint i = 0; i < stalkers.size();) {
		BlockStalker &st = stalkers[i];
		if (st.delay > 0) {
			st.delay -= dice.roll(2);
			++i;
			continue;
		}
		--st.life;
		if (st.life == 0 || (stepped && dice.roll(20) == 0)) {
			stalkers.remove_at(i);
			continue;
		}
		if (st.message > 0 && dice.roll(st.distance + 1) == 0)
			messages.push_back(st.message);

		if (stepped) {
			// Walking towards where it comes from brings it nearer
			if (state.facing == st.direction) {
				--st.distance;
			} else if (state.facing == (st.direction + 2) % 4) {
				st.distance += dice.roll(2);
			} else {
				st.distance -= dice.roll(2);
				st.direction = (state.facing + 2) % 4;
			}
		} else if (dice.roll(3) == 2) {
			--st.distance;
		}

		if (st.distance <= 0) {
			const int monster = st.monster;
			stalkers.remove_at(i);
			return monster;
		}
		++i;
	}
	return -1;
}

namespace {

/** What one dive does, and what it says (SPECIAL 28's locals) */
class Dive {
private:
	enum {
		kMsgAffected = 785,
		kMsgNothing = 786,
		kMsgDescends = 787,
		kMsgHealed = 788,
		kMsgDamage = 789,
		kMsgCured = 790,
		kMsgLives = 791,
		kMsgGold = 792,
		kMsgIs = 793,
		kMsgLostGold = 794,
		kMsgDrowned = 795,
		kMsgLowered = 796,
		kMsgOnTheBottom = 705,
		kMsgGotItem = 2102,
		kMsgDead = 1199,
		kMsgPoisoned = 1103,
		kMsgStatus = 1101,     // + the status
		kMsgSlept = 1271,
		kMsgGained = 960,
		kMsgLost = 961,
		kMsgYounger = 962,
		kMsgOlder = 963,
		kMsgCharged = 964,
		kMsgDrained = 965,
		kMsgGainedHp = 966,
		kMsgLostHp = 967,
		kMsgAttribute = 10020, // + the attribute
		kWeeksInYear = 52,
		kYoungest = 988,
		kYoungAgain = 998,
		kMaxSlots = 9,
		kMaxAttribute = 18,
		kMinAttribute = 3
	};

	Party &_party;
	Character &_c;
	const MessageData &_messages;
	Dice &_dice;
	Common::Array<Common::String> &_lines;
	bool _affectedSaid = false;   ///< L41
	bool _affected = false;       ///< L40

	static Common::String fill(const Common::String &text, char mark, const Common::String &with) {
		Common::String result;
		for (uint i = 0; i < text.size(); ++i) {
			if (text[i] == mark)
				result += with;
			else
				result += text[i];
		}
		return result;
	}

	/** SPECIAL 32: c's spell slots, from level 1 down to as many as its level reaches */
	void slots(int16 *spellSlots, int by) {
		for (int level = 1; level <= 7; ++level) {
			if (level * 2 - 1 > _c.level)
				continue;
			_affected = true;
			spellSlots[level - 1] = CLIP<int>(spellSlots[level - 1] + by, 0, kMaxSlots);
			if (by != 0)
				--by;
		}
	}

	/** SPECIAL 33 */
	void setStatus(int status, uint what) {
		if (status <= _c.status)
			return;
		_affected = true;
		_c.status = status;
		if (status == kStatusDead) {
			kill(_c);
			say(kMsgDead);
		} else {
			say(kMsgIs, what);
		}
	}

public:
	bool nothing = true;   ///< L39: BUT NOTHING HAPPENS
	int monster = -1;

	Dive(Party &party, Character &c, const MessageData &messages, Dice &dice, Common::Array<Common::String> &lines) :
		_party(party), _c(c), _messages(messages), _dice(dice), _lines(lines) {}

	void line(uint message, int number = -1) {
		Common::String text = fill(_messages.get(message), '^', _c.name);
		if (number >= 0)
			text = fill(text, '$', Common::String::format("%d", number));
		_lines.push_back(text);
	}

	/** SPECIAL 30 */
	void say(uint message, uint what = 0) {
		if (_affected && !_affectedSaid) {
			_affectedSaid = true;
			_lines.push_back(fill(_messages.get(kMsgAffected), '^', _c.name));
		}
		nothing = false;
		Common::String text = fill(_messages.get(message), '^', _c.name);
		if (what > 0)
			text = fill(text, '$', _messages.get(what));
		_lines.push_back(text);
	}

	/** SPECIAL 36's drowning, and the swimming learnt */
	bool drowns(int depth, int swim) {
		if ((int)_dice.roll(depth * 10) > swim && _c.status < kStatusDead) {
			say(kMsgDrowned);
			kill(_c);
			return true;
		}
		if (_c.status == kStatusOk && _c.swimSkill < depth * 10 - 5 &&
				(int)_dice.roll(24) < _c.attributes[kVitality])
			++_c.swimSkill;
		return false;
	}

	/** SPECIAL 34 */
	void good(int kind, int value) {
		_affected = false;
		const bool alive = _c.status < kStatusDead;
		switch (kind) {
		case 1:
			if (alive) {
				_affected = true;
				say(kMsgHealed);
				_c.hp = MIN<int>(_c.hp + value, _c.hpMax);
			}
			break;
		case 2:
			if (alive) {
				_affected = true;
				say(kMsgHealed);
				_c.hp = _c.hpMax;
			}
			break;
		case 3:
			if (alive && _c.status <= value) {
				_affected = true;
				say(kMsgCured);
				_c.status = kStatusOk;
				_c.poison = 0;
			}
			break;
		case 4:
			if (!alive) {
				_affected = true;
				say(kMsgLives);
				_c.status = kStatusOk;
				_c.hp = 1;
			}
			break;
		case 5:
			if (alive) {
				_affected = true;
				say(kMsgYounger);
				_c.age -= value * kWeeksInYear;
				if (_c.age < kYoungest)
					_c.age = kYoungAgain;
			}
			break;
		case 6:
			if (alive) {
				if (_c.knowsSpellWizardry5(1))
					slots(_c.mageSlots, value);
				if (_c.knowsSpellWizardry5(32))
					slots(_c.priestSlots, value);
				if (_affected)
					say(kMsgCharged);
			}
			break;
		case 7:
			if (alive) {
				_affected = true;
				say(kMsgGainedHp);
				_c.hpMax += value;
				_c.hp += value;
			}
			break;
		case 8:
			if (alive && value >= 1 && value <= kAttributeCount && _c.attributes[value - 1] < kMaxAttribute) {
				_affected = true;
				say(kMsgGained, kMsgAttribute + value - 1);
				++_c.attributes[value - 1];
			}
			break;
		case 9:
			if (_c.status == kStatusOk) {
				_c.gold += value;
				say(kMsgGold);
			}
			break;
		case 10:
			if (!BlockWalk::partyHas(_party, value) && _c.status == kStatusOk) {
				nothing = false;
				if (_dice.roll(3) == 2 && _c.addItem(value, true))
					_lines.push_back(fill(_messages.get(kMsgGotItem), '^', _c.name));
				else
					_lines.push_back(_messages.get(kMsgOnTheBottom));
			}
			break;
		default:
			break;
		}
	}

	/** SPECIAL 35 */
	void bad(int kind, int value) {
		_affected = false;
		const bool alive = _c.status < kStatusDead;
		switch (kind) {
		case 1:
			if (alive) {
				_affected = true;
				say(kMsgDamage);
				_c.hp -= value;
				if (_c.hp < 1) {
					kill(_c);
					say(kMsgDead);
				}
			}
			break;
		case 2:
			if (alive && _c.hp > 1) {
				_affected = true;
				say(kMsgDamage);
				_c.hp = 1;
			}
			break;
		case 3:
			if (!alive)
				break;
			if (value == 1) {
				_affected = true;
				say(kMsgIs, kMsgPoisoned);
				_c.poison = MAX<int16>(_c.poison, value + 1);
			} else if (value == kStatusAsleep) {
				setStatus(value, kMsgSlept);
			} else {
				setStatus(value, kMsgStatus + value);
			}
			break;
		case 4:
			if (alive)
				setStatus(kStatusDead, 0);
			break;
		case 5:
			_affected = true;
			say(kMsgOlder);
			_c.age += value * kWeeksInYear;
			break;
		case 6:
			slots(_c.mageSlots, -value);
			slots(_c.priestSlots, -value);
			say(kMsgDrained);
			break;
		case 7:
			if (_c.hpMax > 1) {
				_affected = true;
				say(kMsgLostHp);
				_c.hpMax = MAX<int>(_c.hpMax - value, 1);
				_c.hp = MIN(_c.hp, _c.hpMax);
			}
			break;
		case 8:
			if (value >= 1 && value <= kAttributeCount && _c.attributes[value - 1] > kMinAttribute) {
				_affected = true;
				say(kMsgLost, kMsgAttribute + value - 1);
				--_c.attributes[value - 1];
			}
			break;
		case 9:
			if (_c.gold > 0) {
				_c.gold -= MIN<int64>(value, _c.gold);
				say(kMsgLostGold);
			}
			break;
		case 10:
			// The pool's monster comes out: SPECIAL 8 ends it all
			monster = value;
			nothing = false;
			break;
		default:
			break;
		}
	}

	void done() {
		if (nothing)
			_lines.push_back(fill(_messages.get(kMsgNothing), '^', _c.name));
	}

	void descends(int depth) {
		line(_c.status < kStatusAsleep ? kMsgDescends : kMsgLowered, depth);
	}
};

struct PoolEffect {
	int kind;
	int value;
	bool bad;
};

} // End of namespace

void BlockWalk::dive(Party &party, uint member, int16 script, uint depth, const MessageData &messages, Dice &dice,
		Common::Array<Common::String> &lines, int &monster) {
	enum {
		kMsgEnters = 784,
		kSwimItem = 3,
		kSwimItemBonus = 100
	};

	Character &c = party.member(member);
	Dive dive(party, c, messages, dice, lines);
	monster = -1;
	dive.line(kMsgEnters);

	bool swimItem = false;
	for (int i = 0; i < c.itemCount; ++i) {
		if (c.items[i].id == kSwimItem && c.items[i].equipped)
			swimItem = true;
	}
	const int swim = c.attributes[kAgility] + c.swimSkill + (swimItem ? kSwimItemBonus : 0);

	// SPECIAL 36: a depth at a time; only the last one's effects act
	Common::Array<PoolEffect> effects;
	uint id = script;
	Common::String text = messages.get(id++);
	uint pos = 0;   // as the original's, from 1
	auto at = [&](uint p) -> char {
		return (p >= 1 && p <= text.size()) ? text[p - 1] : '\0';
	};
	auto number = [&]() -> int {
		// SPECIAL 38: takes one character at least
		int n = 0;
		do {
			n = n * 10 + at(pos) - '0';
			++pos;
		} while (Common::isDigit(at(pos)));
		return n;
	};

	bool parsed = true;
	for (uint d = 1; d <= depth && parsed; ++d) {
		dive.descends(d);
		effects.clear();
		if (dive.drowns(d, swim))
			return;

		for (;;) {
			if (++pos > text.size()) {
				pos = 1;
				if (!messages.contains(id)) {
					parsed = false;
					break;
				}
				text = messages.get(id++);
			}

			// SPECIAL 37
			PoolEffect e;
			e.bad = at(pos) == '-';
			if (at(pos) == '?')
				e.bad = dice.roll(2) == 1;
			++pos;
			e.kind = number();
			++pos;
			if (at(pos) == '$') {
				++pos;
				const int range = number();
				++pos;
				e.value = number();
				e.value += (range > 0 ? (int)dice.roll(range) : 0) + 1;
			} else {
				++pos;
				e.value = number();
			}
			effects.push_back(e);
			if (at(pos) == '/')
				break;
		}
	}

	for (uint i = 0; i < effects.size() && dive.monster < 0; ++i) {
		if (effects[i].kind <= 0)
			continue;
		if (effects[i].bad)
			dive.bad(effects[i].kind, effects[i].value);
		else
			dive.good(effects[i].kind, effects[i].value);
	}
	monster = dive.monster;
	if (monster < 0)
		dive.done();
}

bool BlockWalk::partyOut(const Party &party) {
	for (uint i = 0; i < party.size(); ++i) {
		if (party.member(i).status <= kStatusAsleep)
			return false;
	}
	return true;
}

void BlockWalk::searchFrom(const BlockMaze &level, uint block, int bx, int by, byte reached[BlockMaze::kBlockSize],
		uint &count) {
	if (reached[bx] & (1 << by))
		return;
	reached[bx] |= 1 << by;
	++count;

	// Through open walls, without leaving the block
	const int x = level.blockX(block) + bx, y = level.blockY(block) + by;
	if (by < 7 && level.wall(x, y, kNorth) == kOpen)
		searchFrom(level, block, bx, by + 1, reached, count);
	if (bx < 7 && level.wall(x, y, kEast) == kOpen)
		searchFrom(level, block, bx + 1, by, reached, count);
	if (by > 0 && level.wall(x, y, kSouth) == kOpen)
		searchFrom(level, block, bx, by - 1, reached, count);
	if (bx > 0 && level.wall(x, y, kWest) == kOpen)
		searchFrom(level, block, bx - 1, by, reached, count);
}

} // End of namespace Wizardry
