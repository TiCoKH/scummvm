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

#include "wizardry/ui/block_view_drawer.h"
#include "common/util.h"
#include "wizardry/game/maze.h"

namespace Wizardry {

namespace {

typedef BlockViewDrawer::Run Run;

enum {
	kGlyphDark = 96
};

// Depth 1: RUNNER 24 to 28
const Run LEFT_WALL_1[] = { { 1, 0, 0, 1, 20, 12 }, { 8, 0, 1, 1, 2, 14 }, { 9, 2, 0, 1, 16, 12 }, { 9, 18, -1, 1, 2, 13 } };
const Run LEFT_WALL_DOOR_1[] = { { 3, 0, 0, 1, 20, 12 }, { 6, 0, 1, 1, 2, 14 }, { 7, 2, 0, 1, 18, 12 } };
const Run LEFT_OPEN_1[] = { { 0, 1, 1, 0, 10, 9 }, { 0, 18, 1, 0, 10, 10 }, { 9, 2, 0, 1, 16, 12 } };
const Run LEFT_OPEN_DOOR_1[] = { { 0, 3, 1, 0, 8, 9 }, { 7, 4, 0, 1, 14, 12 } };
const Run RIGHT_WALL_1[] = { { 34, 0, 0, 1, 20, 11 }, { 27, 0, -1, 1, 2, 13 }, { 26, 2, 0, 1, 16, 11 }, { 27, 19, -1, -1, 2, 14 } };
const Run RIGHT_WALL_DOOR_1[] = { { 32, 0, 0, 1, 20, 11 }, { 29, 0, -1, 1, 2, 13 }, { 28, 2, 0, 1, 18, 11 } };
const Run RIGHT_OPEN_1[] = { { 26, 1, 1, 0, 10, 9 }, { 26, 18, 1, 0, 10, 10 }, { 26, 2, 0, 1, 16, 11 } };
const Run RIGHT_OPEN_DOOR_1[] = { { 28, 3, 1, 0, 8, 9 }, { 28, 4, 0, 1, 14, 11 } };
const Run FRONT_1[] = { { 10, 1, 1, 0, 16, 9 }, { 9, 2, 0, 1, 16, 12 }, { 10, 18, 1, 0, 16, 10 }, { 26, 2, 0, 1, 16, 11 } };
const Run FRONT_DOOR_1[] = { { 12, 3, 1, 0, 12, 9 }, { 11, 4, 0, 1, 14, 12 }, { 24, 4, 0, 1, 14, 11 } };

// Depth 2: RUNNER 30 to 34
const Run LEFT_WALL_2[] = { { 9, 2, 0, 1, 16, 12 }, { 10, 2, 1, 1, 4, 14 }, { 13, 6, 0, 1, 8, 12 }, { 10, 17, 1, -1, 4, 13 } };
const Run LEFT_WALL_DOOR_2[] = { { 10, 4, 0, 1, 13, 12 }, { 11, 4, 1, 1, 2, 14 }, { 12, 6, 0, 1, 9, 12 } };
const Run LEFT_OPEN_2[] = { { 6, 5, 1, 0, 8, 9 }, { 6, 14, 1, 0, 8, 10 }, { 5, 6, 0, 1, 8, 12 }, { 13, 6, 0, 1, 8, 12 } };
const Run LEFT_OPEN_DOOR_2[] = { { 7, 6, 1, 0, 6, 9 }, { 6, 7, 0, 1, 7, 12 }, { 12, 7, 0, 1, 7, 12 } };
const Run RIGHT_WALL_2[] = { { 26, 2, 0, 1, 16, 11 }, { 25, 2, -1, 1, 4, 13 }, { 22, 6, 0, 1, 8, 11 }, { 25, 17, -1, -1, 4, 14 } };
const Run RIGHT_WALL_DOOR_2[] = { { 25, 4, 0, 1, 13, 11 }, { 24, 4, -1, 1, 2, 13 }, { 23, 6, 0, 1, 9, 11 } };
const Run RIGHT_OPEN_2[] = { { 22, 5, 1, 0, 8, 9 }, { 22, 14, 1, 0, 8, 10 }, { 22, 6, 0, 1, 8, 11 }, { 30, 6, 0, 1, 8, 11 } };
const Run RIGHT_OPEN_DOOR_2[] = { { 23, 6, 1, 0, 6, 9 }, { 23, 7, 0, 1, 7, 11 }, { 29, 7, 0, 1, 7, 11 } };
const Run FRONT_2[] = { { 14, 5, 1, 0, 8, 9 }, { 13, 6, 0, 1, 8, 12 }, { 14, 14, 1, 0, 8, 10 }, { 22, 6, 0, 1, 8, 11 } };
const Run FRONT_DOOR_2[] = { { 15, 6, 1, 0, 6, 9 }, { 14, 7, 0, 1, 7, 12 }, { 21, 7, 0, 1, 7, 11 } };

// Depth 3: RUNNER 36 to 40
const Run LEFT_WALL_3[] = { { 13, 6, 0, 1, 8, 12 }, { 14, 6, 1, 1, 2, 14 }, { 15, 8, 0, 1, 4, 12 }, { 15, 12, -1, 1, 2, 13 } };
const Run LEFT_WALL_DOOR_3[] = {
	{ 14, 7, 0, 0, 1, 26 }, { 15, 7, 0, 0, 1, 27 }, { 14, 8, 0, 1, 5, 15 }, { 15, 8, 0, 1, 4, 28 },
	{ 14, 13, 0, 0, 1, 25 }, { 15, 12, 0, 0, 1, 25 }
};
const Run LEFT_OPEN_3[] = { { 12, 7, 1, 0, 4, 9 }, { 12, 12, 1, 0, 4, 10 }, { 11, 8, 0, 1, 4, 12 }, { 15, 8, 0, 1, 4, 12 } };
const Run LEFT_OPEN_DOOR_3[] = { { 13, 8, 1, 0, 2, 9 }, { 12, 9, 0, 1, 3, 12 }, { 14, 9, 0, 1, 3, 12 } };
const Run RIGHT_WALL_3[] = { { 22, 6, 0, 1, 8, 11 }, { 21, 6, -1, 1, 2, 13 }, { 20, 8, 0, 1, 4, 11 }, { 21, 13, -1, -1, 2, 14 } };
const Run RIGHT_WALL_DOOR_3[] = {
	{ 21, 7, 0, 0, 1, 30 }, { 20, 7, 0, 0, 1, 31 }, { 20, 8, 0, 1, 4, 128 }, { 21, 8, 0, 1, 5, 19 },
	{ 20, 12, 0, 0, 1, 29 }, { 21, 13, 0, 0, 1, 29 }
};
const Run RIGHT_OPEN_3[] = { { 20, 7, 1, 0, 4, 9 }, { 20, 12, 1, 0, 4, 10 }, { 20, 8, 0, 1, 4, 11 }, { 24, 8, 0, 1, 4, 11 } };
const Run RIGHT_OPEN_DOOR_3[] = { { 21, 8, 1, 0, 2, 9 }, { 21, 9, 0, 1, 3, 11 }, { 23, 9, 0, 1, 3, 11 } };
const Run FRONT_3[] = { { 16, 7, 1, 0, 4, 9 }, { 15, 8, 0, 1, 4, 12 }, { 16, 12, 1, 0, 4, 10 }, { 20, 8, 0, 1, 4, 11 } };
const Run FRONT_DOOR_3[] = { { 17, 8, 1, 0, 2, 9 }, { 16, 9, 0, 1, 3, 12 }, { 19, 9, 0, 1, 3, 11 } };

// Depth 4: RUNNER 42 to 46
const Run LEFT_WALL_4[] = { { 16, 8, 0, 0, 1, 14 }, { 16, 11, 0, 0, 1, 13 }, { 15, 8, 0, 1, 4, 12 }, { 16, 9, 0, 1, 2, 12 } };
const Run LEFT_WALL_DOOR_4[] = { { 16, 8, 0, 0, 1, 24 }, { 16, 9, 0, 0, 1, 17 }, { 16, 10, 0, 0, 1, 17 }, { 16, 11, 0, 0, 1, 23 } };
const Run LEFT_OPEN_4[] = { { 15, 8, 1, 0, 2, 9 }, { 15, 11, 1, 0, 2, 10 }, { 14, 9, 0, 1, 2, 12 }, { 16, 9, 0, 1, 2, 12 } };
const Run LEFT_OPEN_DOOR_4[] = { { 15, 9, 0, 0, 1, 16 }, { 16, 9, 0, 0, 1, 94 }, { 15, 10, 0, 0, 1, 15 }, { 16, 10, 0, 0, 1, 28 } };
const Run RIGHT_WALL_4[] = { { 19, 8, 0, 0, 1, 13 }, { 19, 11, 0, 0, 1, 14 }, { 19, 9, 0, 1, 2, 11 }, { 20, 8, 0, 1, 4, 11 } };
const Run RIGHT_WALL_DOOR_4[] = { { 19, 8, 0, 0, 1, 22 }, { 19, 9, 0, 0, 1, 21 }, { 19, 10, 0, 0, 1, 21 }, { 19, 11, 0, 0, 1, 20 } };
const Run RIGHT_OPEN_4[] = { { 19, 8, 1, 0, 2, 9 }, { 19, 11, 1, 0, 2, 10 }, { 19, 9, 0, 1, 2, 11 }, { 21, 9, 0, 1, 2, 11 } };
const Run RIGHT_OPEN_DOOR_4[] = { { 19, 9, 0, 0, 1, 92 }, { 19, 10, 0, 0, 1, 93 }, { 20, 9, 0, 0, 1, 18 }, { 20, 10, 0, 0, 1, 19 } };
const Run FRONT_4[] = { { 17, 8, 1, 0, 2, 9 }, { 17, 11, 1, 0, 2, 10 }, { 16, 9, 0, 1, 2, 12 }, { 19, 9, 0, 1, 2, 11 } };
const Run FRONT_DOOR_4[] = { { 17, 9, 0, 0, 1, 16 }, { 18, 9, 0, 0, 1, 18 }, { 17, 10, 0, 0, 1, 15 }, { 18, 10, 0, 0, 1, 19 } };

struct Part {
	const Run *runs;
	uint count;
};

#define PART(list) { list, ARRAYSIZE(list) }

/** What one depth draws, and where it hides what lies beyond on each side */
struct Depth {
	Part leftWall, leftWallDoor, leftOpen, leftOpenDoor;
	Part rightWall, rightWallDoor, rightOpen, rightOpenDoor;
	Part front, frontDoor;
	int clipLeft, clipRight;
};

const Depth DEPTHS[BlockViewDrawer::kDepths] = {
	{ PART(LEFT_WALL_1), PART(LEFT_WALL_DOOR_1), PART(LEFT_OPEN_1), PART(LEFT_OPEN_DOOR_1),
	  PART(RIGHT_WALL_1), PART(RIGHT_WALL_DOOR_1), PART(RIGHT_OPEN_1), PART(RIGHT_OPEN_DOOR_1),
	  PART(FRONT_1), PART(FRONT_DOOR_1), 10, 25 },
	{ PART(LEFT_WALL_2), PART(LEFT_WALL_DOOR_2), PART(LEFT_OPEN_2), PART(LEFT_OPEN_DOOR_2),
	  PART(RIGHT_WALL_2), PART(RIGHT_WALL_DOOR_2), PART(RIGHT_OPEN_2), PART(RIGHT_OPEN_DOOR_2),
	  PART(FRONT_2), PART(FRONT_DOOR_2), 14, 21 },
	{ PART(LEFT_WALL_3), PART(LEFT_WALL_DOOR_3), PART(LEFT_OPEN_3), PART(LEFT_OPEN_DOOR_3),
	  PART(RIGHT_WALL_3), PART(RIGHT_WALL_DOOR_3), PART(RIGHT_OPEN_3), PART(RIGHT_OPEN_DOOR_3),
	  PART(FRONT_3), PART(FRONT_DOOR_3), 16, 19 },
	{ PART(LEFT_WALL_4), PART(LEFT_WALL_DOOR_4), PART(LEFT_OPEN_4), PART(LEFT_OPEN_DOOR_4),
	  PART(RIGHT_WALL_4), PART(RIGHT_WALL_DOOR_4), PART(RIGHT_OPEN_4), PART(RIGHT_OPEN_DOOR_4),
	  PART(FRONT_4), PART(FRONT_DOOR_4), 17, 18 }
};

#undef PART

/**
 * RUNNER 14: the marks of the square ahead, the one left and the one
 * right. The left and right glyphs are followed by as many more codes.
 */
struct MarkStyle {
	uint8 floor[3];
	uint8 ceiling[3];
	uint8 low[3];
	int8 leftMore, rightMore;
	int8 dx, dWidth;      // for each line further out
};

enum {
	kMarkAhead,
	kMarkLeft,
	kMarkRight
};

const MarkStyle MARK_STYLES[] = {
	{ { 97, 98, 99 }, { 100, 98, 101 }, { 102, 103, 104 }, 0, 0, -1, 2 },
	{ { 107, 98, 101 }, { 111, 98, 99 }, { 115, 103, 106 }, 1, 0, -2, 1 },
	{ { 100, 98, 109 }, { 97, 98, 113 }, { 105, 103, 117 }, 0, 1, 1, 1 }
};

/** RUNNER 23, 29: where the marks of depths 1 and 2 start */
const int8 MARK_COLS[] = { 10, 14 };
const int8 MARK_ROWS[] = { 19, 15 };
const int8 MARK_SIDES[] = { 18, 10 };

/** RUNNER 17: the rows a dark square fills, by depth from 1 to 5 */
const int8 DARK_ROWS[5][2] = { { 0, 19 }, { 2, 17 }, { 6, 13 }, { 8, 11 }, { 9, 10 } };

} // End of anonymous namespace

BlockViewDrawer::BlockViewDrawer(const BlockMaze &level, const BlockAreas &areas, const BlockMazeState &state) :
		_level(level), _areas(areas), _state(state) {
	for (int row = 0; row < kRows; ++row) {
		for (int col = 0; col < kCols; ++col)
			_grid[row][col] = ' ';
	}
}

void BlockViewDrawer::run(const Run &r) {
	int x = r.x, y = r.y;
	for (int i = 0; i < r.count; ++i, x += r.dx, y += r.dy) {
		if (x >= _clipLeft && x <= _clipRight && y >= 0 && y < kRows)
			_grid[y][x] = r.glyph;
	}
}

void BlockViewDrawer::runs(const Run *list, uint count) {
	for (uint i = 0; i < count; ++i)
		run(list[i]);
}

uint BlockViewDrawer::wallAhead(int right) const {
	int x = _x, y = _y;
	BlockWalk::offset(x, y, _state.facing, right, 0);
	return BlockWalk::wall(_level, x, y, _state.facing);
}

void BlockViewDrawer::findWalls() {
	if (_wallsDone)
		return;
	_wallsDone = true;

	_front = wallAhead(0);
	_left = BlockWalk::wall(_level, _x, _y, _state.facing + 3);
	_right = BlockWalk::wall(_level, _x, _y, _state.facing + 1);

	// Where a side is open, the wall ahead of the square there shows
	_leftClosed = _left != kOpen;
	if (!_leftClosed)
		_left = wallAhead(-1);
	_rightClosed = _right != kOpen;
	if (!_rightClosed)
		_right = wallAhead(1);
}

bool BlockViewDrawer::stepForward() {
	++_depth;
	_wallsDone = false;
	BlockWalk::offset(_x, _y, _state.facing, 0, 1);

	uint indices[BlockMaze::kSquares];
	const uint count = _level.squaresAt(_x, _y, indices, BlockMaze::kSquares, _state.levelFlags());
	const bool dark = _areas.has(BlockAreas::kAreaDark, _level, _x, _y);
	if (BlockWalk::inRock(_level, _x, _y) || (!count && !dark)) {
		findWalls();
		return true;
	}

	if (dark) {
		const Run fill = { (int8)_clipLeft, 0, 1, 0, (int8)(_clipRight - _clipLeft + 1), kGlyphDark };
		const int depth = MIN(_depth, 5) - 1;
		for (int row = DARK_ROWS[depth][0]; row <= DARK_ROWS[depth][1]; ++row) {
			Run r = fill;
			r.y = row;
			run(r);
		}
		return false;
	}

	for (uint i = 0; i < count && _mayJump; ++i) {
		const BlockMaze::Square &s = _level.square(indices[i]);
		if (s.type == BlockMaze::kSpecialPassage) {
			// A silent passage on the same level is seen through
			int level, bx, by;
			uint block;
			BlockMaze::decodePlace(s.c, level, block, bx, by);
			if (s.a == 7 && ((s.c >> 14) & 1) && level == _state.level) {
				_x = _level.blockX(block) + bx;
				_y = _level.blockY(block) + by;
				_wallsDone = false;
				_mayJump = false;
			}
		} else if (s.type == BlockMaze::kSpecialExits) {
			// A door marked 1 on a side shows as a wall
			findWalls();
			for (int side = 0; side < 4; ++side) {
				if (((s.c >> (8 + side * 2)) & 3) != 1)
					continue;
				switch ((_state.facing - side + 4) % 4) {
				case 0:
					if (_front == kDoor)
						_front = kWall;
					break;
				case 1:
					if (_left == kDoor)
						_left = kWall;
					break;
				case 3:
					if (_right == kDoor)
						_right = kWall;
					break;
				default:
					break;
				}
			}
		}
	}

	findWalls();
	return true;
}

bool BlockViewDrawer::drawDepth(int depth) {
	const Depth &d = DEPTHS[depth - 1];
	const int clipLeft = _clipLeft, clipRight = _clipRight;

	if (_leftClosed) {
		runs(d.leftWall.runs, d.leftWall.count);
		if (_left == kDoor)
			runs(d.leftWallDoor.runs, d.leftWallDoor.count);
		_clipLeft = d.clipLeft;
	} else if (_left != kOpen) {
		runs(d.leftOpen.runs, d.leftOpen.count);
		if (_left == kDoor)
			runs(d.leftOpenDoor.runs, d.leftOpenDoor.count);
		_clipLeft = d.clipLeft;
	}

	if (_rightClosed) {
		runs(d.rightWall.runs, d.rightWall.count);
		if (_right == kDoor)
			runs(d.rightWallDoor.runs, d.rightWallDoor.count);
		_clipRight = d.clipRight;
	} else if (_right != kOpen) {
		runs(d.rightOpen.runs, d.rightOpen.count);
		if (_right == kDoor)
			runs(d.rightOpenDoor.runs, d.rightOpenDoor.count);
		_clipRight = d.clipRight;
	}

	if (_front != kOpen) {
		runs(d.front.runs, d.front.count);
		if (_front == kDoor)
			runs(d.frontDoor.runs, d.frontDoor.count);
	}
	drawMarks(depth, clipLeft, clipRight);
	return _front == kOpen;
}

void BlockViewDrawer::drawMark(const uint8 *glyphs, int style, int col, int row, int lines) {
	const MarkStyle &s = MARK_STYLES[style];
	const int step = (row > 9) ? 1 : -1;
	int width = lines * 2 + 2;
	for (; lines > 0 && row >= 0 && row < kRows; --lines) {
		for (int i = 0; i <= s.leftMore; ++i) {
			const Run r = { (int8)(col + i), (int8)row, 0, 0, 1, (uint8)(glyphs[0] + i) };
			run(r);
		}
		const Run fill = { (int8)(col + s.leftMore + 1), (int8)row, 1, 0, (int8)width, glyphs[1] };
		run(fill);
		for (int i = 0; i <= s.rightMore; ++i) {
			const Run r = { (int8)(col + width + 1 + i), (int8)row, 0, 0, 1, (uint8)(glyphs[2] + i) };
			run(r);
		}
		col += s.dx;
		width += s.dWidth;
		row += step;
	}
}

void BlockViewDrawer::drawSquareMarks(int x, int y, int style, int col, int row, int lines) {
	// Global 348: a special square there, on or off
	uint indices[BlockMaze::kSquares];
	if (!_level.squaresAt(x, y, indices, 1))
		return;

	const MarkStyle &s = MARK_STYLES[style];
	const int ceilingRow = kRows - 1 - row;
	const uint count = _level.squaresAt(x, y, indices, BlockMaze::kSquares, _state.levelFlags());
	for (uint i = 0; i < count; ++i) {
		const BlockMaze::Square &square = _level.square(indices[i]);
		switch (square.type) {
		case BlockMaze::kSpecialPassage:
			// Stairs, ladders, ropes and shafts; b = 1 goes up
			if ((square.a >= 0 && square.a <= 2) || square.a == 5) {
				if (square.b != 1)
					drawMark(s.floor, style, col, row, lines);
				else
					drawMark(s.ceiling, style, col, ceilingRow, lines);
				return;
			}
			if (square.a == 3 && square.b == 2) {
				drawMark(s.low, style, col, row, lines);
				return;
			}
			break;
		case BlockMaze::kSpecialChoice:
			if (_state.level == 4) {
				drawMark(s.low, style, col, row, lines);
				return;
			}
			break;
		case BlockMaze::kSpecialRiddle:
			if (_state.level != 1 && _state.level != 8) {
				drawMark(s.low, style, col, row, lines);
				return;
			}
			break;
		case BlockMaze::kSpecialPool:
			drawMark(s.low, style, col, row, lines);
			return;
		case BlockMaze::kSpecialOther:
			if (square.b == 0) {
				// The elevator: openings towards the levels it reaches
				if (_state.level < ((square.c >> 8) & 0xff))
					drawMark(s.floor, style, col, row, lines);
				if (_state.level > (square.c & 0xff)) {
					drawMark(s.ceiling, style, col, ceilingRow, lines);
					return;
				}
			} else if (square.b == 1 && !((square.c >> 9) & 1)) {
				drawMark(s.low, style, col, row, lines);
				return;
			}
			break;
		default:
			break;
		}
	}
}

void BlockViewDrawer::drawMarks(int depth, int clipLeft, int clipRight) {
	if (!_mayJump || depth > 2)
		return;

	const int keptLeft = _clipLeft, keptRight = _clipRight;
	_clipLeft = clipLeft;
	_clipRight = clipRight;

	const int col = MARK_COLS[depth - 1];
	const int row = MARK_ROWS[depth - 1];
	const int lines = 16 - col;
	drawSquareMarks(_x, _y, kMarkAhead, col, row, lines);
	if (!_leftClosed) {
		int x = _x, y = _y;
		BlockWalk::offset(x, y, _state.facing, -1, 0);
		drawSquareMarks(x, y, kMarkLeft, col - MARK_SIDES[depth - 1] - 1, row, lines);
	}
	if (!_rightClosed) {
		int x = _x, y = _y;
		BlockWalk::offset(x, y, _state.facing, 1, 0);
		drawSquareMarks(x, y, kMarkRight, col + MARK_SIDES[depth - 1], row, lines);
	}

	_clipLeft = keptLeft;
	_clipRight = keptRight;
}

void BlockViewDrawer::draw(TextWindow &window) {
	// From one square back, as far as the light reaches
	_x = _state.x;
	_y = _state.y;
	BlockWalk::offset(_x, _y, _state.facing, 0, -1);

	const int deepest = (_state.light > 0) ? kDepths : 2;
	bool open = true;
	for (int depth = 1; depth <= deepest && open; ++depth)
		open = stepForward() && drawDepth(depth);
	if (open)
		stepForward();

	for (int row = 0; row < kRows; ++row) {
		for (int col = 0; col < kCols; ++col) {
			if (_grid[row][col] != ' ') {
				window.MVCURSOR(col, row);
				window.PRINTCHR(_grid[row][col]);
			}
		}
	}
}

} // End of namespace Wizardry
