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
#include "common/util.h"
#include "wizardry/game/block_maze.h"
#include "wizardry/game/maze.h"

namespace Wizardry {

// Offsets in the two records, the second after the first. The walls are
// [block][x] words of eight two-bit y fields: north is along the fields,
// as RUNNER 61 and 86 step and look.
enum {
	kOfsEastWalls = 0,
	kOfsNorthWalls = 256,
	kOfsBlockY = 512,          // a byte each
	kOfsBlockX = 528,
	kOfsAreaSeeds = 544,       // REWARDS 83: three sets of x, y words
	kOfsEncounterTableOf = 736,  // a word each, four bits for each table
	kOfsEncounterChance = 768,   // a byte pair each
	kOfsNoMalor = 800,           // a bit for each block
	kOfsEncounterTables = 802,   // twelve of five words
	kOfsSquareType = BlockMaze::kRecordSize,   // four bits each
	kOfsSquareY = kOfsSquareType + 48,         // three bits each, five to a word
	kOfsSquareX = kOfsSquareType + 88,
	kOfsSquareBlock = kOfsSquareType + 128,    // four bits each
	kOfsSquareFlag = kOfsSquareType + 176,     // six bits each, two to a word
	kOfsSquareA = kOfsSquareType + 272,
	kOfsSquareB = kOfsSquareType + 464,
	kOfsSquareC = kOfsSquareType + 560
};

BlockMaze::BlockMaze() {
	memset(_data, 0, sizeof(_data));
}

uint BlockMaze::word(uint offset) const {
	return READ_LE_UINT16(_data + offset);
}

uint BlockMaze::field(uint offset, uint index, uint perWord, uint bits) const {
	return (word(offset + index / perWord * 2) >> (index % perWord * bits)) & ((1 << bits) - 1);
}

void BlockMaze::parseSquares() {
	for (uint i = 0; i < kSquares; ++i) {
		Square &s = _squares[i];
		s.type = field(kOfsSquareType, i, 4, 4);
		s.x = field(kOfsSquareX, i, 5, 3);
		s.y = field(kOfsSquareY, i, 5, 3);
		s.block = field(kOfsSquareBlock, i, 4, 4);
		s.flag = field(kOfsSquareFlag, i, 2, 6);
		s.a = READ_LE_INT16(_data + kOfsSquareA + i * 2);
		s.b = _data[kOfsSquareB + i];
		s.c = READ_LE_INT16(_data + kOfsSquareC + i * 2);
	}
}

bool BlockMaze::load(const ScenarioFile &scenario, int level) {
	if (level < 1 || scenario.type(kRecordMaze).recordSize < kRecordSize ||
			scenario.type(kRecordMazeExtra).recordSize < kExtraSize)
		return false;
	const byte *first = scenario.record(kRecordMaze, level - 1);
	const byte *second = scenario.record(kRecordMazeExtra, level - 1);
	if (!first || !second)
		return false;

	memcpy(_data, first, kRecordSize);
	memcpy(_data + kRecordSize, second, kExtraSize);
	parseSquares();
	return true;
}

void BlockMaze::setData(const byte *data) {
	memcpy(_data, data, kDataSize);
	parseSquares();
}

int BlockMaze::blockX(uint block) const {
	return _data[kOfsBlockX + block];
}

int BlockMaze::blockY(uint block) const {
	return _data[kOfsBlockY + block];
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

uint BlockMaze::wall(int x, int y, int side) const {
	// South and west are the north and east walls of the next square
	uint offset = kOfsNorthWalls;
	switch (side & 3) {
	case kEast:
		offset = kOfsEastWalls;
		break;
	case kSouth:
		--y;
		break;
	case kWest:
		offset = kOfsEastWalls;
		--x;
		break;
	default:
		break;
	}

	uint block;
	int bx, by;
	if (!findBlock(x, y, block, bx, by))
		return kWall;
	return (word(offset + (block * kBlockSize + bx) * 2) >> (by * 2)) & 3;
}

void BlockMaze::setWall(int x, int y, int side, uint value) {
	uint offset = kOfsNorthWalls;
	switch (side & 3) {
	case kEast:
		offset = kOfsEastWalls;
		break;
	case kSouth:
		--y;
		break;
	case kWest:
		offset = kOfsEastWalls;
		--x;
		break;
	default:
		break;
	}

	uint block;
	int bx, by;
	if (!findBlock(x, y, block, bx, by))
		return;
	byte *at = _data + offset + (block * kBlockSize + bx) * 2;
	uint16 walls = READ_LE_UINT16(at);
	walls = (walls & ~(3 << (by * 2))) | ((value & 3) << (by * 2));
	WRITE_LE_UINT16(at, walls);
}

void BlockMaze::setSquareC(uint index, int16 c) {
	if (index >= kSquares)
		return;
	WRITE_LE_INT16(_data + kOfsSquareC + index * 2, c);
	_squares[index].c = c;
}

bool BlockMaze::areaSeed(uint set, uint block, uint index, int &bx, int &by) const {
	const uint offset = kOfsAreaSeeds + set * 64 + block * 2;
	bx = field(offset + 32, index, 5, 3);
	by = field(offset, index, 5, 3);
	return bx > 0 || by > 0;
}

bool BlockMaze::noMalor(uint block) const {
	return block < kBlocks && (word(kOfsNoMalor) & (1 << block)) != 0;
}

const char *BlockMaze::typeName(uint type) {
	static const char *const NAMES[] = {
		"UNUSED", "PASSAGE", "CONVEYOR", "FEE", "FIGHT", "NOTHING", "NEEDS ITEM", "EXITS",
		"MESSAGE", "PIT", "SET WALLS", "SET FLAG", "CHOICE", "RIDDLE", "POOL", "OTHER"
	};
	return type < ARRAYSIZE(NAMES) ? NAMES[type] : "?";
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
	return _data[kOfsEncounterChance + block * 2 + which];
}

uint BlockMaze::encounterTableOf(uint block, uint which) const {
	return field(kOfsEncounterTableOf + block * 2, which, 4, 4);
}

void BlockMaze::setEncounterTableOf(uint block, uint which, uint table) {
	if (block >= kBlocks || which >= 4)
		return;
	byte *at = _data + kOfsEncounterTableOf + block * 2;
	uint16 tables = READ_LE_UINT16(at);
	tables = (tables & ~(15 << (which * 4))) | ((table & 15) << (which * 4));
	WRITE_LE_UINT16(at, tables);
}

int BlockMaze::encounterTable(uint table, uint which) const {
	return READ_LE_INT16(_data + kOfsEncounterTables + (table * 5 + which) * 2);
}

} // End of namespace Wizardry
