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

#ifndef WIZARDRY_VIEWS_MAZE_MAP_VIEW_H
#define WIZARDRY_VIEWS_MAZE_MAP_VIEW_H

#include "wizardry/game/block_maze.h"
#include "wizardry/game/maze.h"
#include "wizardry/views/tile_view.h"

namespace Wizardry {
namespace InMaze {

/**
 * The automap of Llylgamyn Saga: the squares of the level the party has
 * stood on, with a legend. Any key goes back to the maze.
 */
class MapView : public TileView {
protected:
	void drawTiles(TextWindow &window) override;

public:
	MapView() : TileView("Maze.Map", false) {}

	bool msgKeypress(const KeypressMessage &msg) override;
	bool msgMouseDown(const MouseDownMessage &msg) override;

	/**
	 * The framed map with the position and the legend beside it: 22 rows
	 * from frameRow, 37 columns
	 * @param explored  nullptr: every square
	 */
	static void drawMap(TextWindow &window, const MazeLevel &level, int levelNumber,
		const ExploredMap *explored, const MazeState &party, int frameRow);

	/**
	 * The same for a level of Wizardry V: the 20 x 20 squares round the
	 * party, and beside them the block and the special squares it stands on
	 */
	static void drawBlockMap(TextWindow &window, const BlockMaze &level, int levelNumber,
		const MazeState &party, int frameRow);
};

} // End of namespace InMaze
} // End of namespace Wizardry

#endif
