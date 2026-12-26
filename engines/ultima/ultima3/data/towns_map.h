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

#ifndef ULTIMA_ULTIMA3_DATA_TOWNS_MAP_H
#define ULTIMA_ULTIMA3_DATA_TOWNS_MAP_H

#include "common/array.h"
#include "ultima/ultima3/data/towns_world.h"

namespace Ultima {
namespace Ultima3 {
namespace Data {

enum TownsMoveResult {
	TMOVE_OK,
	TMOVE_BLOCKED,		// Something with a name is in the way
	TMOVE_NO_WAY,		// Counters
	TMOVE_END			// The map ends there
};

/** Map of Sosaria or of the place that the party is in */
class TownsMap {
public:
	static const int kViewTiles = 11;
	static const byte kHiddenTile = 0xff;
	static const int kLavaSteps = 7;

	bool enterWorld();
	/** Read the map of a town or castle, or of Ambrosia */
	bool enterPlace(int place);

	/** Returns TPLACE_NONE in Sosaria */
	int place() const { return _place; }
	/** Places have borders, Sosaria goes around */
	bool isOutside(int x, int y) const;
	static int wrap(int pos) { return pos & (TOWNS_MAP_SIZE - 1); }

	/** Tile as it is shown. Outside of a place there is grass. */
	byte getTile(int x, int y) const;
	/** The same, with the sea and all shores as water */
	byte getTerrain(int x, int y) const;
	/**
	 * Get the kViewTiles x kViewTiles tiles around a position (MAP_hideCells).
	 * What is behind woods, mountains and walls becomes kHiddenTile.
	 */
	void getView(int x, int y, byte *tiles) const;
	/** Whether the party can go there on foot */
	TownsMoveResult checkMove(int x, int y) const;

	/** Replace a door with the floor, until the map is loaded again */
	void openDoor(int x, int y);
	/** Open the wall behind the statues of Exodus */
	void breakWall();
	/** Let the lava grow around the light behind that wall, in kLavaSteps */
	void spreadLava(int step);
	/** Dawn is only there while both moons are new */
	void setDawnVisible(bool isVisible);

private:
	Common::Array<byte> _tiles;
	int _place = TPLACE_NONE;

	bool load(const char *fileName);
	void setTile(int x, int y, byte tile);
	void setWorldTile(int place, byte tile);
	static bool isHidden(const byte *view, int x, int y);
};

} // namespace Data
} // namespace Ultima3
} // namespace Ultima

#endif
