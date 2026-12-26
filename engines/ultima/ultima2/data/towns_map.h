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

#ifndef ULTIMA_ULTIMA2_DATA_TOWNS_MAP_H
#define ULTIMA_ULTIMA2_DATA_TOWNS_MAP_H

#include "common/array.h"
#include "ultima/ultima2/data/towns_world.h"

namespace Ultima {
namespace Ultima2 {
namespace Data {

/** The maps of MAP.MP2 and the world or place that the player is in */
class TownsMap {
public:
	static const int kMapCount = 41;

	/** Read all maps and convert them to tiles */
	bool load();
	/** Copy a world from its map, with its places and signs */
	void enterWorld(int world);
	/** Copy the map of a village, towne or castle in the current world */
	void enterPlace(const TownsPlace &place);
	/** Map of a tower or dungeon, with all levels as TownsDungeonTile */
	const byte *getDungeonMap(const TownsPlace &place) const;

	int world() const { return _world; }
	/** Returns nullptr in the open */
	const TownsPlace *place() const { return _place; }
	/** Places have borders, the worlds go around */
	bool isOutside(int x, int y) const;
	/** True for the last cells of a place, where the player leaves it */
	bool isEdge(int x, int y) const;

	/** Coordinates wrap around */
	static int wrap(int pos) { return pos & (TOWNS_MAP_SIZE - 1); }
	/** Tile as it is shown */
	byte getTile(int x, int y) const;
	/** The same, with the sea and all shores as water */
	byte getTerrain(int x, int y) const;
	void openDoor(int x, int y);

private:
	static const int kMapBytes = TOWNS_MAP_SIZE * TOWNS_MAP_SIZE;
	// Maps of towers and dungeons, which have other values
	static const int kFirstDungeonMap = 18;
	static const int kLastDungeonMap = 27;

	Common::Array<byte> _maps;		// All maps of the file
	Common::Array<byte> _tiles;		// Of the current world or place
	int _world = TWORLD_NONE;
	const TownsPlace *_place = nullptr;

	void convert();
	/** Return the tile for a value of the file, or the previous tile if it has none */
	static byte convertValue(byte value, byte previous);
	static byte convertDungeonValue(byte value, byte previous);
};

} // namespace Data
} // namespace Ultima2
} // namespace Ultima

#endif
