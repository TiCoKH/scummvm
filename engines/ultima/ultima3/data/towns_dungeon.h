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

#ifndef ULTIMA_ULTIMA3_DATA_TOWNS_DUNGEON_H
#define ULTIMA_ULTIMA3_DATA_TOWNS_DUNGEON_H

#include "common/array.h"
#include "ultima/ultima3/data/towns_world.h"

namespace Ultima {
namespace Ultima3 {
namespace Data {

/** The dungeon that the party is in, and where it is there */
class TownsDungeon {
public:
	static const int kSize = 16;
	static const int kPictureSize = 16;		// Of a cell on the map

	/** Go to the first level. Returns false if the file can't be read. */
	bool enter(int place);
	void leave() { _place = TPLACE_NONE; }
	bool isActive() const { return _place != TPLACE_NONE; }

	int place() const { return _place; }
	int level() const { return _level; }
	int x() const { return _x; }
	int y() const { return _y; }
	/** From north, clockwise */
	int direction() const { return _direction; }

	/** Go to another level at the same position. It is as in the file again. */
	void changeLevel(int level);
	void setPosition(int x, int y);
	/** Go to a random floor or ladder in one corner of the level (DNG_jumpRandom) */
	void jump();
	/** Turn to the right by a number of quarter turns */
	void turn(int quarters);
	void stepForward();

	/** Cell of the party */
	byte getCell() const { return getCell(_x, _y); }
	byte getCell(int x, int y) const;
	void setCell(byte cell);
	/** Cell relative to the party, in the direction it looks */
	byte getCellAhead(int ahead, int right) const;

	/** Picture of a cell on the map, with two pixels in a byte, the left one is low */
	static const byte *getMapPicture(byte cell);

private:
	static const int kLevelCells = kSize * kSize;

	Common::Array<byte> _file;
	byte _cells[kLevelCells] = {};
	int _place = TPLACE_NONE;
	int _level = 1;
	int _x = 0;
	int _y = 0;
	int _direction = 0;

	static int wrap(int pos) { return pos & (kSize - 1); }
};

} // namespace Data
} // namespace Ultima3
} // namespace Ultima

#endif
