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

#include "wizardry/data/format/pascal_format.h"
#include "common/endian.h"

namespace Wizardry {

// Offsets in the level record. The walls are four arrays of 60 words with
// two bits for each square, indexed [x][y].
enum {
	kOfsWallsWest = 0,
	kOfsWallsSouth = 120,
	kOfsWallsEast = 240,
	kOfsWallsNorth = 360,
	kOfsFightSquares = 480,   // 40 words, one bit for each square
	kOfsSquareIndex = 560,    // 100 words, four bits for each square
	kOfsSquareType = 760,     // 4 words, four bits for each of the 16 kinds
	kOfsAux = 768,            // three arrays of 16 words
	kOfsEncounters = 864      // three tables of five words
};

static const uint16 WALL_OFFSETS[4] = { kOfsWallsNorth, kOfsWallsEast, kOfsWallsSouth, kOfsWallsWest };

/** A field of @p bits bits of an array of them, @p perWord to a word */
static uint getField(const byte *src, uint offset, uint index, uint perWord, uint bits) {
	return (READ_LE_UINT16(src + offset + index / perWord * 2) >> (index % perWord * bits)) & ((1 << bits) - 1);
}

static void orField(byte *dst, uint offset, uint index, uint perWord, uint bits, uint value) {
	byte *at = dst + offset + index / perWord * 2;
	WRITE_LE_UINT16(at, READ_LE_UINT16(at) | ((value & ((1 << bits) - 1)) << (index % perWord * bits)));
}

void PascalFormat::load(const ScenarioFile &file, ScenarioData &data) const {
	data.clear();
	data.title = file.title();
	loadLevels(file, data);
	loadMonsters(file, data, _keptExperience);
	loadRewards(file, data);
	loadItems(file, data);
	loadCharacters(file, data, _itemBase);
	loadExperience(file, data);
}

void PascalFormat::readLevel(const byte *src, MazeLevel &level) {
	enum {
		kSize = MazeLevel::kSize
	};

	level = MazeLevel();
	for (int x = 0; x < kSize; ++x) {
		for (int y = 0; y < kSize; ++y) {
			for (int side = 0; side < 4; ++side)
				level.setWall(x, y, side, getField(src, WALL_OFFSETS[side] + x * 6, y, 8, 2));
			level.setFightSquare(x, y, getField(src, kOfsFightSquares + x * 4, y, 16, 1) != 0);
			level.setSquareIndex(x, y, getField(src, kOfsSquareIndex + x * 10, y, 4, 4));
		}
	}
	for (uint kind = 0; kind < MazeLevel::kKinds; ++kind) {
		level.setSquareType(kind, getField(src, kOfsSquareType, kind, 4, 4));
		for (uint which = 0; which < MazeLevel::kAuxCount; ++which)
			level.setAux(which, kind, READ_LE_INT16(src + kOfsAux + which * 32 + kind * 2));
	}
	for (uint table = 0; table < MazeLevel::kEncounterTables; ++table) {
		for (uint field = 0; field < MazeLevel::kEncounterFields; ++field)
			level.setEncounterTable(table, field,
				READ_LE_INT16(src + kOfsEncounters + (table * MazeLevel::kEncounterFields + field) * 2));
	}
}

void PascalFormat::writeLevel(const MazeLevel &level, byte *dst) {
	enum {
		kSize = MazeLevel::kSize
	};

	memset(dst, 0, MazeLevel::kRecordSize);
	for (int x = 0; x < kSize; ++x) {
		for (int y = 0; y < kSize; ++y) {
			for (int side = 0; side < 4; ++side)
				orField(dst, WALL_OFFSETS[side] + x * 6, y, 8, 2, level.wall(x, y, side));
			orField(dst, kOfsFightSquares + x * 4, y, 16, 1, level.isFightSquare(x, y) ? 1 : 0);
			orField(dst, kOfsSquareIndex + x * 10, y, 4, 4, level.squareIndex(x, y));
		}
	}
	for (uint kind = 0; kind < MazeLevel::kKinds; ++kind) {
		orField(dst, kOfsSquareType, kind, 4, 4, level.squareType(kind));
		for (uint which = 0; which < MazeLevel::kAuxCount; ++which)
			WRITE_LE_INT16(dst + kOfsAux + which * 32 + kind * 2, level.ownAux(which, kind));
	}
	for (uint table = 0; table < MazeLevel::kEncounterTables; ++table) {
		for (uint field = 0; field < MazeLevel::kEncounterFields; ++field)
			WRITE_LE_INT16(dst + kOfsEncounters + (table * MazeLevel::kEncounterFields + field) * 2,
				level.encounterTable(table, field));
	}
}

} // End of namespace Wizardry
