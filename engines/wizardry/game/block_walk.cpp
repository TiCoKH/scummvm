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
#include "wizardry/game/block_battle.h"
#include "wizardry/game/maze.h"
#include "wizardry/game/party.h"

namespace Wizardry {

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
	static const uint SETS[] = { kAreaFight, kAreaUnknown, kAreaDark };
	for (uint block = 0; block < BlockMaze::kBlocks; ++block) {
		for (uint i = 0; i < 5; ++i) {
			for (uint set = 0; set < ARRAYSIZE(SETS); ++set) {
				int bx, by;
				if (!level.areaSeed(set, block, i, bx, by))
					continue;
				const bool often = set == 0 && (int)dice.roll(100) < 100 / (40 / spread);
				fill(level, block, bx, by, SETS[set], often);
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

void BlockWalk::offset(int &x, int &y, int facing, int right, int forward) {
	switch (facing & 3) {
	case kNorth:
		x += right;
		y += forward;
		break;
	case kEast:
		x += forward;
		y -= right;
		break;
	case kSouth:
		x -= right;
		y -= forward;
		break;
	default:
		x -= forward;
		y += right;
		break;
	}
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

	// First monster, step, most steps, range, chance of a step
	const uint table = level.encounterTableOf(block, which);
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

} // End of namespace Wizardry
