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

#include "ultima/shared/fmt/towns_text_file.h"
#include "ultima/ultima3/data/towns_moons.h"
#include "ultima/ultima3/data/towns_people.h"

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
	int _dialog = 0;			// What it says
	int _time = -1;				// Turns until it vanishes, or -1

	/** False for chests, vehicles and what always stands still */
	bool isMoving() const;
	/** Whether its picture changes */
	bool isAnimated() const;
	bool isPirateOrDragon() const { return _type == TMONSTER_PIRATE || _type == TMONSTER_DRAGON; }
};

/**
 * Everything in Sosaria that changes, from WORLD.UT3. While the party is in a
 * town, the monsters are the people there.
 */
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
	Shared::TownsLoadResult load();
	/** Only possible in Sosaria */
	bool save();

	/** Replace the monsters with the people and chests of a place (MON_loadPlace) */
	void enterPlace(int place);
	/** Get back the monsters of Sosaria */
	void leavePlace();

	/** Returns nullptr if there is none */
	TownsMonster *findMonster(int x, int y);
	const TownsMonster *findMonster(int x, int y) const;
	/** There is one in Sosaria and one in Ambrosia */
	bool hasWhirlpool() const { return !_isInPlace || _isInAmbrosia; }
	bool isWhirlpool(int x, int y) const {
		return hasWhirlpool() && x == _whirlpoolX && y == _whirlpoolY;
	}
	bool isGate(int x, int y) const;
	/** Type of the monster there, or the terrain (MAP_getTileOrObject) */
	int getObject(const TownsMap &map, int x, int y) const;

	/** Let chests and ships vanish after their time */
	void passTurn();
	/**
	 * Move a monster towards the party, or let somebody in a town wander.
	 * Returns false if it reaches the party, then it stays where it is.
	 */
	bool moveMonster(const TownsMap &map, TownsMonster &monster, int partyX, int partyY);
	/** Fill the first slots with new monsters, most of the time (MON_trySpawn) */
	void spawnMonsters(const TownsMap &map, int partyX, int partyY);
	/** Replace a defeated monster with the chest or ship that it leaves */
	void leaveRemains(const TownsMap &map, TownsMonster &monster, bool isPartyOnShip);
	/** Put the horse or ship of the party on the map. Others vanish soon. */
	void leaveVehicle(int type, int x, int y);
	/** Let all guards come at the party, and also the king */
	void callGuards(bool withKing);

	/** Now and then move the whirlpool. Returns true if it destroys a ship. */
	bool moveWhirlpool(const TownsMap &map, int partyX, int partyY);
	/** Break one of the four statues of Exodus */
	void breakStatue(int number);
	/** The ball of light behind them goes out */
	void dimLight();

private:
	static const int kRandomMonsters = 25;
	static const int kNewMonsters = 16;	// Slots for the ones that come up later

	TownsMonster _storedMonsters[TOWNS_MONSTER_SLOTS];	// Of Sosaria, meanwhile
	bool _isInPlace = false;
	bool _isInAmbrosia = false;
	int _storedWhirlpoolX = 0;
	int _storedWhirlpoolY = 0;

	/** Returns how many there are */
	int addPeople(const TownsPerson *people);
	/** Without a number of tries it goes on until there is a place */
	void addRandomMonster(const TownsMap &map, TownsMonster &monster, int partyX, int partyY,
		int tries = -1);
	/** Whether the monster can be there (MON_checkPlace) */
	bool canStay(const TownsMap &map, const TownsMonster &monster, int x, int y,
		int partyX, int partyY) const;
	void synchronize(Shared::TownsTextFile &file);
	/** Remove what isn't possible. Returns false if there was something. */
	bool cleanUp();
};

} // namespace Data
} // namespace Ultima3
} // namespace Ultima

#endif
