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

#include "ultima/ultima1/views/fmt/towns_overworld.h"

#include "common/system.h"
#include "common/translation.h"
#include "gui/message.h"
#include "ultima/ultima1/ultima1.h"
#include "ultima/ultima1/data/map.h"
#include "ultima/ultima1/gfx/fmt/darkness_layout.h"
#include "ultima/ultima1/gfx/fmt/towns_screen.h"

namespace Ultima {
namespace Ultima1 {
namespace Views {

// The original runs as fast as it can draw, so this is an estimate
static const uint32 FRAME_MILLIS = 100;
// Passes by itself when no key is pressed for this long
static const uint IDLE_FRAMES = 1500;
static const uint PLAYER_FRAMES = 3;
static const int MAX_VALUE = 9999;

// Position of the map on page 1
static const int VIEW_X = 64;
static const int VIEW_Y = 96;

// Turns until one food is used up, for each vehicle
static const int FOOD_TURNS[] = { 2, 3, 3, 4, 5, 6, 11, 11 };

// In the order of TownsMoveResult
static const char *const MOVE_KEYS[] = {
	"movement.no_water", "movement.no_mountains", "movement.no_woods_aircar",
	"movement.frigate_on_land", "movement.raft_on_land", "movement.blocked_by",
	"movement.vehicle_stuck"
};

Data::TownsCharacter &TownsOverworld::player() {
	return g_engine->_townsCharacter;
}

int TownsOverworld::playerSprite() const {
	return player()._class * 2;
}

void TownsOverworld::drawStatusLabels() {
	printName(*_statusBox, 2, 0, player()._name);
	printAt(*_statusBox, 2, 1, "stats.hp_ex_label");
	printAt(*_statusBox, 2, 2, "stats.fd_cn_label");

	printAt(*_attributeBox, 0, 1, "stats.strength");
	printAt(*_attributeBox, 0, 2, "stats.agility");
	printAt(*_attributeBox, 0, 3, "stats.stamina");
	printAt(*_attributeBox, 0, 4, "stats.charisma");
	printAt(*_attributeBox, 0, 5, "stats.wisdom");
	printAt(*_attributeBox, 0, 6, "stats.intelligence");
	printAt(*_attributeBox, 0, 8, "weapons.weap_label");
	printAt(*_attributeBox, 0, 9, "weapons.armr_label");
}

void TownsOverworld::drawResources() {
	Data::TownsCharacter &c = player();
	c._hits = CLIP(c._hits, 0, MAX_VALUE);
	c._food = CLIP(c._food, 0, MAX_VALUE);
	c._experience = CLIP(c._experience, 0, MAX_VALUE);
	c._gold = CLIP(c._gold, 0, MAX_VALUE);

	_statusBox->setFontColor(c._hits == 0 ? 14 : (c._hits < 50 ? 11 : 15));
	_statusBox->applyFont();
	_statusBox->setCursor(7, 1);
	printNumber(*_statusBox, c._hits, 4);
	_statusBox->setCursor(7, 2);
	printNumber(*_statusBox, c._food, 4);
	_statusBox->setCursor(22, 1);
	printNumber(*_statusBox, c._experience, 4);
	_statusBox->setCursor(22, 2);
	printNumber(*_statusBox, c._gold, 4);
	_statusBox->setFontColor(15);
}

void TownsOverworld::drawAttributes() {
	const Data::TownsCharacter &c = player();
	const int attributes[] = {
		c._strength, c._agility, c._stamina, c._charisma, c._wisdom, c._intelligence
	};

	_attributeBox->setFontColor(12);
	_attributeBox->applyFont();
	for (int i = 0; i < ARRAYSIZE(attributes); ++i) {
		_attributeBox->setCursor(24, 1 + i);
		printNumber(*_attributeBox, attributes[i], 3);
	}

	_attributeBox->fillArea(12, 8, 31, 9);
	_attributeBox->setFontColor(11);
	printAt(*_attributeBox, 12, 8,
		Common::String::format("weapon_names.weapon%d", c._readyWeapon).c_str());
	printAt(*_attributeBox, 12, 9,
		Common::String::format("armour_names.armour%d", c._readyArmour).c_str());
	_attributeBox->setFontColor(15);
}

void TownsOverworld::drawMap() {
	const int left = player()._mapX - kViewTiles / 2;
	const int top = player()._mapY - kViewTiles / 2;

	for (int y = 0; y < kViewTiles; ++y) {
		for (int x = 0; x < kViewTiles; ++x) {
			byte *dest = &_viewPixels[(y * kViewSize + x) * Gfx::TownsTiles::kTileSize];
			_tiles.drawTile(dest, kViewSize, _world.getTerrain(left + x, top + y));
		}
	}

	for (const Data::TownsEntity &entity : _world.entities())
		drawSpriteAt(entity._x, entity._y, entity._sprite);
	drawSpriteAt(player()._mapX, player()._mapY, playerSprite());

	screen().setWritePage(1);
	screen().putPixelBlock(&_viewPixels[0], _viewPixels.size(), VIEW_X, VIEW_Y,
		kViewSize, kViewSize, 8);
	screen().setWritePage(0);
}

void TownsOverworld::drawSpriteAt(int mapX, int mapY, int sprite) {
	const int x = Data::TownsWorld::wrapX(mapX - player()._mapX + kViewTiles / 2);
	const int y = Data::TownsWorld::wrapY(mapY - player()._mapY + kViewTiles / 2);
	if (x < kViewTiles && y < kViewTiles)
		_tiles.drawSprite(&_viewPixels[(y * kViewSize + x) * Gfx::TownsTiles::kTileSize],
			kViewSize, sprite);
}

void TownsOverworld::message(const char *key) {
	_messageBox->applyFont();
	print(*_messageBox, key);
	_messageBox->advanceLine();
}

void TownsOverworld::animate() {
	++_frame;
	_tiles.animate();
	if (_frame % PLAYER_FRAMES == 0)
		_tiles.swapSprite(playerSprite());

	for (const Data::TownsEntity &entity : _world.entities()) {
		if (getRandomNumber(0, 6) == 0)
			_tiles.swapSprite(entity._sprite);
	}

	drawMap();
	drawCursor(*_messageBox);
	present();
}

void TownsOverworld::pass() {
	message("space.pass");
	endTurn();
}

void TownsOverworld::move(int deltaX, int deltaY, const char *directionKey) {
	Data::TownsCharacter &c = player();
	const Data::TownsMoveResult result = _world.checkMove(
		c._mapX + deltaX, c._mapY + deltaY, c._vehicle);

	if (result == Data::TMOVE_OK) {
		c._mapX = Data::TownsWorld::wrapX(c._mapX + deltaX);
		c._mapY = Data::TownsWorld::wrapY(c._mapY + deltaY);
		_messageBox->applyFont();
		print(*_messageBox, directionKey);
		message("movement.moved");
	} else if (result != Data::TMOVE_SILENT) {
		message(MOVE_KEYS[result]);
	}
	endTurn();
}

void TownsOverworld::endTurn() {
	Data::TownsCharacter &c = player();
	_idleFrames = 0;
	++c._turnCount;

	if (_foodCounter >= FOOD_TURNS[c._vehicle]) {
		_foodCounter = 0;
		--c._food;
		drawResources();
	}
	++_foodCounter;

	if (c._hits < 1 || c._food < 1)
		die();

	drawMap();
	present();
}

void TownsOverworld::die() {
	Data::TownsCharacter &c = player();
	message("mondain.thou_art_dead");
	message("mondain.attempting_resurrection");

	// The original counts these up, and by at least 11
	c._hits = 99;
	c._food = 99;
	c._gold = MAX(c._gold / 2, 11);
	c._experience = MAX(c._experience, 11);
	for (int i = 1; i < ARRAYSIZE(c._weapons); ++i)
		c._weapons[i] /= 2;
	c._readyWeapon = 0;
	c._readyArmour = 0;
	c._readySpell = 0;

	findStartingPlace();
	drawResources();
	drawAttributes();
	message("mondain.returned");
}

void TownsOverworld::findStartingPlace() {
	const int MAX_TRIES = 10000;
	Data::TownsCharacter &c = player();
	const int continent = Data::TownsWorld::getContinent(c._mapX, c._mapY);

	for (int i = 0; i < MAX_TRIES; ++i) {
		int x = c._mapX + getRandomNumber(-10, 10);
		int y = c._mapY + getRandomNumber(-10, 10);
		if (x < 2 || x >= Data::OVERWORLD_WIDTH - 2)
			x = c._mapX;
		if (y < 2 || y >= Data::OVERWORLD_HEIGHT - 2)
			y = c._mapY;

		const int tile = _world.getTile(x, y);
		if (Data::TownsWorld::getContinent(x, y) == continent &&
				(tile == Data::TTILE_GRASS || tile == Data::TTILE_WOODS)) {
			c._mapX = x;
			c._mapY = y;
			return;
		}
	}
}

void TownsOverworld::quitToTitle() {
	GUI::MessageDialog dialog(
		_("Saving is not implemented yet for the FM Towns version. Return to the title without saving?"),
		_("Yes"), _("No"));
	if (dialog.runModal() == GUI::kMessageOK)
		replaceView("TownsTitle");
	else
		redraw();
}

void TownsOverworld::start() {
	if (!_world.load(player()) || !_tiles.load()) {
		showDialog(_("Could not load the FM Towns map."));
		replaceView("TownsTitle");
		return;
	}

	// The game starts on foot, with a vehicle in use left where the player is
	player()._vehicle = 0;
	_viewPixels.resize(kViewSize * kViewSize);
	_frame = 0;
	_idleFrames = 0;
	_foodCounter = 1;

	openScreen();
	screen().drawMainScreenFrame(0, 24, 640, 400, 13);
	_statusBox = new Gfx::TextBox(screen(), *_rasterizer);
	_attributeBox = new Gfx::TextBox(screen(), *_rasterizer);
	_messageBox = new Gfx::TextBox(screen(), *_rasterizer);
	_locationBox = new Gfx::TextBox(screen(), *_rasterizer);
	Gfx::setupStatusColumn(*_statusBox, *_attributeBox, *_messageBox, screen(), *_rasterizer);
	Gfx::setupLocationBox(*_locationBox, screen(), *_rasterizer);

	drawStatusLabels();
	drawResources();
	drawAttributes();
	if (player()._hits < 1 || player()._food < 1)
		die();

	_running = true;
	drawMap();
	present();
}

void TownsOverworld::freeResources() {
	delete _statusBox;
	delete _attributeBox;
	delete _messageBox;
	delete _locationBox;
	_statusBox = nullptr;
	_attributeBox = nullptr;
	_messageBox = nullptr;
	_locationBox = nullptr;

	_running = false;
	TownsGameView::freeResources();
}

TownsOverworld::TownsOverworld() : TownsGameView("TownsOverworld") {
}

TownsOverworld::~TownsOverworld() {
	TownsOverworld::freeResources();
}

bool TownsOverworld::msgKeypress(const KeypressMessage &msg) {
	if (!_running)
		return true;

	switch (msg.keycode) {
	case Common::KEYCODE_LEFT:
	case Common::KEYCODE_KP4:
		move(-1, 0, "movement.west");
		break;
	case Common::KEYCODE_RIGHT:
	case Common::KEYCODE_KP6:
		move(1, 0, "movement.east");
		break;
	case Common::KEYCODE_UP:
	case Common::KEYCODE_KP8:
		move(0, -1, "movement.north");
		break;
	case Common::KEYCODE_DOWN:
	case Common::KEYCODE_KP2:
		move(0, 1, "movement.south");
		break;
	case Common::KEYCODE_SPACE:
	case Common::KEYCODE_RETURN:
	case Common::KEYCODE_KP_ENTER:
	case Common::KEYCODE_ESCAPE:
	case Common::KEYCODE_p:
		pass();
		break;
	case Common::KEYCODE_q:
		quitToTitle();
		break;
	default:
		// Also for the commands that aren't implemented yet
		if (msg.ascii > 0 && msg.ascii < 128) {
			message("ui.huh");
			endTurn();
		}
		break;
	}
	return true;
}

bool TownsOverworld::tick() {
	const uint32 now = g_system->getMillis();
	if (_running && now >= _nextFrameTime) {
		_nextFrameTime = now + FRAME_MILLIS;
		animate();
		if (++_idleFrames >= IDLE_FRAMES)
			pass();
	}
	return TownsGameView::tick();
}

} // namespace Views
} // namespace Ultima1
} // namespace Ultima
