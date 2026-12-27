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

#ifndef WIZARDRY_UI_AUTOMAP_H
#define WIZARDRY_UI_AUTOMAP_H

#include "wizardry/game/maze.h"
#include "wizardry/resources/tile_image.h"

namespace Wizardry {

/** Draws the automap, one tile a square; the art is doubled for 16-pixel tiles */
class AutomapDrawer {
public:
	enum Icon {
		kIconNone = -1,
		kIconParty,
		kIconStairsUp,
		kIconStairsDown,
		kIconPit,
		kIconChute,
		kIconSpinner,
		kIconDark,
		kIconTransfer,
		kIconDamage,
		kIconElevator,
		kIconRock,
		kIconFizzle,
		kIconSpecial,
		kIconEncounter,
		kIconCount
	};

	/** The tiles of @p image must already be created */
	AutomapDrawer(TileImage &image, byte ink) : _image(image), _ink(ink) {}

	/** One square of the map at a tile; walls are Wall values N, E, S, W */
	void drawSquare(int col, int row, const uint walls[4], int icon, int facing = kNorth);

	/** A line through the middle of a tile, for the frame */
	void drawFrameTile(int col, int row, bool up, bool down, bool left, bool right);

	/** @p explored nullptr: every square */
	void drawLevel(int col, int row, const MazeLevel &level, int levelNumber,
		const ExploredMap *explored, const MazeState &party);

	/** The icon of a square's kind */
	static int iconFor(const MazeLevel &level, int levelNumber, int x, int y, const MazeState &party);

private:
	TileImage &_image;
	byte _ink;

	/** Sets a pixel of the 8x8 art, scaled to the tile */
	void plot(int col, int row, int x, int y);
};

} // End of namespace Wizardry

#endif
