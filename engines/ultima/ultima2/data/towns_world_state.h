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
};

/**
 * Monsters and objects of all worlds, from WORLD1.UT2 to WORLD4.UT2, one file
 * for each character. Saved like the roster, in the same format.
 */
class TownsWorldState {
public:
	/** Set up the worlds for a new character */
	void reset();
	TownsLoadResult load(int slot);
	bool save(int slot) const;

private:
	static const int kObjectBytes = TOWNS_WORLD_COUNT * TOWNS_MAP_SIZE * TOWNS_MAP_SIZE;
	static const int kMonsterValues = 6;
	static const int kFileSize = TOWNS_WORLD_COUNT * TOWNS_MAX_PEOPLE * kMonsterValues * 4 +
		kObjectBytes;

	TownsMonster _monsters[TOWNS_WORLD_COUNT][TOWNS_MAX_PEOPLE];
	Common::Array<byte> _objects;

	bool load(Common::SeekableReadStream &stream);
	static Common::String getFileName(int slot);
	static Common::String getSaveName(int slot);
};

} // namespace Data
} // namespace Ultima2
} // namespace Ultima

#endif
