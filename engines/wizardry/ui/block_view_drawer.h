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

#ifndef WIZARDRY_UI_BLOCK_VIEW_DRAWER_H
#define WIZARDRY_UI_BLOCK_VIEW_DRAWER_H

#include "wizardry/game/block_walk.h"
#include "wizardry/gfx/text_window.h"

namespace Wizardry {

/** The view of Wizardry V's maze (RUNNER 9 to 46), on a grid of 36 by 20 */
class BlockViewDrawer {
public:
	enum {
		kCols = 36,
		kRows = 20,
		kDepths = 4
	};

	/** One run of glyphs; a count of 1 is a single glyph */
	struct Run {
		int8 x, y, dx, dy, count;
		uint8 glyph;
	};

private:
	const BlockMaze &_level;
	const BlockAreas &_areas;
	const BlockMazeState &_state;
	const uint16 _doorEdgeGlyph;
	uint16 _grid[kRows][kCols];
	int _clipLeft = 0, _clipRight = kCols - 1;
	int _x = 0, _y = 0;        ///< the square looked at
	int _depth = 0;
	bool _wallsDone = false;
	bool _mayJump = true;      ///< RUNNER 9 local 13: one silent passage followed
	uint _front = 0, _left = 0, _right = 0;   ///< RUNNER 9 locals 11, 12, 10
	bool _leftClosed = false, _rightClosed = false;   ///< locals 15, 14

	void run(const Run &r);
	void runs(const Run *list, uint count);
	/** RUNNER 18: the wall ahead of the square @p right squares to the side */
	uint wallAhead(int right) const;
	/** RUNNER 21 */
	void findWalls();
	/** RUNNER 17: false where the view ends, in the dark */
	bool stepForward();
	/** RUNNER 23, 29, 35, 41: false where a wall ahead ends the view */
	bool drawDepth(int depth);
	/** RUNNER 16: @p glyphs are the first left one, the fill and the first right one */
	void drawMark(const uint8 *glyphs, int style, int col, int row, int lines);
	/** RUNNER 15: the marks of the special squares at a place */
	void drawSquareMarks(int x, int y, int style, int col, int row, int lines);
	/** RUNNER 14: the marks ahead and on the open sides, within the clip before the walls */
	void drawMarks(int depth, int clipLeft, int clipRight);

public:
	BlockViewDrawer(const BlockMaze &level, const BlockAreas &areas, const BlockMazeState &state,
		uint16 doorEdgeGlyph);

	void draw(TextWindow &window);
};

} // End of namespace Wizardry

#endif
