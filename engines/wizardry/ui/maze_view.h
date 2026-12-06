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

#ifndef WIZARDRY_UI_MAZE_VIEW_H
#define WIZARDRY_UI_MAZE_VIEW_H

#include "wizardry/game/maze.h"
#include "wizardry/game/random.h"
#include "wizardry/gfx/text_window.h"

namespace Wizardry {

/**
 * Draws the view into the maze as the original does: with glyphs of the
 * character set, into the 36 x 20 tiles inside the main window. Up to four
 * squares ahead are shown with light, two without.
 *
 * The lists of runs of glyphs are those of the original program, one list
 * for each depth and for a wall, an opening or a door on each side.
 *
 * Japanese Wizardry I (PC-98 and the other Japanese machines) draws the
 * same runs but knows no shading of dark squares beside or ahead: walking
 * the view into a dark square whose third number is 0 fills what is left
 * of the view with glyph 96 and ends it. A hidden door there shows as a
 * door in a lit square with light, or one time in six without.
 *
 * Stairs, elevators and special squares show as marks on the floor or
 * the ceiling of the party's square, the square ahead, and the squares
 * beside them that no wall hides. The Japanese character sets have the
 * same glyphs for them.
 */
class MazeViewDrawer {
public:
	enum {
		kWidth = 36,
		kHeight = 20
	};

	/**
	 * The glyphs and the shape of a mark, for a square on the left, on the
	 * right or straight ahead
	 */
	struct FeatureShape {
		uint16 downLeft, downRight;   ///< edges of a hole in the floor
		uint16 upLeft, upRight;       ///< edges of a hole in the ceiling
		uint16 markLeft, markRight;   ///< edges of the mark of a special square
		int leftCells, rightCells;    ///< edge glyphs beyond the first
		int colStep, widthStep;       ///< from one row to the next
	};

private:
	TextWindow &_window;
	const MazeLevel &_level;
	const MazeState &_state;
	bool _lit;
	bool _japanese;
	Dice *_dice;

	// The view point and what was found around it
	int _x, _y;
	bool _squareLit;           ///< false in a dark square that light does not reach
	uint _front, _left, _right;   ///< wall values; for an open side, the wall beyond it
	bool _leftWall, _rightWall;   ///< a wall or door on that side of the square
	bool _aheadVisible;
	bool _leftVisible, _rightVisible;
	bool _leftAheadVisible, _rightAheadVisible;

	// Columns still to be drawn into: what lies outside is hidden
	// behind nearer walls
	int _clipLeft, _clipRight;
	bool _done;
	int _markX = -1, _markY = -1;   ///< another square with a special's mark
	bool _markSeen = false;

	void run(int x, int y, int dx, int dy, int count, uint16 glyph);
	void tile(int x, int y, uint16 glyph) { run(x, y, 0, 0, 1, glyph); }
	void dark(int x, int y, int columns, int rows);
	void slantDown(int x, int y, int columns, int rows, int clipLeft);
	void slantUp(int x, int y, int columns, int rows, int clipRight);
	void fillDark();

	bool squareVisible(int right, int forward) const;
	uint wallAt(int right, int side) const;
	uint showHidden(uint wall) const;
	void advance();
	void scanWalls();

	void featureRows(const FeatureShape &shape, int col, int row, int rows, uint16 left, uint16 fill,
		uint16 right);
	void featureAt(const FeatureShape &shape, int col, int row, int rows, int x, int y);
	void drawFeatures(int col, int row, int spacing, int clipLeft, int clipRight);

	void depth0();
	void depth1();
	void depth2();
	void depth3();

public:
	/**
	 * @param japanese  Draw as Japanese Wizardry I does
	 * @param dice      For Japanese Wizardry I's hidden doors; without
	 *                  dice they never show by luck
	 */
	MazeViewDrawer(TextWindow &window, const MazeLevel &level, const MazeState &state, bool lit,
		bool japanese = false, Dice *dice = nullptr);

	/** Wizardry IV, RUNNER 13: a square drawn with a special's mark as well */
	void setMark(int x, int y) {
		_markX = x;
		_markY = y;
	}
	/** Whether the mark of setMark() was drawn */
	bool markSeen() const { return _markSeen; }

	void draw();
};

} // End of namespace Wizardry

#endif
