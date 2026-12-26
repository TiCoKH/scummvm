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

#ifndef ULTIMA_ULTIMA2_GFX_FMT_TOWNS_OVERVIEW_H
#define ULTIMA_ULTIMA2_GFX_FMT_TOWNS_OVERVIEW_H

#include "common/array.h"

namespace Ultima {
namespace Ultima2 {

namespace Data {
class TownsMap;
}

namespace Gfx {

/** Small maps of the FM Towns version that show a whole world, place or level */
class TownsOverview {
public:
	static const int kCellSize = 5;			// Of a world or place
	static const int kSquareSize = 16;		// Of a dungeon

	/** Draw the current world or place */
	void drawMap(const Data::TownsMap &map);
	/** Draw a level, given as 16 rows of 16 tiles */
	void drawLevel(const byte *tiles);

	/** Width and height in pixels */
	int size() const { return _size; }
	/** One byte per pixel */
	const Common::Array<byte> &pixels() const { return _pixels; }

private:
	Common::Array<byte> _pixels;
	int _size = 0;

	void setSize(int size);
	static int getPattern(byte tile);
	static int getImage(byte tile);
};

} // namespace Gfx
} // namespace Ultima2
} // namespace Ultima

#endif
