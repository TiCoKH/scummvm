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

#ifndef WIZARDRY_GAME_BLOCK_WALK_H
#define WIZARDRY_GAME_BLOCK_WALK_H

#include "common/array.h"
#include "wizardry/game/block_maze.h"
#include "wizardry/game/random.h"

namespace Wizardry {

class Party;

/**
 * Wizardry V: where the party is, and what lasts while it is in the maze
 */
struct BlockMazeState {
	int16 x = 0, y = 0;        ///< globals 11 and 10
	int16 level = 1;           ///< global 9; 0 is the castle
	int16 facing = 0;          ///< global 8: 0 north, turning right adds one
	int16 previousX = 0, previousY = 0, previousLevel = 1;   ///< globals 51 to 56
	int16 light = 0;           ///< global 44: the view is four squares deep, not two
	int16 protectTime = 0;     ///< global 46: the protection ends with it
	int16 protect = 0;         ///< global 47
	int16 identify = 0;        ///< global 43
	int16 levitate = 0;        ///< global 42
	int16 timers[3] = {};      ///< globals 41, 40 and 36, counting down alike
	bool windowsOff = false;   ///< global 30: O)FF
	bool partyShown = true;    ///< global 29: S)TATUS
};

/**
 * REWARDS 83: areas of a level, each spread through open walls from
 * squares of the level's data, within one block
 */
class BlockAreas {
public:
	enum Area {
		kAreaFight,        ///< 732: fights may come
		kAreaFightOften,   ///< 860: and come more often
		kAreaUnknown,      ///< 604: not known yet
		kAreaDark,         ///< 476: nothing is seen there
		kAreaCount
	};

private:
	byte _bits[kAreaCount][BlockMaze::kBlocks][BlockMaze::kBlockSize];

	/** REWARDS 84 */
	void fill(const BlockMaze &level, uint block, int bx, int by, uint area, bool often);

public:
	BlockAreas();

	void build(const BlockMaze &level, Dice &dice);
	bool has(uint area, const BlockMaze &level, int x, int y) const;
};

/**
 * Rules for walking in the maze of Wizardry V
 */
class BlockWalk {
public:
	enum {
		kStartX = 129,   ///< SHOPS 36: block 0 of level 1, square 1,1
		kStartY = 129
	};

	/** RUNNER 13: moves a place sideways and forward as seen from a facing */
	static void offset(int &x, int &y, int facing, int right, int forward);

	/** RUNNER 86: a wall of a square; rock all round where no block is */
	static uint wall(const BlockMaze &level, int x, int y, int direction);

	/** True where no block is */
	static bool inRock(const BlockMaze &level, int x, int y);

	/** SHOPS 36: the party at the stairs of level 1 */
	static void enter(BlockMazeState &state, Party &party);

	/**
	 * RUNNER 83, 61: one step forward, the place before kept
	 * @returns false if the party ends up in rock
	 */
	static bool step(BlockMazeState &state, const BlockMaze &level);

	/** RUNNER 88: quarter turns to the right */
	static void turn(BlockMazeState &state, int by);

	/** RUNNER 81: what lasts a while runs down with each command */
	static void tickSpells(BlockMazeState &state);

	/** RUNNER 9: nothing gives light in a dark area */
	static void darkness(BlockMazeState &state, const BlockMaze &level, const BlockAreas &areas);

	/**
	 * RUNNER 56, after a step: for each member, one time in eight, the
	 * asleep or afraid may come round, poison hurts and healing works
	 * @param died  Gets the members who died of it
	 */
	static void upkeep(Party &party, Dice &dice, Common::Array<uint> &died);

	/** RUNNER 59: in rock, everyone is lost for good */
	static void lostInRock(Party &party);

	/**
	 * RUNNER 63: after each command, a fight now and then; always in some
	 * rooms, and now and then in others when the door was kicked in
	 */
	static bool encounterDue(const BlockMaze &level, const BlockAreas &areas, const BlockMazeState &state,
		bool kicked, Dice &dice);

	/** RUNNER 58 and 57: the monster from one of the block's encounter tables */
	static int encounterMonster(const BlockMaze &level, const BlockMazeState &state, Dice &dice);

	/** RUNNER 51: a BlockBattle::RoomKind */
	static int roomKind(const BlockMaze &level, const BlockAreas &areas, const BlockMazeState &state);
};

} // End of namespace Wizardry

#endif
