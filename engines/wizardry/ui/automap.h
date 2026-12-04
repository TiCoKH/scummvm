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

/**
 * Draws the automap into a tile image, one tile for each square, in one
 * colour. The art is made for 8x8 tiles and doubled for the 16-pixel ones.
 * A square shows its walls on its own border, a dot at each corner, and
 * a 6x6 icon for its kind or for the party.
 */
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

	/**
	 * @param image  Tiles of the size of the release; they must already
	 *               be created
	 * @param ink    Colour of the lines
	 */
	AutomapDrawer(TileImage &image, byte ink) : _image(image), _ink(ink) {}

	/** One square of the map at a tile; walls are Wall values N, E, S, W */
	void drawSquare(int col, int row, const uint walls[4], int icon, int facing = kNorth);

	/** A line through the middle of a tile, for the frame */
	void drawFrameTile(int col, int row, bool up, bool down, bool left, bool right);

	/**
	 * The squares of a level the party knows, north at the top, from a tile
	 * @param explored  nullptr: every square
	 */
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
