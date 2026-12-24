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

#ifndef ULTIMA_ULTIMA1_GFX_FMT_TOWNS_DUNGEON_VIEW_H
#define ULTIMA_ULTIMA1_GFX_FMT_TOWNS_DUNGEON_VIEW_H

#include "common/array.h"
#include "ultima/ultima1/data/towns_dungeon.h"

namespace Ultima {
namespace Ultima1 {
namespace Gfx {

/**
 * First person view of the FM Towns dungeons. It is put together from tiles,
 * with the walls in one layer and the objects in several layers over it.
 * The nearest monster is drawn between these layers.
 */
class TownsDungeonView {
public:
	bool load();

	/** Draw to an 8-bit buffer. The pitch is in pixels. */
	void draw(byte *dest, int pitch, const Data::TownsDungeon &dungeon) const;

private:
	static const int kWindowTiles = 11;
	static const int kWindowSize = kWindowTiles * kWindowTiles;
	static const int kRows = 4;			// From far to near
	static const int kColumns = 5;
	static const int kObjectLayers = 4;
	static const int kMonsterTypes = 25;
	static const int kMonsterDistances = 3;

	struct Window {
		byte _walls[kWindowSize];
		byte _objects[kObjectLayers][kWindowSize];
	};

	Common::Array<byte> _wallTiles;
	Common::Array<byte> _objectTiles;
	Common::Array<byte> _monsters[kMonsterDistances];	// From near to far

	void drawMonster(byte *dest, int pitch, int type, int distance) const;
	/** Distance of the nearest monster that can be seen, or 0 */
	static int findMonster(const Data::TownsDungeon &dungeon);
	static byte getFarTile(byte left, byte right);
	static void addObject(Window &window, byte tile, int place);
	static void addWall(Window &window, byte tile, int row, int column);
};

} // namespace Gfx
} // namespace Ultima1
} // namespace Ultima

#endif
