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

#ifndef ULTIMA_ULTIMA2_DATA_TOWNS_WORLD_STATE_H
#define ULTIMA_ULTIMA2_DATA_TOWNS_WORLD_STATE_H

#include "common/array.h"
#include "common/stream.h"
#include "common/str.h"
#include "ultima/ultima2/data/towns_people.h"
#include "ultima/ultima2/data/towns_roster.h"

namespace Ultima {
namespace Ultima2 {
namespace Data {

struct TownsMonster {
	int _type = 0;				// TownsMonsterType
	int _x = 0;
	int _y = 0;
	int _hits = 0;
	int _state = 0;
	int _dialog = 0;			// Number of its text in a place, isn't saved
	int _tile = 0;				// Picture, isn't saved
};

/**
 * Monsters and objects of all worlds, from WORLD1.UT2 to WORLD4.UT2, one file
 * for each character. Saved like the roster, in the same format.
 */
class TownsWorldState {
public:
	/** Number for the place that the player visits, which isn't saved */
	static const int kPlace = TOWNS_WORLD_COUNT;

	/** Set up the worlds for a new character */
	void reset();
	TownsLoadResult load(int slot);
	bool save(int slot) const;

	/** Put the people and objects of a village, towne or castle into kPlace */
	void enterPlace(const TownsPlace &place);

	/** The TOWNS_MAX_PEOPLE monsters of a world. Unused ones have no type. */
	TownsMonster *monsters(int world) { return _monsters[world]; }
	/** Returns nullptr if there is none */
	TownsMonster *findMonster(int world, int x, int y);

	/**
	 * Number of the image at a position: a monster, or a vehicle without
	 * the flag TOBJECT_NOT_ANIMATED. Coordinates wrap around.
	 */
	byte getObject(int world, int x, int y) const;
	bool isAnimated(int world, int x, int y) const;
	void setObject(int world, int x, int y, int object);

private:
	static const int kWorldObjects = TOWNS_WORLD_COUNT * TOWNS_MAP_SIZE * TOWNS_MAP_SIZE;
	static const int kMonsterValues = 6;
	static const int kFileSize = TOWNS_WORLD_COUNT * TOWNS_MAX_PEOPLE * kMonsterValues * 4 +
		kWorldObjects;

	TownsMonster _monsters[TOWNS_WORLD_COUNT + 1][TOWNS_MAX_PEOPLE];
	Common::Array<uint16> _objects;

	static int getObjectIndex(int world, int x, int y);
	bool load(Common::SeekableReadStream &stream);
	static bool isValid(const TownsMonster &monster);
	static Common::String getFileName(int slot);
	static Common::String getSaveName(int slot);
};

} // namespace Data
} // namespace Ultima2
} // namespace Ultima

#endif
