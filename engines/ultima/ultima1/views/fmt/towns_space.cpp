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

#include "ultima/ultima1/views/fmt/towns_space.h"

#include "common/translation.h"
#include "ultima/ultima1/towns_music.h"
#include "ultima/ultima1/ultima1.h"
#include "ultima/shared/fmt/towns_screen.h"
#include "ultima/shared/fmt/towns_sjis_rasterizer.h"
#include "ultima/ultima1/gfx/fmt/towns_tiles.h"

namespace Ultima {
namespace Ultima1 {
namespace Views {

// The original waits in loops, so all of these times are estimates
static const uint32 COUNTDOWN_MILLIS = 400;
static const uint32 SECTOR_FRAME_MILLIS = 50;
static const uint32 LIGHTSPEED_FRAME_MILLIS = 10;
static const uint32 SHOT_MILLIS = 150;
static const uint32 BLINK_MILLIS = 250;
static const uint32 LEAVING_MILLIS = 3000;
static const uint32 MAX_LAG_MILLIS = 200;
// In the front view, for each speed
static const uint32 FRONT_FRAME_MILLIS[] = { 133, 133, 117, 100, 83, 67, 50, 33, 17 };
// Passes by itself when no key is pressed for this long
static const uint IDLE_FRAMES = 1500;

static const int MAX_SPEED = 8;

// Tiles of UT1SPACE.TIF. Each type of ship has one for each facing, first
// without and then with the fire of the engine.
static const int SHIP_TILES = 8;
static const int BURNING_TILES = 4;
static const int STAR_TILE = 24;
static const int STATION_TILE = 25;
static const int PLANET_TILE = 26;
static const int ENEMY_TILE = 40;
static const int EMPTY_TILE = 63;

static const int BACK_COLOR = 9;
static const int CENTER_X = 320;
static const int CENTER_Y = 172;
// Inner edge of the front view
static const int VIEW_LEFT = 12;
static const int VIEW_TOP = 53;
static const int VIEW_RIGHT = 628;
static const int VIEW_BOTTOM = 290;
static const int OUT_OF_VIEW = 5000;

// The crosshair can be this far from the position of the enemy, for each size
static const int ENEMY_SIZES = 7;
static const int HIT_LEFT[ENEMY_SIZES] = { 14, 12, 10, 8, 6, 4, 0 };
static const int HIT_RIGHT[ENEMY_SIZES] = { 17, 19, 21, 23, 25, 27, 31 };
static const int HIT_TOP[ENEMY_SIZES] = { 14, 13, 12, 11, 10, 9, 8 };
static const int HIT_BOTTOM[ENEMY_SIZES] = { 17, 18, 19, 20, 21, 22, 23 };

static int sign(int value) {
	return (value > 0) - (value < 0);
}

int TownsSpace::countVehicles(int vehicle) const {
	return player()._vehicles[vehicle];
}

void TownsSpace::drawTile(const Common::Array<byte> &tiles, int tile, int x, int y) {
	screen().putPixelBlock(&tiles[tile * Gfx::TownsTiles::kTilePixels],
		Gfx::TownsTiles::kTilePixels, x, y,
		Gfx::TownsTiles::kTileSize, Gfx::TownsTiles::kTileSize, 8);
}

void TownsSpace::drawLine(int x1, int y1, int x2, int y2, int color) {
	screen().setForegroundColor(color);
	screen().drawLine(x1, y1, x2, y2);
}

void TownsSpace::drawStatus() {
	const int LOW_SUPPLIES = 100;
	Data::TownsCharacter &c = player();
	const Data::TownsShip &ship = _galaxy.ship();
	c._experience = CLIP(c._experience, 0, Data::TOWNS_MAX_VALUE);
	c._gold = CLIP(c._gold, 0, Data::TOWNS_MAX_VALUE);
	const int values[] = {
		ship._shield, ship._fuel, c._experience, c._gold, c._enemyVessels
	};

	const bool isLow = ship._fuel < LOW_SUPPLIES || ship._shield < LOW_SUPPLIES;
	for (int i = 0; i < ARRAYSIZE(values); ++i) {
		const bool isLast = i == ARRAYSIZE(values) - 1;
		_statusBox->setFontColor(isLast ? 12 : (isLow ? 11 : 15));
		_statusBox->applyFont();
		_statusBox->setCursor(14, i + 1);
		printNumber(*_statusBox, values[i], 4);
	}
	_statusBox->setFontColor(15);
}

void TownsSpace::drawView() {
	_viewBox->drawFrame();
	if (_isFrontView) {
		setupStars();
		drawCrosshair(15);
	} else {
		drawSector();
	}
}

void TownsSpace::drawSector() {
	const Data::TownsSector &sector = _galaxy.sector();

	if (_galaxy.isHome()) {
		drawTile(_spaceTiles, PLANET_TILE,
			Data::TownsGalaxy::kPlanetX, Data::TownsGalaxy::kPlanetY);
	}
	if (sector._star.x != 0)
		drawTile(_spaceTiles, STAR_TILE, sector._star.x, sector._star.y);
	if (sector._station.x != 0)
		drawTile(_spaceTiles, STATION_TILE, sector._station.x, sector._station.y);
	for (const Data::TownsShip &ship : sector._ships) {
		if (ship._type != Data::TSHIP_NONE)
			drawTile(_spaceTiles, ship._type * SHIP_TILES + ship._facing, ship._x, ship._y);
	}

	// The player's ship is over the others
	const Data::TownsShip &ship = _galaxy.ship();
	_isBurning = _exhaust != 0 && _galaxy.isDrifting();
	drawTile(_spaceTiles, ship._type * SHIP_TILES + ship._facing +
		(_isBurning ? BURNING_TILES : 0), ship._x, ship._y);
	_drawnFacing = ship._facing;
}

void TownsSpace::drawCrosshair(int color) {
	const int SIZE = 4;
	const int x = _crosshair.x;
	const int y = _crosshair.y;
	drawLine(x - SIZE, y, x + SIZE, y, color);
	drawLine(x, y - SIZE, x, y + SIZE, color);
}

void TownsSpace::countDown() {
	if (_countdown == 0) {
		liftOff();
		return;
	}

	_messageBox->applyFont();
	_messageBox->advanceLine();
	_messageBox->advanceLine();
	printNumber(*_messageBox, _countdown, 2);
	message("space.countdown");
	_messageBox->advanceLine();
	_messageBox->advanceLine();
	--_countdown;
	_nextTime = g_system->getMillis() + COUNTDOWN_MILLIS;
}

void TownsSpace::liftOff() {
	static const char *const LABELS[] = {
		"space.shield_label", "space.fuel_label", "space.exp_label",
		"space.coin_label", "space.enemy_label"
	};
	const int EMPTY_LINES = 3;

	_messageBox->applyFont();
	for (int i = 0; i < EMPTY_LINES; ++i)
		_messageBox->advanceLine();
	message("space.thou_hast");
	message("space.lifted_off");
	_messageBox->advanceLine();

	openSideBox();
	_statusBox = createBox(10, 303, 242, 117, 28, 5, 15, 15, BACK_COLOR);
	printName(*_statusBox, 0, 0, player()._name);
	for (int i = 0; i < ARRAYSIZE(LABELS); ++i) {
		_statusBox->setFontColor(i == ARRAYSIZE(LABELS) - 1 ? 12 : 15);
		printAt(*_statusBox, 2, i + 1, LABELS[i]);
	}
	drawTile(_playerTiles, player()._class * 2, 208, 335);
	sound().playTune(kTuneSpace);

	_viewBox = createBox(8, 48, 624, 248, 77, 23, 11, 15, BACK_COLOR);
	_galaxy.enter(player()._randomSeed, player()._shipFuel, player()._shipShield);
	setupStarPlaces();
	drawView();
	drawStatus();

	_state = kStateFly;
	_lastTime = g_system->getMillis();
	_frameTime = 0;
	_idleFrames = 0;
	if (_galaxy.ship()._shield == 0)
		die();
}

void TownsSpace::openSideBox() {
	delete _sideBox;
	_sideBox = createBox(256, 303, 110, 117, 28, 4, 15, 15, BACK_COLOR);
}

void TownsSpace::fly(uint32 now) {
	if (_state == kStateFly || _state == kStateHyperjump)
		_frameTime += MIN<uint32>(now - _lastTime, MAX_LAG_MILLIS);
	else
		_frameTime = 0;
	_lastTime = now;

	while ((_state == kStateFly || _state == kStateHyperjump) &&
			_frameTime >= frameMillis()) {
		_frameTime -= frameMillis();
		if (_state == kStateHyperjump) {
			updateJump();
			continue;
		}

		if (_isFrontView)
			flyInFrontView();
		else
			flyInSector();
		if (_state == kStateFly && ++_idleFrames >= IDLE_FRAMES)
			pass();
	}
}

uint32 TownsSpace::frameMillis() const {
	if (_state == kStateHyperjump &&
			(_jumpPhase == kJumpLightspeed || _jumpPhase == kJumpClear))
		return LIGHTSPEED_FRAME_MILLIS;
	return _isFrontView ? FRONT_FRAME_MILLIS[_speed] : SECTOR_FRAME_MILLIS;
}

void TownsSpace::flyInSector() {
	const Data::TownsShip &ship = _galaxy.ship();
	if (!_galaxy.isDrifting() && ship._facing == _drawnFacing) {
		if (_isBurning)
			drawSector();
		return;
	}

	drawTile(_spaceTiles, EMPTY_TILE, ship._x, ship._y);
	const Data::TownsFlightResult result = _galaxy.fly();
	if (_exhaust != 0)
		--_exhaust;
	if (result == Data::TFLIGHT_DOCKED)
		_exhaust = 0;
	drawSector();

	switch (result) {
	case Data::TFLIGHT_STAR:
		message("space.ship_melts");
		message("space.near_the_star");
		die();
		break;
	case Data::TFLIGHT_PLANET:
		land();
		break;
	case Data::TFLIGHT_CRASH:
		crash(Shared::kEffectHit);
		break;
	case Data::TFLIGHT_DOCKED:
		dock();
		break;
	case Data::TFLIGHT_MISSED_DOCK:
		message("space.oops");
		break;
	default:
		break;
	}
}

void TownsSpace::flyInFrontView() {
	if (_exhaust != 0)
		--_exhaust;
	moveStars(true, true);
	moveEnemy();
	drawCrosshair(15);
}

void TownsSpace::crash(int effect) {
	message("space.crunch");
	sound().playEffect(effect);
	damageShield(_galaxy.ship()._shield / 4 + 5);
}

bool TownsSpace::damageShield(int amount) {
	_galaxy.damageShield(amount);
	drawStatus();
	if (_galaxy.ship()._shield != 0)
		return true;

	message("space.shield_is");
	message("space.shield_drained");
	die();
	return false;
}

void TownsSpace::dock() {
	const int SPACE_ARMOUR = 4;
	const int DOCKING_FEE = 500;
	Data::TownsCharacter &c = player();

	message("space.docked_welcome");
	message("space.to_base");
	if (c._readyArmour < SPACE_ARMOUR) {
		_messageBox->advanceLine();
		message("space.doors_open", 14);
		message("space.vacuum", 14);
		die();
		return;
	}
	if (c._gold < DOCKING_FEE) {
		message("space.not_refuel");
		message("space.not_refuel2");
		message("space.not_refuel3");
		return;
	}

	c._gold -= DOCKING_FEE;
	_galaxy.ship().refill();
	drawStatus();
	if (_galaxy.countShips() > 1)
		askShip();
}

void TownsSpace::askShip() {
	message("space.choose_ship");
	_state = kStateChooseShip;
}

void TownsSpace::chooseShip(Data::TownsDockSide side) {
	skipMessageLine();
	_messageBox->advanceLine();
	if (!_galaxy.selectShip(side)) {
		message("space.port_not_available");
		message("space.port_not_available2");
		askShip();
		return;
	}

	_messageBox->applyFont();
	print(*_messageBox, "space.thou_art_in");
	print(*_messageBox, Common::String::format("space.side%d", side).c_str());
	message("space.ship");
	_drawnFacing = _galaxy.ship()._facing;
	drawStatus();
	_state = kStateFly;
}

void TownsSpace::land() {
	const Data::TownsShip &ship = _galaxy.ship();
	if (ship._type != Data::TSHIP_SHUTTLE) {
		message("space.only_shuttles");
		message("space.only_shuttles2");
		message("space.only_shuttles3");
		message("space.only_shuttles4");
		die();
		return;
	}

	message("space.landed");
	message("space.landed2");
	player()._shipFuel = ship._fuel;
	player()._shipShield = ship._shield;
	leave();
}

void TownsSpace::die() {
	// The overworld takes care of the resurrection
	player()._hits = 0;
	player()._food = 0;
	player()._shipFuel = 0;
	player()._shipShield = 0;
	leave();
}

void TownsSpace::leave() {
	_state = kStateLeaving;
	_nextTime = g_system->getMillis() + LEAVING_MILLIS;
}

bool TownsSpace::isInView(const Common::Point &pos) {
	return pos.x > VIEW_LEFT && pos.x < VIEW_RIGHT &&
		pos.y > VIEW_TOP && pos.y < VIEW_BOTTOM;
}

Common::Point TownsSpace::getStarPlace() {
	const int quarter = _starRandom.getRandomNumberRng(0, 255) / 64;
	Common::Point pos;
	pos.x = _starRandom.getRandomNumberRng(4, 255) / 2;
	pos.y = _starRandom.getRandomNumberRng(8, 255) / 4;
	if (quarter == 1 || quarter == 2)
		pos.x = -pos.x;
	if (quarter > 1)
		pos.y = -pos.y;
	if (!isInView(pos + _crosshair))
		pos = Common::Point(OUT_OF_VIEW, OUT_OF_VIEW);
	return pos;
}

void TownsSpace::setupStarPlaces() {
	for (Common::Point &place : _starPlaces)
		place = getStarPlace();
}

void TownsSpace::setupStars() {
	const Common::Point offset(3, 3);
	for (int i = 0; i < kStars; ++i) {
		_stars[i] = getStarPlace();
		_drawnStars[i] = _crosshair + offset;
	}
}

void TownsSpace::centerCrosshair() {
	_crosshair = Common::Point(CENTER_X, CENTER_Y);
	_steering = Common::Point();
}

void TownsSpace::moveStars(bool erase, bool steer) {
	const int WHITE_STARS = 35;

	if (steer)
		drawCrosshair(BACK_COLOR);
	for (int i = 0; erase && i < kStars; ++i) {
		const Common::Point &pos = _drawnStars[i];
		if (isInView(pos))
			drawLine(pos.x, pos.y, pos.x, pos.y, BACK_COLOR);
	}

	for (int i = 0; i < kStars; ++i) {
		Common::Point &star = _stars[i];
		star.x += star.x / 8 != 0 ? star.x / 8 : sign(star.x);
		star.y += star.y / 6 != 0 ? star.y / 6 : sign(star.y);

		const bool isVisible = isInView(star + _crosshair);
		if (!isVisible) {
			star.x = _starPlaces[_starRandom.getRandomNumber(kStarPlaces - 1)].x;
			star.y = _starPlaces[_starRandom.getRandomNumber(kStarPlaces - 1)].y;
		}
		const Common::Point pos = star + _crosshair;
		if (isVisible)
			drawLine(pos.x, pos.y, pos.x, pos.y, i < WHITE_STARS ? 15 : 10);
		_drawnStars[i] = pos;
	}

	if (!steer)
		return;
	const Common::Point pos = _crosshair + _steering;
	if (isInView(pos))
		_crosshair = pos;
	else
		_steering = Common::Point();
}

void TownsSpace::findEnemy() {
	_enemy = Common::Point();
	if (_state == kStateHyperjump || _galaxy.sector()._enemies == 0)
		return;

	_enemy.x = getRandomNumber(14, 596);
	_enemy.y = getRandomNumber(55, 258);
	_enemySize = 0;
}

void TownsSpace::moveEnemy() {
	const int MAX_WAIT = 16;
	const int GROW_ROLL = 20;

	if (_galaxy.sector()._enemies == 0)
		return;
	if (_enemy.x == 0) {
		findEnemy();
	} else {
		drawTile(_spaceTiles, EMPTY_TILE, _enemy.x, _enemy.y);

		// It tries to get away from the crosshair
		_enemy.x -= sign(_crosshair.x - _enemy.x);
		_enemy.y -= sign(_crosshair.y - _enemy.y);
		const bool isJumping = _state == kStateHyperjump;
		if (_enemy.x <= 21 || _enemy.x >= 597 || _enemy.y <= 56 || _enemy.y >= 259) {
			findEnemy();
		} else if (_enemyTimer < (isJumping ? MAX_SPEED - _speed : MAX_WAIT)) {
			++_enemyTimer;
		} else {
			_enemyTimer = 0;
			if (isJumping || getRandomNumber(1, _speed * 10 + 30) > GROW_ROLL)
				++_enemySize;
			if (_enemySize >= ENEMY_SIZES)
				findEnemy();
		}
	}

	if (_enemy.x != 0) {
		drawTile(_spaceTiles, ENEMY_TILE + _enemySize, _enemy.x, _enemy.y);
		enemyFires();
	}
}

void TownsSpace::enemyFires() {
	const int DAMAGE = 321;

	if (getRandomNumber(1, 200) >= 4 || _enemySize == 0 || _state != kStateFly)
		return;

	message("space.alien_fires");
	const int roll = getRandomNumber(1, 255);
	const bool isHit = roll < 0x40;
	const int x = _enemy.x + 16;
	const int y = _enemy.y + 18;
	if (isHit)
		addBeam(x, y, 326, 288, 11);
	else if (roll < 0x80)
		addBeam(x, y, 326, 53, 11);
	else
		addBeam(x, y, roll <= 0xc0 ? VIEW_RIGHT : VIEW_LEFT, 192, 11);
	sound().playEffect(Shared::kEffectFire);
	showBeams();

	if (isHit) {
		message("space.been_hit");
		sound().playEffect(Shared::kEffectHit);
		damageShield(DAMAGE);
	}
}

void TownsSpace::addBeam(int x1, int y1, int x2, int y2, int color) {
	Beam beam;
	beam._from = Common::Point(x1, y1);
	beam._to = Common::Point(x2, y2);
	_beams.push_back(beam);
	drawLine(x1, y1, x2, y2, color);
}

void TownsSpace::showBeams() {
	_state = kStateShot;
	_nextTime = g_system->getMillis() + SHOT_MILLIS;
}

void TownsSpace::removeBeams() {
	for (const Beam &beam : _beams)
		drawLine(beam._from.x, beam._from.y, beam._to.x, beam._to.y, BACK_COLOR);
	_beams.clear();
	drawCrosshair(15);
	_state = kStateFly;
}

void TownsSpace::pass() {
	_idleFrames = 0;
	if (!_isFrontView) {
		message("space.pass");
		return;
	}

	drawCrosshair(BACK_COLOR);
	centerCrosshair();
	drawCrosshair(15);
	message("space.center");
}

void TownsSpace::move(Data::TownsDockSide direction) {
	const int TURN_FUEL = 2;
	const int THRUST_FUEL = 5;
	const int THRUST_FRAMES = 10;

	if (_isFrontView) {
		steer(direction);
		return;
	}

	message(Common::String::format("space.move%d", direction).c_str());
	if (_galaxy.ship()._fuel == 0) {
		message("space.no_fuel");
		message("space.drift_forever");
		message("space.drift_forever2");
		return;
	}

	// A docked ship can only leave backwards
	const Data::TownsDockSide side = _galaxy.getDockSide();
	const bool isDocked = side != Data::TDOCK_NONE && side != Data::TDOCK_MISSED;
	if (isDocked && direction != Data::TDOCK_BOTTOM) {
		crash(Shared::kEffectBump);
		return;
	}

	const bool isTurn = direction == Data::TDOCK_LEFT || direction == Data::TDOCK_RIGHT;
	_galaxy.useFuel(isTurn ? TURN_FUEL : THRUST_FUEL);
	if (isTurn)
		_galaxy.turn(direction == Data::TDOCK_RIGHT);
	else
		_galaxy.thrust(direction == Data::TDOCK_TOP);
	_exhaust = direction == Data::TDOCK_TOP ? _exhaust + THRUST_FRAMES : 0;
	drawStatus();
}

void TownsSpace::steer(Data::TownsDockSide direction) {
	const int FUEL = 2;
	const int STEP = 4;

	message(Common::String::format("space.steer%d", direction).c_str());
	if (_galaxy.ship()._fuel < FUEL) {
		message("space.not_enough_fuel");
		return;
	}

	_galaxy.useFuel(FUEL);
	drawStatus();
	switch (direction) {
	case Data::TDOCK_LEFT:
		_steering = Common::Point(-STEP, 0);
		break;
	case Data::TDOCK_RIGHT:
		_steering = Common::Point(STEP, 0);
		break;
	case Data::TDOCK_TOP:
		_steering = Common::Point(0, -STEP);
		break;
	default:
		_steering = Common::Point(0, STEP);
		break;
	}
}

void TownsSpace::setSpeed(int speed) {
	const int fuel = ABS(speed - _speed) * 4;

	_messageBox->applyFont();
	print(*_messageBox, "space.speed");
	printNumber(*_messageBox, speed, 4);
	_messageBox->advanceLine();
	_messageBox->advanceLine();
	if (_galaxy.ship()._fuel < fuel) {
		message("space.not_enough_fuel");
		return;
	}

	_speed = speed;
	_galaxy.useFuel(fuel);
	drawStatus();
}

void TownsSpace::fire() {
	const int FUEL = 10;
	const int REWARD = 100;
	const int SPACE_ACE_VESSELS = 20;

	if (!_isFrontView) {
		message("space.fire_question");
		sound().playEffect(Shared::kEffectWhat);
		return;
	}

	message("space.fire");
	if (_galaxy.ship()._fuel < FUEL) {
		message("space.not_enough_fuel");
		return;
	}
	_galaxy.useFuel(FUEL);

	const int x = _crosshair.x - _enemy.x;
	const int y = _crosshair.y - _enemy.y;
	const bool isHit = _enemy.x != 0 &&
		x >= HIT_LEFT[_enemySize] && x <= HIT_RIGHT[_enemySize] &&
		y >= HIT_TOP[_enemySize] && y <= HIT_BOTTOM[_enemySize];
	if (isHit)
		drawTile(_spaceTiles, EMPTY_TILE, _enemy.x, _enemy.y);
	addBeam(VIEW_LEFT, VIEW_BOTTOM, _crosshair.x, _crosshair.y, 14);
	addBeam(VIEW_RIGHT, VIEW_BOTTOM, _crosshair.x, _crosshair.y, 14);
	sound().playEffect(Shared::kEffectFire);

	if (isHit) {
		Data::TownsCharacter &c = player();
		sound().playEffect(Shared::kEffectHit);
		message("space.hit");
		c._experience += REWARD;
		++c._enemyVessels;
		if (c._enemyVessels == SPACE_ACE_VESSELS) {
			message("space.achieved_rank", 11);
			message("space.rank_of", 11);
			message("space.space_ace", 11);
		} else if (c._enemyVessels > SPACE_ACE_VESSELS) {
			message("space.still_space_ace");
			message("space.still_space_ace2");
		}
		--_galaxy.sector()._enemies;
		findEnemy();
	}
	drawStatus();
	showBeams();
}

void TownsSpace::toggleView() {
	message("space.view");

	if (_isFrontView) {
		if (_galaxy.sector()._enemies != 0) {
			message("space.question");
			message("space.eliminate_all");
			message("space.enemy_craft");
			return;
		}
		_galaxy.endFrontView(_speed, _oldSpeed);
		_isFrontView = false;
	} else {
		const Data::TownsDockSide side = _galaxy.getDockSide();
		if (side != Data::TDOCK_NONE && side != Data::TDOCK_MISSED) {
			message("space.question");
			message("space.view_locked");
			message("space.view_locked2");
			message("space.view_locked3");
			return;
		}
		if (_galaxy.ship()._fuel == 0) {
			message("space.not_enough_fuel");
			return;
		}
		_speed = _oldSpeed = _galaxy.startFrontView();
		_isFrontView = true;
	}
	_frameTime = 0;
	drawView();
}

void TownsSpace::hyperjump() {
	const int FUEL = 100;

	_messageBox->applyFont();
	print(*_messageBox, "space.hyperjump");
	if (!_isFrontView) {
		message("space.question");
		message("space.jump_view");
		message("space.jump_view2");
		message("space.jump_view3");
		return;
	}
	if (_galaxy.ship()._fuel < FUEL) {
		_messageBox->advanceLine();
		message("space.jump_no_fuel");
		return;
	}

	print(*_messageBox, "space.jump_dots");
	_viewBox->drawFrame();
	centerCrosshair();
	setupStarPlaces();
	_enemyTimer = 20;
	_jumpSpeed = _speed;
	_state = kStateHyperjump;
	nextJumpPhase(kJumpAccelerate);
}

void TownsSpace::updateJump() {
	const int LIGHTSPEED_STEPS = 200;
	const int stepsPerSpeed = _jumpSpeed < 4 ? 11 : 16;

	++_jumpStep;
	switch (_jumpPhase) {
	case kJumpAccelerate:
		flyInFrontView();
		if (_jumpStep < stepsPerSpeed)
			break;
		if (_speed < MAX_SPEED) {
			++_speed;
			_jumpStep = 0;
		} else {
			nextJumpPhase(kJumpLightspeed);
		}
		break;
	case kJumpLightspeed:
		moveStars(false, false);
		if (_jumpStep > LIGHTSPEED_STEPS)
			nextJumpPhase(kJumpClear);
		break;
	case kJumpClear:
		moveStars(true, false);
		if (_jumpStep >= LIGHTSPEED_STEPS)
			nextJumpPhase(kJumpSlowDown);
		break;
	case kJumpSlowDown:
		if (_speed <= _jumpSpeed) {
			finishJump();
			break;
		}
		moveStars(true, true);
		if (_jumpStep >= stepsPerSpeed) {
			--_speed;
			_jumpStep = 0;
		}
		break;
	}
}

void TownsSpace::nextJumpPhase(JumpPhase phase) {
	_jumpPhase = phase;
	_jumpStep = 0;

	if (phase == kJumpLightspeed) {
		_viewBox->drawFrame();
		message("space.lightspeed");
		_jumpSeed = g_system->getMillis();
	}
	if (phase == kJumpLightspeed || phase == kJumpClear) {
		// The same seed moves the stars in the same way again
		_starRandom.setSeed(_jumpSeed);
		setupStars();
	}
}

void TownsSpace::finishJump() {
	const int FUEL = 100;

	// Remove what is left of the trails
	drawView();
	message("space.completed");
	_galaxy.useFuel(FUEL);
	_galaxy.hyperjump();
	_enemy = Common::Point();
	_exhaust = 0;
	_state = kStateFly;
	drawStatus();
}

void TownsSpace::inform() {
	message("space.inform_and_search");
	showInfo("space.sector_scan");

	drawLine(275, 325, 345, 325, 15);
	drawLine(275, 325, 275, 396, 15);
	drawLine(345, 325, 345, 396, 15);
	drawLine(275, 396, 345, 396, 15);
	for (int x = 0; x < Data::TownsGalaxy::kSize; ++x) {
		for (int y = 0; y < Data::TownsGalaxy::kSize; ++y)
			drawSectorMark(x, y);
	}
	_isMarkVisible = true;
	_state = kStateScan;
	_nextTime = g_system->getMillis() + BLINK_MILLIS;
}

void TownsSpace::drawSectorMark(int x, int y) {
	const Data::TownsSector &sector = _galaxy.getSector(x, y);
	const int left = x * 10 + 277;
	const int top = y * 10 + 327;

	if (sector._enemies != 0) {
		for (int i = 0; i < 2; ++i) {
			drawLine(left + i, top, left + i, top + 7, 14);
			drawLine(left + 5 + i, top, left + 5 + i, top + 7, 14);
			drawLine(left, top + 3 + i, left + 6, top + 3 + i, 14);
		}
	} else if (sector._station.x != 0) {
		for (int i = 0; i < 2; ++i) {
			drawLine(left + 3 + i, top, left + 3 + i, top + 7, 10);
			drawLine(left, top + 3 + i, left + 7, top + 3 + i, 10);
		}
	} else if (sector._star.x != 0) {
		for (int i = 0; i < 3; ++i) {
			drawLine(left + 3 - i, top + 1 + i, left + 3 + i, top + 1 + i, 11);
			drawLine(left + 3 - i, top + 6 - i, left + 3 + i, top + 6 - i, 11);
		}
	} else {
		static const int DOTS[][3] = {
			{ 1, 1, 15 }, { 3, 3, 14 }, { 6, 2, 12 }, { 4, 5, 15 }, { 2, 6, 11 }
		};
		for (const int *dot : DOTS)
			drawLine(left + dot[0], top + dot[1], left + dot[0], top + dot[1], dot[2]);
	}
}

void TownsSpace::blinkSectorMark() {
	const int SIZE = 8;
	const int left = _galaxy.x() * 10 + 277;
	const int top = _galaxy.y() * 10 + 327;

	_isMarkVisible = !_isMarkVisible;
	if (_isMarkVisible)
		drawSectorMark(_galaxy.x(), _galaxy.y());
	else
		screen().drawColoredRectangle(left, top, left + SIZE - 1, top + SIZE, BACK_COLOR);
	_nextTime = g_system->getMillis() + BLINK_MILLIS;
}

void TownsSpace::closeScan() {
	openSideBox();
	clearInfo();
	_state = kStateFly;
}

void TownsSpace::showInventory() {
	const int FIRST_ROW = 6;
	const int LAST_ROW = 12;

	collectInventory();
	message("stats.ztats");
	openInventoryBox();
	printCharacter(1);
	printInventory(FIRST_ROW, LAST_ROW);
	_state = kStateInventory;
}

void TownsSpace::openInventoryBox() {
	delete _noticeBox;
	_noticeBox = createBox(12, 49, 346, 246, 41, 14, 15, 15, 10);
	screen().drawColoredRectangle(14, 51, 355, 52, 9);
	screen().drawColoredRectangle(14, 51, 15, 292, 9);
}

void TownsSpace::closeInventoryPage() {
	const int LAST_ROW = 12;

	clearInfo();
	if (!_inventory.empty()) {
		openInventoryBox();
		printInventory(1, LAST_ROW);
		return;
	}

	delete _noticeBox;
	_noticeBox = nullptr;
	drawView();
	_state = kStateFly;
}

void TownsSpace::start() {
	const int COUNTDOWN = 10;
	const int SET_PIXELS = Gfx::TownsTiles::kTilesPerSet * Gfx::TownsTiles::kTilePixels;

	_spaceTiles.resize(SET_PIXELS);
	_playerTiles.resize(SET_PIXELS);
	if (!Gfx::TownsTiles::loadSet("UT1SPACE.TIF", &_spaceTiles[0]) ||
			!Gfx::TownsTiles::loadSet("UT1TILE0.TIF", &_playerTiles[0])) {
		showDialog(_("Could not load the FM Towns space graphics."));
		replaceView("TownsOverworld");
		return;
	}

	openScreen();
	screen().drawMainScreenFrame(0, 24, 640, 400, 13);
	screen().drawColoredRectangle(10, 47, 361, 398, 13);
	_messageBox = createBox(370, 303, 263, 117, 31, 6, 15, 15, 0);

	_isFrontView = false;
	_speed = 0;
	_exhaust = 0;
	_enemy = Common::Point();
	_enemyTimer = 0;
	_beams.clear();
	_inventory.clear();
	centerCrosshair();
	_starRandom.setSeed(g_system->getMillis());
	_countdown = COUNTDOWN;
	_state = kStateCountdown;
	_nextTime = g_system->getMillis() + COUNTDOWN_MILLIS;
	present();
}

void TownsSpace::freeResources() {
	delete _viewBox;
	delete _statusBox;
	delete _sideBox;
	_viewBox = nullptr;
	_statusBox = nullptr;
	_sideBox = nullptr;

	if (_state != kStateNone) {
		sound().clearPendingEffects();
		sound().stopTune();
	}
	_state = kStateNone;
	TownsPlayView::freeResources();
}

TownsSpace::TownsSpace() : TownsPlayView("TownsSpace"), _starRandom("ultima1townsstars") {
}

TownsSpace::~TownsSpace() {
	TownsSpace::freeResources();
}

bool TownsSpace::msgKeypress(const Graphics::Views::KeypressMessage &msg) {
	// Commands that are only useful on the ground
	static const struct {
		Common::KeyCode _key;
		const char *_reply;
	} REPLIES[] = {
		{ Common::KEYCODE_a, "space.attack" }, { Common::KEYCODE_b, "space.board" },
		{ Common::KEYCODE_c, "space.cast" }, { Common::KEYCODE_d, "space.drop" },
		{ Common::KEYCODE_e, "space.enter" }, { Common::KEYCODE_g, "space.get" },
		{ Common::KEYCODE_k, "space.klimb" }, { Common::KEYCODE_o, "space.open" },
		{ Common::KEYCODE_q, "space.quit" }, { Common::KEYCODE_r, "space.ready" },
		{ Common::KEYCODE_s, "space.steal" }, { Common::KEYCODE_t, "space.transact" },
		{ Common::KEYCODE_u, "space.unlock" }, { Common::KEYCODE_x, "space.exit" }
	};

	Data::TownsDockSide direction = Data::TDOCK_NONE;
	switch (msg.keycode) {
	case Common::KEYCODE_LEFT:
	case Common::KEYCODE_KP4:
		direction = Data::TDOCK_LEFT;
		break;
	case Common::KEYCODE_RIGHT:
	case Common::KEYCODE_KP6:
		direction = Data::TDOCK_RIGHT;
		break;
	case Common::KEYCODE_UP:
	case Common::KEYCODE_KP8:
		direction = Data::TDOCK_TOP;
		break;
	case Common::KEYCODE_DOWN:
	case Common::KEYCODE_KP2:
		direction = Data::TDOCK_BOTTOM;
		break;
	default:
		break;
	}

	switch (_state) {
	case kStateFly:
		break;
	case kStateCountdown:
		_countdown = 0;
		_nextTime = g_system->getMillis();
		return true;
	case kStateScan:
		closeScan();
		return true;
	case kStateInventory:
		if (msg.ascii != 0)
			closeInventoryPage();
		return true;
	case kStateChooseShip:
		if (direction != Data::TDOCK_NONE)
			chooseShip(direction);
		return true;
	case kStateLeaving:
		_nextTime = g_system->getMillis();
		return true;
	default:
		return true;
	}

	sound().clearPendingEffects();
	_idleFrames = 0;
	if (direction != Data::TDOCK_NONE) {
		move(direction);
		return true;
	}
	if (_isFrontView && msg.ascii >= '1' && msg.ascii <= '0' + MAX_SPEED) {
		setSpeed(msg.ascii - '0');
		return true;
	}

	switch (msg.keycode) {
	case Common::KEYCODE_SPACE:
	case Common::KEYCODE_RETURN:
	case Common::KEYCODE_KP_ENTER:
		pass();
		return true;
	case Common::KEYCODE_ESCAPE:
		return true;
	case Common::KEYCODE_f:
		fire();
		return true;
	case Common::KEYCODE_h:
		hyperjump();
		return true;
	case Common::KEYCODE_i:
		inform();
		return true;
	case Common::KEYCODE_n:
		message("npc.noise");
		cycleSoundMode();
		return true;
	case Common::KEYCODE_v:
		toggleView();
		return true;
	case Common::KEYCODE_z:
		showInventory();
		return true;
	default:
		break;
	}

	if (msg.ascii == 0 || msg.ascii >= 128)
		return true;
	const char *text = "ui.huh";
	for (const auto &reply : REPLIES) {
		if (reply._key == msg.keycode)
			text = reply._reply;
	}
	message(text);
	sound().playEffect(Shared::kEffectWhat);
	return true;
}

bool TownsSpace::tick() {
	const uint32 now = g_system->getMillis();
	const bool isTime = now >= _nextTime;

	switch (_state) {
	case kStateNone:
		return TownsPlayView::tick();
	case kStateCountdown:
		if (isTime)
			countDown();
		break;
	case kStateShot:
		if (isTime)
			removeBeams();
		break;
	case kStateScan:
		if (isTime)
			blinkSectorMark();
		break;
	case kStateLeaving:
		if (isTime) {
			replaceView("TownsOverworld");
			return true;
		}
		break;
	default:
		break;
	}

	fly(now);
	if (_state == kStateFly || _state == kStateChooseShip)
		drawCursor(*_messageBox);
	present();
	return TownsPlayView::tick();
}

} // namespace Views
} // namespace Ultima1
} // namespace Ultima
