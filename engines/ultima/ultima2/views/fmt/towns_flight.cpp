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

#include "ultima/ultima2/views/fmt/towns_overworld.h"

#include "common/algorithm.h"
#include "common/system.h"
#include "common/translation.h"
#include "common/util.h"
#include "ultima/ultima2/towns_music.h"
#include "ultima/ultima2/ultima2.h"

namespace Ultima {
namespace Ultima2 {
namespace Views {

// The original waits in loops, so all of these times are estimates
static const uint32 COUNTDOWN_MILLIS = 400;
static const uint32 FLIGHT_MILLIS = 200;
static const uint32 STAR_MILLIS = 25;
static const uint32 LIGHT_SPEED_MILLIS = 10;
static const uint32 MAX_LAG_MILLIS = 200;

static const int COUNTDOWN = 10;
static const int COUNTDOWN_LINES = 3;

// Steps of the hyperdrive. It gets faster or slower after each group of steps.
static const int STEPS_PER_SPEED = 10;
static const int SPEEDS = 25;
static const int LIGHT_SPEED_STEP = SPEEDS * STEPS_PER_SPEED;
static const int WORM_HOLE_STEP = LIGHT_SPEED_STEP + 150;
static const int SLOW_DOWN_STEP = WORM_HOLE_STEP + 150;
static const int LAST_STEP = SLOW_DOWN_STEP + SPEEDS * STEPS_PER_SPEED;

// Position in the view that the stars come from
static const int STAR_CENTER = 175;
static const int STAR_COLOR = 15;

void TownsOverworld::launch() {
	Data::TownsCharacter &c = player();

	switch (c._shape) {
	case Data::TVEHICLE_ROCKET:
		message("flight.launch_a_shuttle");
		// Only the hyperdrive uses one up
		if (c._items[Data::TITEM_TRI_LITHIUM] <= 0) {
			sound().playEffect(Shared::kEffectFuzz);
			message("flight.shuttle_incapable");
			break;
		}
		message("flight.prepare_for_launch");
		_countdown = COUNTDOWN;
		_nextStepTime = g_system->getMillis() + COUNTDOWN_MILLIS;
		_state = kStateCountdown;
		break;
	case Data::TVEHICLE_PLANE:
		message("flight.launch_a_plane");
		if (c._items[Data::TITEM_BRASS_BUTTON] <= 0) {
			sound().playEffect(Shared::kEffectFuzz);
			message("flight.no_brass_button");
			break;
		}
		if (getRandomNumber(9) < 3) {
			message("flight.a_brass_button_broken");
			--c._items[Data::TITEM_BRASS_BUTTON];
		}
		_messageBox->advanceLine();
		_flight = kFlightPlane;
		_planeStep = Common::Point(0, -1);
		continueFlight();
		break;
	case Data::TOWNS_ON_FOOT:
		sound().playEffect(Shared::kEffectWhat);
		message("flight.launch_you_are_on_foot");
		break;
	default:
		sound().playEffect(Shared::kEffectWhat);
		message("flight.launch_what");
		break;
	}
}

void TownsOverworld::countDown() {
	_nextStepTime += COUNTDOWN_MILLIS;
	if (_countdown < 0) {
		takeOff();
		return;
	}

	_messageBox->setFontColor(14);
	_messageBox->applyFont();
	for (int i = 0; i < COUNTDOWN_LINES; ++i)
		_messageBox->advanceLine();
	printText("flight.countdown");
	printNumber(*_messageBox, _countdown, 2);
	printText("flight.liftoff");
	for (int i = 0; i < COUNTDOWN_LINES; ++i)
		_messageBox->advanceLine();
	_messageBox->setFontColor(15);
	--_countdown;
}

void TownsOverworld::takeOff() {
	Data::TownsCharacter &c = player();
	worlds().setObject(mapNumber(), c._x, c._y, Data::TOBJECT_NONE);
	message("flight.travel_throughout_the_galaxy");
	startFlash(kFlashSpell);
	sound().playTune(kTuneSpace);

	c._mapKind = Data::TMAP_WORLD;
	_effects.clear();
	_flight = kFlightSpace;
	_isAtPlanet = false;
	setupStars();
	drawLabels();
	drawStatus();
	printText("space.orbiting");
	printText(Data::TownsWorld::getPlanetKey(c._world));
	message("space.orbiting_end");
	message("space.cruising_speed");
	continueFlight();
}

void TownsOverworld::continueFlight() {
	_state = kStateFlying;
	_nextStepTime = g_system->getMillis() +
		(_flight == kFlightSpace ? STAR_MILLIS : FLIGHT_MILLIS);
	prompt();
}

void TownsOverworld::updateFlight(uint32 now) {
	if (now < _nextStepTime)
		return;
	if (now - _nextStepTime > MAX_LAG_MILLIS)
		_nextStepTime = now;

	while (now >= _nextStepTime) {
		if (_state == kStateCountdown) {
			countDown();
		} else if (_state == kStateHyperdrive) {
			updateHyperdrive();
		} else if (_state != kStateFlying) {
			break;
		} else if (_flight == kFlightSpace) {
			_nextStepTime += STAR_MILLIS;
			moveStars(false);
		} else {
			_nextStepTime += FLIGHT_MILLIS;
			moveInFlight();
		}
	}

	if (_state == kStateNone)
		return;
	if (_flight == kFlightSpace) {
		// The status doesn't change by itself
		drawMap();
		present();
	} else {
		redrawAll();
	}
}

void TownsOverworld::handleFlightCommand(const KeypressMessage &msg) {
	const bool isPlane = _flight == kFlightPlane;

	switch (msg.keycode) {
	case Common::KEYCODE_LEFT:
	case Common::KEYCODE_KP4:
		turnPlane(-1, 0, "flight.west");
		break;
	case Common::KEYCODE_RIGHT:
	case Common::KEYCODE_KP6:
		turnPlane(1, 0, "flight.east");
		break;
	case Common::KEYCODE_UP:
	case Common::KEYCODE_KP8:
		turnPlane(0, -1, "flight.north");
		break;
	case Common::KEYCODE_DOWN:
	case Common::KEYCODE_KP2:
		turnPlane(0, 1, "flight.south");
		break;
	case Common::KEYCODE_p:
	case Common::KEYCODE_RETURN:
	case Common::KEYCODE_KP_ENTER:
	case Common::KEYCODE_ESCAPE:
		message("move.pass");
		_messageBox->advanceLine();
		break;
	case Common::KEYCODE_j:
		jump();
		break;
	case Common::KEYCODE_l:
		land();
		break;
	case Common::KEYCODE_m:
		openSpellList();
		break;
	case Common::KEYCODE_r:
		openReadyList(kStateReadyWeapon);
		break;
	case Common::KEYCODE_v:
		viewMap();
		break;
	case Common::KEYCODE_w:
		openReadyList(kStateReadyArmour);
		break;
	case Common::KEYCODE_y:
		openYell();
		break;
	case Common::KEYCODE_z:
		openZtats();
		break;
	case Common::KEYCODE_SLASH:
	case Common::KEYCODE_KP_DIVIDE:
		openValuePage((_valuePage + 1) % kPageCount);
		return;
	default:
		if (msg.ascii == 0)
			return;
		message(isPlane ? "flight.no_effect" : "flight.no_effect_auto");
		break;
	}

	if (_state == kStateFlying)
		prompt();
	else if (_state == kStateCommand)
		endTurn();
}

void TownsOverworld::turnPlane(int deltaX, int deltaY, const char *directionKey) {
	if (_flight != kFlightPlane) {
		message("flight.no_effect_auto");
		return;
	}
	message(directionKey);
	_planeStep = Common::Point(deltaX, deltaY);
}

void TownsOverworld::moveInFlight() {
	Data::TownsCharacter &c = player();

	if (_flight == kFlightPlane) {
		c._x += _planeStep.x;
		c._y += _planeStep.y;
		if (_map.isEdge(c._x, c._y)) {
			// It flies on outside of the place
			leavePlace();
		} else {
			c._x = Data::TownsMap::wrap(c._x);
			c._y = Data::TownsMap::wrap(c._y);
		}
		return;
	}

	const int SPEED = 2;
	const int EXTRA_STEP = 4;
	c._x += SPEED;
	c._y += SPEED;
	if (++_orbitSteps % EXTRA_STEP == 0)
		++c._x;
	// The original starts over from the edge like this
	if (c._x >= Data::TOWNS_MAP_SIZE)
		c._x &= 1;
	if (c._y >= Data::TOWNS_MAP_SIZE)
		c._y &= 1;
}

void TownsOverworld::land() {
	const Data::TownsCharacter &c = player();
	const bool isPlane = _flight == kFlightPlane;

	message("flight.land");
	if (worlds().findMonster(mapNumber(), c._x, c._y) ||
			getObject(c._x, c._y) != Data::TOBJECT_NONE ||
			_map.getTerrain(c._x, c._y) != Data::TTILE_GRASS) {
		message(isPlane ? "flight.land_denied" : "flight.land_denied_auto");
		return;
	}

	message("flight.safty_landing");
	if (!isPlane)
		playWorldTune(c._world);
	_flight = kFlightNone;
	_isMove = false;
	_state = kStateCommand;
}

void TownsOverworld::jump() {
	sound().playEffect(Shared::kEffectWhat);
	message("command.jump_whhee");
	// The original shows the ending to cheaters
	if (player().getCheatMode() != Data::TCHEAT_NONE)
		win();
}

void TownsOverworld::drawSpaceStatus() {
	const int LOW_FUEL = 5;
	const Data::TownsCharacter &c = player();
	const int fuel = c._items[Data::TITEM_TRI_LITHIUM];

	_statusBox->setFontColor(fuel < LOW_FUEL ? 11 : 15);
	_statusBox->applyFont();
	_statusBox->setCursor(3, 1);
	printNumber(*_statusBox, c._hits, 4);
	_statusBox->setCursor(23, 1);
	printNumber(*_statusBox, fuel, 2);
	for (int i = 0; i < kCoordinates; ++i) {
		const int column = 4 + i * 8;
		_statusBox->fillArea(column, 2, column + 3, 2);
		_statusBox->setCursor(column, 2);
		printNumber(*_statusBox, _coordinates[i], 1);
	}
	_statusBox->setFontColor(15);
}

void TownsOverworld::setupStars() {
	const int FIRST = 32;
	const int RANGE = 288;

	Common::fill(_viewPixels.begin(), _viewPixels.end(), 0);
	for (Common::Point &star : _stars) {
		star.x = getRandomNumber(RANGE) + FIRST;
		star.y = getRandomNumber(RANGE) + FIRST;
		if (star.x == STAR_CENTER || star.y == STAR_CENTER)
			star.x = star.y = STAR_CENTER + 2;
		_viewPixels[star.y * kViewSize + star.x] = STAR_COLOR;
	}
}

void TownsOverworld::moveStars(bool leavesTrails) {
	const int SLOWNESS = 8;
	const int FIRST_NEW = 96;
	const int NEW_RANGE = 160;

	if (!leavesTrails)
		Common::fill(_viewPixels.begin(), _viewPixels.end(), 0);

	for (Common::Point &star : _stars) {
		const Common::Point old = star;
		star.x += (star.x - STAR_CENTER) / SLOWNESS;
		star.y += (star.y - STAR_CENTER) / SLOWNESS;
		if (star.x < 1 || star.x > kViewSize - 2 || star.y < 1 || star.y > kViewSize - 2) {
			star.x = getRandomNumber(NEW_RANGE) + FIRST_NEW;
			star.y = getRandomNumber(NEW_RANGE) + FIRST_NEW;
		}
		if (star == old) {
			// Too close to the center to move
			star.x += star.x < STAR_CENTER ? -SLOWNESS : SLOWNESS;
			star.y += star.y < STAR_CENTER ? -SLOWNESS : SLOWNESS;
		}
		_viewPixels[star.y * kViewSize + star.x] = STAR_COLOR;
	}
}

void TownsOverworld::handleSpaceCommand(const KeypressMessage &msg) {
	Data::TownsCharacter &c = player();

	switch (msg.keycode) {
	case Common::KEYCODE_p:
	case Common::KEYCODE_SPACE:
	case Common::KEYCODE_RETURN:
	case Common::KEYCODE_KP_ENTER:
	case Common::KEYCODE_ESCAPE:
		message("space.pass_universe");
		break;
	case Common::KEYCODE_h:
		message("space.hyperdrive");
		// Without a jump there is no way back to the planet, as in the original
		_isAtPlanet = false;
		if (c._items[Data::TITEM_TRI_LITHIUM] <= 0) {
			sound().playEffect(Shared::kEffectWhat);
			message("space.no_fuel");
			break;
		}
		--c._items[Data::TITEM_TRI_LITHIUM];
		message("space.set_auto_pilot");
		_coordinate = 0;
		askCoordinate();
		return;
	case Common::KEYCODE_l:
		message("space.landing_requested");
		if (_isAtPlanet) {
			enterOrbit();
			return;
		}
		sound().playEffect(Shared::kEffectFuzz);
		message("space.request_denied");
		break;
	case Common::KEYCODE_SLASH:
	case Common::KEYCODE_KP_DIVIDE:
		openValuePage((_valuePage + 1) % kPageCount);
		return;
	default:
		if (msg.keycode != Common::KEYCODE_LEFT && msg.keycode != Common::KEYCODE_RIGHT &&
				msg.keycode != Common::KEYCODE_UP && msg.keycode != Common::KEYCODE_DOWN &&
				msg.ascii == 0)
			return;
		message("space.computer_system_no_effect");
		break;
	}
	finishSpaceCommand();
}

void TownsOverworld::finishSpaceCommand() {
	// Nothing helps the player then, but the original goes on as well
	if (player()._items[Data::TITEM_TRI_LITHIUM] <= 0)
		message("space.thou_lost_in_the_space");
	continueFlight();
}

void TownsOverworld::askCoordinate() {
	static const char *const COORDINATE_KEYS[kCoordinates] = {
		"space.xeno", "space.yako", "space.zabo"
	};
	printText(COORDINATE_KEYS[_coordinate]);
	_entry.clear();
	_state = kStateCoordinate;
}

void TownsOverworld::handleCoordinateKey(const KeypressMessage &msg) {
	const uint MAX_DIGITS = 2;
	bool isCanceled = false;

	switch (msg.keycode) {
	case Common::KEYCODE_ESCAPE:
		isCanceled = true;
		break;
	case Common::KEYCODE_RETURN:
	case Common::KEYCODE_KP_ENTER:
		isCanceled = _entry.empty();
		break;
	case Common::KEYCODE_BACKSPACE:
	case Common::KEYCODE_LEFT:
		if (_entry.empty())
			sound().playEffect(Shared::kEffectWhat);
		eraseCharacter(*_messageBox);
		return;
	default:
		if (!Common::isDigit(msg.ascii)) {
			if (msg.ascii != 0)
				sound().playEffect(Shared::kEffectWhat);
			return;
		}
		typeCharacter(*_messageBox, (char)msg.ascii);
		if (_entry.size() < MAX_DIGITS)
			return;
		break;
	}

	eraseCursor(*_messageBox);
	_messageBox->advanceLine();
	if (isCanceled) {
		message("space.canceled");
		finishSpaceCommand();
		return;
	}

	_coordinates[_coordinate] = atoi(_entry.c_str());
	if (++_coordinate < kCoordinates) {
		askCoordinate();
		return;
	}
	message("space.hyperdrive_engaged");
	_hyperdriveStep = 0;
	_nextStepTime = g_system->getMillis();
	_state = kStateHyperdrive;
}

void TownsOverworld::updateHyperdrive() {
	const int step = _hyperdriveStep++;

	if (step == LIGHT_SPEED_STEP) {
		sound().playEffect(Shared::kEffectFire);
		message("space.light_speed");
	} else if (step == WORM_HOLE_STEP && getRandomNumber(9) == 0) {
		message("space.warm_hole");
		for (int &coordinate : _coordinates)
			coordinate = getRandomNumber(9);
	} else if (step == LAST_STEP) {
		finishHyperdrive();
		return;
	}

	const bool isLightSpeed = step >= LIGHT_SPEED_STEP && step < SLOW_DOWN_STEP;
	moveStars(isLightSpeed);
	if (isLightSpeed) {
		_nextStepTime += LIGHT_SPEED_MILLIS;
	} else {
		const int slowness = step < LIGHT_SPEED_STEP ? SPEEDS - step / STEPS_PER_SPEED :
			(step - SLOW_DOWN_STEP) / STEPS_PER_SPEED + 1;
		_nextStepTime += STAR_MILLIS * slowness / SPEEDS;
	}
}

void TownsOverworld::finishHyperdrive() {
	const int SUN = 4;
	Data::TownsCharacter &c = player();
	const int x = _coordinates[0];
	const int y = _coordinates[1];
	const int z = _coordinates[2];

	message("space.complete_normal_drive_now");
	if (x == SUN && y == SUN && z == SUN) {
		hitSun();
		return;
	}

	const int world = Data::TownsWorld::findPlanet(x, y, z);
	_isAtPlanet = world != Data::TWORLD_NONE;
	if (_isAtPlanet) {
		c._world = world;
		printText("space.orbiting");
		printText(Data::TownsWorld::getPlanetKey(world));
		message("space.orbiting_end");
	} else {
		_messageBox->advanceLine();
		message("space.you_are_lost_in_a");
	}
	drawStatus();
	finishSpaceCommand();
}

void TownsOverworld::hitSun() {
	Data::TownsCharacter &c = player();
	sound().playEffect(Shared::kEffectBump);
	message("space.you_hit_the_sun");
	message("space.you_burned_out_in_a");

	_flight = kFlightNone;
	drawLabels();
	damagePlayer(c._hits + 1);
	// A cheat can save the player, who is back where the flight began
	if (c._hits > 0 && !enterWorld(c._world)) {
		showDialog(_("Could not load the FM Towns map."));
		g_engine->quitGame();
		return;
	}
	beginTurn();
}

void TownsOverworld::enterOrbit() {
	Data::TownsCharacter &c = player();
	message("flight.enter_atmosphere");
	startFlash(kFlashSpell);
	if (!loadWorld(c._world)) {
		showDialog(_("Could not load the FM Towns map."));
		g_engine->quitGame();
		return;
	}
	openTimeGate();

	_flight = kFlightOrbit;
	_orbitSteps = 0;
	drawLabels();
	message("flight.orbiting");
	printText(Data::TownsWorld::getPlanetKey(c._world));
	message("flight.orbiting_end");
	continueFlight();
}

} // namespace Views
} // namespace Ultima2
} // namespace Ultima
