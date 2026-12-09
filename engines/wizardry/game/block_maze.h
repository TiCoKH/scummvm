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

#ifndef WIZARDRY_GAME_BLOCK_MAZE_H
#define WIZARDRY_GAME_BLOCK_MAZE_H

#include "common/scummsys.h"

namespace Wizardry {

struct ScenarioData;

/**
 * One level of the maze of Wizardry V; DragonFormat reads and writes it as
 * the original's records of type 1 (922 bytes) and type 8 (752 bytes)
 * with the same number. A level is up to 16 blocks of
 * 8 x 8 squares, each placed at its own corner; the squares between them
 * are solid rock. Coordinates go east (x) and north (y) from 0 to 255;
 * facing 0 is north, and turning right adds one.
 * The special squares are a list of their own, not a kind per square.
 */
class BlockMaze {
public:
	enum {
		kRecordSize = 922,
		kExtraSize = 752,
		kBlocks = 16,
		kBlockSize = 8,
		kSquares = 96,
		kEncounterTables = 12,
		kEncounterFields = 5,
		kAreaSets = 3,
		kAreaSeeds = 5,
		kTablesOfBlock = 4,
		kDataSize = kRecordSize + kExtraSize,
		kLevels = 8,       ///< globals 988 and 1816: four words of flags a level
		kFlagWords = 4
	};

	/**
	 * The types of special square: RUNNER 64 acts on 1, 2, 4, 10, 11 and
	 * parts of 7 and 15, SPECIAL 1 on the rest. A place is a word of
	 * bit fields: x 0-2, y 3-5, block 6-9, level 10-13 (RUNNER 67).
	 */
	enum SpecialType {
		kSpecialUnused,
		kSpecialPassage,    ///< a: 0-3 stairs, ladder, rope, tunnel (b which, messages 730 + 4a + b), asked; 4-6 chute, shaft, trapdoor; 7 silent. c: the place
		kSpecialConveyor,   ///< a message; c: bits 8-11 the ways it may push, 0-7 how often; b: up to so many squares
		kSpecialFee,        ///< SPECIAL 40: a fee to pay or a place to search, texts from a
		kSpecialFight,      ///< RUNNER 77: monster b, or from encounter table c bits 14-15
		kSpecialNothing,    ///< acted on by neither
		kSpecialNeedsItem,  ///< SPECIAL 41: text a, then a + c high byte if the party has item b, else a + c low byte
		kSpecialExits,      ///< RUNNER 71, SPECIAL 39: the walls of the next step, two bits a side in c; text a
		kSpecialMessage,    ///< SPECIAL 9: text a
		kSpecialPit,        ///< SPECIAL 43: text a; c bit 12 levitation floats over
		kSpecialSetWalls,   ///< RUNNER 73: the walls b of the square at place c
		kSpecialSetFlag,    ///< RUNNER 75: flag c bits 0-7 of level bits 8-11, cleared, set or toggled (bits 12-13), if flags a and b allow
		kSpecialChoice,     ///< SPECIAL 45: things to choose from, A to ^
		kSpecialRiddle,     ///< SPECIAL 42: an answer to type
		kSpecialPool,       ///< SPECIAL 28: wade or dive
		kSpecialOther       ///< by b: 0 buttons (SPECIAL 49), 1 text a and flags, 2 the block's encounter tables, 3 globals 40 and 41
	};

	/** A special square: RUNNER 5 and 15 */
	struct Square {
		uint type = 0;    ///< a SpecialType
		uint block = 0;
		int x = 0;        ///< within the block
		int y = 0;
		uint flag = 0;    ///< the level's flag (0 to 63) that turns it off once set
		int16 a = 0;      ///< a word, often a message number
		uint8 b = 0;      ///< a byte
		int16 c = 0;      ///< a word of bit fields
	};

private:
	/** [0] the east wall, [1] the north wall of each square of a block */
	byte _walls[2][kBlocks][kBlockSize][kBlockSize];
	byte _blockX[kBlocks];
	byte _blockY[kBlocks];
	byte _seedX[kAreaSets][kBlocks][kAreaSeeds];
	byte _seedY[kAreaSets][kBlocks][kAreaSeeds];
	byte _tableOf[kBlocks][kTablesOfBlock];
	byte _encounterChance[kBlocks][2];
	uint16 _noMalor;
	int16 _encounterTables[kEncounterTables][kEncounterFields];
	Square _squares[kSquares];

	/** The block and its square holding a side's wall */
	bool findWall(int x, int y, int side, uint &which, uint &block, int &bx, int &by) const;

public:
	BlockMaze();

	bool load(const ScenarioData &scenario, int level);

	int blockX(uint block) const;
	int blockY(uint block) const;
	void setBlock(uint block, int x, int y);

	/**
	 * RUNNER 2: the first block holding a square, and the square's place
	 * in it
	 * @returns false where no block is
	 */
	bool findBlock(int x, int y, uint &block, int &bx, int &by) const;

	/** The wall of a square on one side (RUNNER 7, 8 and 18), rock outside the blocks */
	uint wall(int x, int y, int side) const;
	/** REWARDS 26: a wall changed, where a block is */
	void setWall(int x, int y, int side, uint value);

	/** The east (@p north false) or north wall of a square of a block */
	uint blockWall(uint block, int bx, int by, bool north) const;
	void setBlockWall(uint block, int bx, int by, bool north, uint value);

	const Square &square(uint index) const { return _squares[index]; }
	/** REWARDS 31: a square's c word changed */
	void setSquareC(uint index, int16 c);
	void setSquare(uint index, const Square &square);

	/**
	 * REWARDS 83: the five squares of a block that each area of a set
	 * spreads from (0 fights, 1 unknown, 2 darkness)
	 * @returns false for an unused one
	 */
	bool areaSeed(uint set, uint block, uint index, int &bx, int &by) const;
	void setAreaSeed(uint set, uint block, uint index, int bx, int by);

	/** UTILITIE 3: MALOR bounces off the block */
	bool noMalor(uint block) const;
	void setNoMalor(uint block, bool on);

	/** A short name of a square's type */
	static const char *typeName(uint type);

	/** The fields of a place (RUNNER 67); level 0 for none */
	static void decodePlace(int16 place, int &level, uint &block, int &x, int &y);

	/**
	 * RUNNER 5: the special squares at a place, at most @p max of them
	 * @param flags  The level's flags: a square whose flag is set is off
	 * @returns how many there are
	 */
	uint squaresAt(int x, int y, uint *indices, uint max, const uint16 *flags = nullptr) const;

	/**
	 * RUNNER 58: the chances in 100 of the block's first two encounter
	 * tables, and the tables for each of the four (four bits each)
	 */
	uint encounterChance(uint block, uint which) const;
	void setEncounterChance(uint block, uint which, uint chance);
	uint encounterTableOf(uint block, uint which) const;
	void setEncounterTableOf(uint block, uint which, uint table);
	/** RUNNER 57: first monster, step, most steps, range, chance of a step */
	int encounterTable(uint table, uint which) const;
	void setEncounterTable(uint table, uint which, int value);
};

} // End of namespace Wizardry

#endif
