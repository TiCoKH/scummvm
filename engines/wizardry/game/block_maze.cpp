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

#include "common/util.h"
#include "wizardry/game/block_maze.h"
#include "wizardry/data/scenario_data.h"
#include "wizardry/game/maze.h"

namespace Wizardry {

BlockMaze::BlockMaze() {
	memset(_walls, 0, sizeof(_walls));
	memset(_blockX, 0, sizeof(_blockX));
	memset(_blockY, 0, sizeof(_blockY));
	memset(_seedX, 0, sizeof(_seedX));
	memset(_seedY, 0, sizeof(_seedY));
	memset(_tableOf, 0, sizeof(_tableOf));
	memset(_encounterChance, 0, sizeof(_encounterChance));
	_noMalor = 0;
	memset(_encounterTables, 0, sizeof(_encounterTables));
}

bool BlockMaze::load(const ScenarioData &scenario, int level) {
	if (level < 1 || level > (int)scenario.blockLevels.size())
		return false;

	*this = scenario.blockLevels[level - 1];
	return true;
}

int BlockMaze::blockX(uint block) const {
	return block < kBlocks ? _blockX[block] : 0;
}

int BlockMaze::blockY(uint block) const {
	return block < kBlocks ? _blockY[block] : 0;
}

void BlockMaze::setBlock(uint block, int x, int y) {
	if (block >= kBlocks)
		return;
	_blockX[block] = x;
	_blockY[block] = y;
}

bool BlockMaze::findBlock(int x, int y, uint &block, int &bx, int &by) const {
	for (uint b = 0; b < kBlocks; ++b) {
		bx = x - blockX(b);
		by = y - blockY(b);
		if (bx >= 0 && bx < kBlockSize && by >= 0 && by < kBlockSize) {
			block = b;
			return true;
		}
	}
	return false;
}

bool BlockMaze::findWall(int x, int y, int side, uint &which, uint &block, int &bx, int &by) const {
	// South and west are the north and east walls of the next square
	which = 1;
	switch (side & 3) {
	case kEast:
		which = 0;
		break;
	case kSouth:
		--y;
		break;
	case kWest:
		which = 0;
		--x;
		break;
	default:
		break;
	}
	return findBlock(x, y, block, bx, by);
}

uint BlockMaze::wall(int x, int y, int side) const {
	uint which, block;
	int bx, by;
	if (!findWall(x, y, side, which, block, bx, by))
		return kWall;
	return _walls[which][block][bx][by];
}

void BlockMaze::setWall(int x, int y, int side, uint value) {
	uint which, block;
	int bx, by;
	if (findWall(x, y, side, which, block, bx, by))
		_walls[which][block][bx][by] = value & 3;
}

uint BlockMaze::blockWall(uint block, int bx, int by, bool north) const {
	if (block >= kBlocks || bx < 0 || bx >= kBlockSize || by < 0 || by >= kBlockSize)
		return kWall;
	return _walls[north ? 1 : 0][block][bx][by];
}

void BlockMaze::setBlockWall(uint block, int bx, int by, bool north, uint value) {
	if (block < kBlocks && bx >= 0 && bx < kBlockSize && by >= 0 && by < kBlockSize)
		_walls[north ? 1 : 0][block][bx][by] = value & 3;
}

void BlockMaze::setSquareC(uint index, int16 c) {
	if (index < kSquares)
		_squares[index].c = c;
}

void BlockMaze::setSquare(uint index, const Square &square) {
	if (index < kSquares)
		_squares[index] = square;
}

bool BlockMaze::areaSeed(uint set, uint block, uint index, int &bx, int &by) const {
	bx = by = 0;
	if (set >= kAreaSets || block >= kBlocks || index >= kAreaSeeds)
		return false;
	bx = _seedX[set][block][index];
	by = _seedY[set][block][index];
	return bx > 0 || by > 0;
}

void BlockMaze::setAreaSeed(uint set, uint block, uint index, int bx, int by) {
	if (set >= kAreaSets || block >= kBlocks || index >= kAreaSeeds)
		return;
	_seedX[set][block][index] = bx & 7;
	_seedY[set][block][index] = by & 7;
}

bool BlockMaze::noMalor(uint block) const {
	return block < kBlocks && (_noMalor & (1 << block)) != 0;
}

void BlockMaze::setNoMalor(uint block, bool on) {
	if (block >= kBlocks)
		return;
	if (on)
		_noMalor |= 1 << block;
	else
		_noMalor &= ~(1 << block);
}

const char *BlockMaze::typeName(uint type) {
	static const char *const kNames[] = {
		"UNUSED", "PASSAGE", "CONVEYOR", "FEE", "FIGHT", "NOTHING", "NEEDS ITEM", "EXITS",
		"MESSAGE", "PIT", "SET WALLS", "SET FLAG", "CHOICE", "RIDDLE", "POOL", "OTHER"
	};
	return type < ARRAYSIZE(kNames) ? kNames[type] : "?";
}

void BlockMaze::decodePlace(int16 place, int &level, uint &block, int &x, int &y) {
	x = place & 7;
	y = (place >> 3) & 7;
	block = (place >> 6) & 15;
	level = (place >> 10) & 15;
}

uint BlockMaze::squaresAt(int x, int y, uint *indices, uint max, const uint16 *flags) const {
	uint block;
	int bx, by;
	if (!findBlock(x, y, block, bx, by))
		return 0;

	uint count = 0;
	for (uint i = 0; i < kSquares && count < max; ++i) {
		const Square &s = _squares[i];
		if (flags && ((flags[s.flag / 16] >> (s.flag % 16)) & 1))
			continue;
		if (s.type && s.block == block && s.x == bx && s.y == by)
			indices[count++] = i;
	}
	return count;
}

uint BlockMaze::encounterChance(uint block, uint which) const {
	return (block < kBlocks && which < 2) ? _encounterChance[block][which] : 0;
}

void BlockMaze::setEncounterChance(uint block, uint which, uint chance) {
	if (block < kBlocks && which < 2)
		_encounterChance[block][which] = chance;
}

uint BlockMaze::encounterTableOf(uint block, uint which) const {
	return (block < kBlocks && which < kTablesOfBlock) ? _tableOf[block][which] : 0;
}

void BlockMaze::setEncounterTableOf(uint block, uint which, uint table) {
	if (block < kBlocks && which < kTablesOfBlock)
		_tableOf[block][which] = table & 15;
}

int BlockMaze::encounterTable(uint table, uint which) const {
	return (table < kEncounterTables && which < kEncounterFields) ? _encounterTables[table][which] : 0;
}

void BlockMaze::setEncounterTable(uint table, uint which, int value) {
	if (table < kEncounterTables && which < kEncounterFields)
		_encounterTables[table][which] = (int16)value;
}

} // End of namespace Wizardry
