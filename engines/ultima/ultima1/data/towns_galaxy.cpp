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

#include "ultima/ultima1/data/towns_galaxy.h"

#include "common/util.h"

namespace Ultima {
namespace Ultima1 {
namespace Data {

static const int MAX_DRIFT = 9;
static const int MAX_DRIFT_AFTER_VIEW = 6;
static const int MAX_SPEED = 8;
static const int TILE_SIZE = 32;

// The ship leaves the sector at one side and comes back at the other
static const int LEFT = 12;
static const int TOP = 51;
static const int RIGHT = 596;
static const int BOTTOM = 260;

// Where the ship arrives after a jump
static const int ARRIVAL_X = 260;
static const int ARRIVAL_Y = 90;

// In the order of TownsShipFacing
static const int FACING_X[] = { -1, 1, 0, 0 };
static const int FACING_Y[] = { 0, 0, -1, 1 };
static const int CLOCKWISE[] = { TFACING_UP, TFACING_DOWN, TFACING_RIGHT, TFACING_LEFT };
static const int COUNTERCLOCKWISE[] = {
	TFACING_DOWN, TFACING_UP, TFACING_LEFT, TFACING_RIGHT
};

// In the order of TownsDockSide. The ships face the station.
static const int DOCK_X[] = { -TILE_SIZE, TILE_SIZE, 0, 0 };
static const int DOCK_Y[] = { 0, 0, -TILE_SIZE, TILE_SIZE };
static const int DOCK_FACING[] = {
	TFACING_RIGHT, TFACING_LEFT, TFACING_DOWN, TFACING_UP
};

static bool isWithin(int x1, int y1, int x2, int y2, int distance) {
	return ABS(x1 - x2) < distance && ABS(y1 - y2) < distance;
}

static int wrap(int value, int min, int max) {
	if (value > max)
		return min;
	return value < min ? max : value;
}

static int scaleDrift(int drift, int speed, int oldSpeed) {
	// Only positive numbers are rounded
	int value = speed * 1000 / MAX(oldSpeed, 1) * drift;
	if (value % 100 > 49)
		value += 100;
	if (value % 1000 > 499)
		value += 1000;
	return MIN(value / 1000, MAX_DRIFT_AFTER_VIEW);
}

void TownsShip::refill() {
	static const int FUEL[] = { 1000, 5000, 2500 };
	static const int SHIELD[] = { 1000, 1000, 5000 };

	if (_type != TSHIP_NONE) {
		_fuel = FUEL[_type];
		_shield = SHIELD[_type];
	}
}

void TownsGalaxy::enter(int randomSeed, int fuel, int shield) {
	const int PLAYER_SHIP = 2;

	_randomState = randomSeed * 3 / 2;
	for (int x = 0; x < kSize; ++x) {
		for (int y = 0; y < kSize; ++y)
			setupSector(_sectors[x][y]);
	}

	_x = kHome;
	_y = kHome;
	_ship = PLAYER_SHIP;
	_driftX = 0;
	_driftY = 0;

	TownsSector &home = sector();
	home._enemies = 0;
	home._star = Common::Point(280, 140);
	home._station = Common::Point(400, 200);
	dockShip(home, 0, TSHIP_SMALL_FIGHTER, TDOCK_BOTTOM);
	dockShip(home, 1, TSHIP_LARGE_FIGHTER, TDOCK_LEFT);

	ship()._x = 520;
	ship()._y = 180;
	ship()._type = TSHIP_SHUTTLE;
	ship()._fuel = fuel;
	ship()._shield = shield;
	ship()._facing = TFACING_LEFT;
}

void TownsGalaxy::useFuel(int amount) {
	ship()._fuel = MAX(ship()._fuel - amount, 0);
}

void TownsGalaxy::damageShield(int amount) {
	ship()._shield = MAX(ship()._shield - amount, 0);
}

void TownsGalaxy::turn(bool clockwise) {
	ship()._facing = (clockwise ? CLOCKWISE : COUNTERCLOCKWISE)[ship()._facing];
}

void TownsGalaxy::thrust(bool forward) {
	const int step = forward ? 1 : -1;
	_driftX = CLIP(_driftX + FACING_X[ship()._facing] * step, -MAX_DRIFT, MAX_DRIFT);
	_driftY = CLIP(_driftY + FACING_Y[ship()._facing] * step, -MAX_DRIFT, MAX_DRIFT);
}

TownsFlightResult TownsGalaxy::fly() {
	const int TOUCH_DISTANCE = TILE_SIZE + 1;
	TownsShip &s = ship();
	s._x = wrap(s._x + _driftX, LEFT, RIGHT);
	s._y = wrap(s._y + _driftY, TOP, BOTTOM);

	if (isColliding()) {
		_driftX = 0;
		_driftY = 0;
		const Common::Point &star = sector()._star;
		if (star.x != 0 && isWithin(s._x, s._y, star.x, star.y, TOUCH_DISTANCE))
			return TFLIGHT_STAR;
		if (isHome() && isWithin(s._x, s._y, kPlanetX, kPlanetY, TOUCH_DISTANCE))
			return TFLIGHT_PLANET;
		return TFLIGHT_CRASH;
	}

	const TownsDockSide side = getDockSide();
	if (side == TDOCK_NONE)
		return TFLIGHT_OK;
	if (side == TDOCK_MISSED) {
		_driftX = -_driftX;
		_driftY = -_driftY;
		return TFLIGHT_MISSED_DOCK;
	}
	_driftX = 0;
	_driftY = 0;
	return TFLIGHT_DOCKED;
}

int TownsGalaxy::startFrontView() {
	// The original's square root rounds up
	int speed = 0;
	while (speed * speed < _driftX * _driftX + _driftY * _driftY)
		++speed;

	if (speed == 0) {
		startDrift();
		speed = 1;
	}
	return MIN(speed, MAX_SPEED);
}

void TownsGalaxy::endFrontView(int speed, int oldSpeed) {
	_driftX = scaleDrift(_driftX, speed, oldSpeed);
	_driftY = scaleDrift(_driftY, speed, oldSpeed);
	if (!isDrifting())
		startDrift();
}

void TownsGalaxy::hyperjump() {
	int deltaX = (_driftX > 0) - (_driftX < 0);
	int deltaY = (_driftY > 0) - (_driftY < 0);
	if (!isDrifting()) {
		deltaX = FACING_X[ship()._facing];
		deltaY = FACING_Y[ship()._facing];
	}

	const int newX = (_x + deltaX + kSize) % kSize;
	const int newY = (_y + deltaY + kSize) % kSize;
	TownsSector &destination = _sectors[newX][newY];
	for (int i = 0; i < TownsSector::kShips; ++i) {
		if (destination._ships[i]._type != TSHIP_NONE)
			continue;

		destination._ships[i] = ship();
		ship() = TownsShip();
		_x = newX;
		_y = newY;
		_ship = i;
		ship()._x = ARRIVAL_X;
		ship()._y = ARRIVAL_Y;
		return;
	}
}

int TownsGalaxy::countShips() const {
	int count = 0;
	for (const TownsShip &s : sector()._ships)
		count += s._type != TSHIP_NONE;
	return count;
}

bool TownsGalaxy::selectShip(TownsDockSide side) {
	for (int i = 0; i < TownsSector::kShips; ++i) {
		if (getDockSide(i) == side) {
			_ship = i;
			return true;
		}
	}
	return false;
}

void TownsGalaxy::setupSector(TownsSector &sector) {
	const int MAX_ENEMIES = 3;
	const int CHANCE = 77;			// Of 200
	const int MIN_DISTANCE = 80;

	sector = TownsSector();
	sector._enemies = getRandomNumber(0, 240) / 40;
	if (sector._enemies > MAX_ENEMIES)
		sector._enemies = 0;

	if (getRandomNumber(1, 200) < CHANCE) {
		sector._star.x = getRandomNumber(92, 392);
		sector._star.y = getRandomNumber(92, 232);
	}
	if (getRandomNumber(1, 200) >= CHANCE)
		return;
	const int x = getRandomNumber(92, 392);
	const int y = getRandomNumber(92, 232);
	if (ABS(x - sector._star.x) < MIN_DISTANCE || ABS(y - sector._star.y) < MIN_DISTANCE)
		return;
	sector._station = Common::Point(x, y);

	const int count = getRandomNumber(0, 98) % 3;
	if (count == 0)
		return;
	const int side = getRandomNumber(0, 199) % TDOCK_COUNT;
	const int type = getRandomNumber(0, 98) % 3;
	dockShip(sector, 0, type, side);
	if (count == 1)
		return;

	int type2, side2;
	do {
		type2 = getRandomNumber(0, 199) % 3;
	} while (type2 == type);
	do {
		side2 = getRandomNumber(0, 98) % 3;
	} while (side2 == side);
	dockShip(sector, 1, type2, side2);
}

void TownsGalaxy::dockShip(TownsSector &sector, int number, int type, int side) {
	TownsShip &s = sector._ships[number];
	s._x = sector._station.x + DOCK_X[side];
	s._y = sector._station.y + DOCK_Y[side];
	s._type = type;
	s._facing = DOCK_FACING[side];
	s.refill();
}

TownsDockSide TownsGalaxy::getDockSide(int number) const {
	const int NEAR_DISTANCE = 7;
	const TownsShip &s = sector()._ships[number];
	const Common::Point &station = sector()._station;
	if (s._type == TSHIP_NONE || station.x == 0)
		return TDOCK_NONE;

	for (int side = TDOCK_LEFT; side < TDOCK_COUNT; ++side) {
		if (s._facing != DOCK_FACING[side])
			continue;

		// Each side has its own direction, so no other one can match
		const int distanceX = ABS(s._x - station.x - DOCK_X[side]);
		const int distanceY = ABS(s._y - station.y - DOCK_Y[side]);
		if (distanceX == 0 && distanceY == 0)
			return (TownsDockSide)side;
		const bool isBeside = side == TDOCK_LEFT || side == TDOCK_RIGHT;
		if ((isBeside ? distanceX : distanceY) == 0 &&
				(isBeside ? distanceY : distanceX) < NEAR_DISTANCE)
			return TDOCK_MISSED;
	}
	return TDOCK_NONE;
}

bool TownsGalaxy::isColliding() const {
	const TownsSector &here = sector();
	const TownsShip &s = ship();

	if (here._star.x != 0 && isWithin(s._x, s._y, here._star.x, here._star.y, TILE_SIZE))
		return true;
	if (here._station.x != 0 &&
			isWithin(s._x, s._y, here._station.x, here._station.y, TILE_SIZE))
		return true;
	if (isHome() && isWithin(s._x, s._y, kPlanetX, kPlanetY, TILE_SIZE))
		return true;
	for (int i = 0; i < TownsSector::kShips; ++i) {
		const TownsShip &other = here._ships[i];
		if (i != _ship && other._type != TSHIP_NONE &&
				isWithin(s._x, s._y, other._x, other._y, TILE_SIZE))
			return true;
	}
	return false;
}

void TownsGalaxy::startDrift() {
	_driftX = FACING_X[ship()._facing];
	_driftY = FACING_Y[ship()._facing];
}

int TownsGalaxy::getRandomNumber(int min, int max) {
	_randomState = _randomState * 0x41c64e6d + 0x3039;
	return (_randomState >> 16 & 0x7fff) % (max - min + 1) + min;
}

} // namespace Data
} // namespace Ultima1
} // namespace Ultima
