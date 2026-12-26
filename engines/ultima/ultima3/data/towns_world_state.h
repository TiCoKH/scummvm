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

#ifndef ULTIMA_ULTIMA3_DATA_TOWNS_WORLD_STATE_H
#define ULTIMA_ULTIMA3_DATA_TOWNS_WORLD_STATE_H

#include "ultima/ultima3/data/towns_moons.h"
#include "ultima/ultima3/data/towns_people.h"
#include "ultima/ultima3/data/towns_text_file.h"

namespace Ultima {
namespace Ultima3 {
namespace Data {

class TownsMap;

/** Monster, person or thing on the map */
struct TownsMonster {
	int _type = TMONSTER_NONE;
	int _tile = 0;
	int _x = 0;
	int _y = 0;
	int _mode = 0;				// TownsMonsterMode
	int _time = -1;				// Turns until it vanishes, or -1
};

/** Everything in Sosaria that changes, from WORLD.UT3 */
class TownsWorldState {
public:
	TownsMonster _monsters[TOWNS_MONSTER_SLOTS];
	int _whirlpoolX = TownsWorld::kWhirlpoolX;
	int _whirlpoolY = TownsWorld::kWhirlpoolY;
	int _whirlpoolStepX = 0;
	int _whirlpoolStepY = 0;
	TownsMoons _moons;

	/**
	 * Set up the world for a new party (WLD_create). Returns false if the map
	 * can't be loaded.
	 */
	bool create();
	TownsLoadResult load();
	bool save();

	/** Returns nullptr if there is none */
	const TownsMonster *findMonster(int x, int y) const;

private:
	static const int kRandomMonsters = 25;

	void addRandomMonster(const TownsMap &map, TownsMonster &monster) const;
	void synchronize(TownsTextFile &file);
	/** Remove what isn't possible. Returns false if there was something. */
	bool cleanUp();
};

} // namespace Data
} // namespace Ultima3
} // namespace Ultima

#endif
