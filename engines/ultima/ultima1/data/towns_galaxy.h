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

#ifndef ULTIMA_ULTIMA1_DATA_TOWNS_GALAXY_H
#define ULTIMA_ULTIMA1_DATA_TOWNS_GALAXY_H

#include "common/rect.h"

namespace Ultima {
namespace Ultima1 {
namespace Data {

enum TownsShipType {
	TSHIP_NONE = -1,
	TSHIP_SHUTTLE,			// The only one that can land
	TSHIP_LARGE_FIGHTER,
	TSHIP_SMALL_FIGHTER
};

enum TownsShipFacing {
	TFACING_LEFT,
	TFACING_RIGHT,
	TFACING_UP,
	TFACING_DOWN
};

enum TownsDockSide {
	TDOCK_NONE = -1,
	TDOCK_LEFT,
	TDOCK_RIGHT,
	TDOCK_TOP,
	TDOCK_BOTTOM,
	TDOCK_COUNT,
	TDOCK_MISSED			// Close to a dock, but not in it
};

enum TownsFlightResult {
	TFLIGHT_OK,
	TFLIGHT_STAR,
	TFLIGHT_PLANET,
	TFLIGHT_CRASH,
	TFLIGHT_DOCKED,
	TFLIGHT_MISSED_DOCK
};

struct TownsShip {
	int _x = 0;
	int _y = 0;
	int _type = TSHIP_NONE;
	int _fuel = 0;
	int _shield = 0;
	int _facing = TFACING_LEFT;

	void refill();
};

/** The positions are those on the screen, or 0 if there is no such thing */
struct TownsSector {
	static const int kShips = 4;

	int _enemies = 0;
	Common::Point _star;
	Common::Point _station;
	TownsShip _ships[kShips];
};

/**
 * Space of the FM Towns version with the player's ship in it. The sectors are
 * random, but always the same for a character.
 */
class TownsGalaxy {
public:
	static const int kSize = 7;
	static const int kPlanetX = 112;
	static const int kPlanetY = 142;

	/** Lift off with a shuttle */
	void enter(int randomSeed, int fuel, int shield);

	int x() const { return _x; }
	int y() const { return _y; }
	bool isHome() const { return _x == kHome && _y == kHome; }
	const TownsSector &getSector(int x, int y) const { return _sectors[x][y]; }
	TownsSector &sector() { return _sectors[_x][_y]; }
	const TownsSector &sector() const { return _sectors[_x][_y]; }
	TownsShip &ship() { return sector()._ships[_ship]; }
	const TownsShip &ship() const { return sector()._ships[_ship]; }

	void useFuel(int amount);
	void damageShield(int amount);

	bool isDrifting() const { return _driftX != 0 || _driftY != 0; }
	void turn(bool clockwise);
	void thrust(bool forward);
	/** Move the ship by its drift */
	TownsFlightResult fly();
	/** Speed for the front view. A resting ship starts to drift. */
	int startFrontView();
	/** Adapt the drift to the speed at the end of the front view */
	void endFrontView(int speed, int oldSpeed);
	/** Go to the next sector in the direction of the drift */
	void hyperjump();

	TownsDockSide getDockSide() const { return getDockSide(_ship); }
	int countShips() const;
	/** Switch to the ship in a dock. Returns false if there is none. */
	bool selectShip(TownsDockSide side);

private:
	static const int kHome = 3;

	TownsSector _sectors[kSize][kSize];
	int _x = kHome;
	int _y = kHome;
	int _ship = 0;
	int _driftX = 0;
	int _driftY = 0;
	uint32 _randomState = 0;

	void setupSector(TownsSector &sector);
	static void dockShip(TownsSector &sector, int number, int type, int side);
	TownsDockSide getDockSide(int number) const;
	bool isColliding() const;
	/** Drift slowly in the direction the ship faces */
	void startDrift();
	int getRandomNumber(int min, int max);
};

} // namespace Data
} // namespace Ultima1
} // namespace Ultima

#endif
