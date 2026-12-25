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

#include "common/system.h"
#include "common/translation.h"
#include "ultima/shared/fmt/towns_layout.h"
#include "ultima/shared/fmt/towns_screen.h"
#include "ultima/shared/fmt/towns_sjis_rasterizer.h"
#include "ultima/ultima2/ultima2.h"

namespace Ultima {
namespace Ultima2 {
namespace Views {

// The original runs as fast as it can draw, so this is an estimate
static const uint32 FRAME_MILLIS = 100;
static const uint PLAYER_FRAMES = 3;

// Position of the map on page 1
static const int VIEW_X = 64;
static const int VIEW_Y = 96;

static const int PROMPT_COLUMN = 2;
static const int FIGHTER_SPRITE = 0;

static const int TUNE_ERAS = 0;
static const int TUNE_PLANETS = 7;

// Where a new character starts
static const Data::TownsPosition START = { Data::TWORLD_1423_BC, 20, 20 };

void TownsOverworld::drawPosition() {
	const int ROW = 10;

	// Only the cheat modes of the original show it
	_valueBox->applyFont();
	_valueBox->fillArea(0, ROW, 31, ROW);
	printAt(*_valueBox, 0, ROW, "status.x");
	printNumber(*_valueBox, _player._x, 2);
	print(*_valueBox, "status.y");
	printNumber(*_valueBox, _player._y, 2);
}

void TownsOverworld::drawMap() {
	const int TILE_SIZE = Gfx::TownsTiles::kTileSize;
	const int CENTER = kViewTiles / 2;

	for (int y = 0; y < kViewTiles; ++y) {
		for (int x = 0; x < kViewTiles; ++x) {
			_tiles.drawTile(&_viewPixels[(y * kViewSize + x) * TILE_SIZE], kViewSize,
				_map.getTile(_player._x - CENTER + x, _player._y - CENTER + y));
		}
	}
	_tiles.drawSprite(&_viewPixels[(CENTER * kViewSize + CENTER) * TILE_SIZE],
		kViewSize, FIGHTER_SPRITE);

	screen().setWritePage(1);
	screen().putPixelBlock(&_viewPixels[0], _viewPixels.size(), VIEW_X, VIEW_Y,
		kViewSize, kViewSize, 8);
	screen().setWritePage(0);
}

void TownsOverworld::animate() {
	_tiles.animate();
	if (++_frame % PLAYER_FRAMES == 0)
		_tiles.swapSprite(FIGHTER_SPRITE);

	drawMap();
	drawCursor(*_messageBox);
	present();
}

void TownsOverworld::message(const char *key) {
	_messageBox->applyFont();
	print(*_messageBox, key);
	_messageBox->advanceLine();
}

void TownsOverworld::prompt() {
	_messageBox->setCursor(PROMPT_COLUMN, _messageBox->state().cursorRow);
}

void TownsOverworld::move(int deltaX, int deltaY, const char *directionKey) {
	const int x = Data::TownsMap::wrap(_player._x + deltaX);
	const int y = Data::TownsMap::wrap(_player._y + deltaY);

	message(directionKey);
	switch (_map.checkMove(x, y)) {
	case Data::TMOVE_OK:
		_player._x = x;
		_player._y = y;
		drawPosition();
		break;
	case Data::TMOVE_BLOCKED:
		sound().playEffect(Shared::kEffectBump);
		message(Data::TownsWorld::getTileKey(_map.getTerrain(x, y)));
		message("move.blocks_thing_spaced");
		break;
	case Data::TMOVE_NO_WAY:
		sound().playEffect(Shared::kEffectFuzz);
		message("move.you_cant_go_that_way");
		break;
	default:
		break;
	}
	_messageBox->advanceLine();
}

void TownsOverworld::start() {
	if (!_map.load() || !_tiles.load()) {
		showDialog(_("Could not load the FM Towns map."));
		g_engine->quitGame();
		return;
	}

	_viewPixels.resize(kViewSize * kViewSize);
	_frame = 0;

	openScreen();
	screen().drawMainScreenFrame(0, 24, 640, 400, 13);
	_statusBox = new Shared::TextBox(screen(), *_rasterizer);
	_valueBox = new Shared::TextBox(screen(), *_rasterizer);
	_messageBox = new Shared::TextBox(screen(), *_rasterizer);
	Shared::setupStatusColumn(*_statusBox, *_valueBox, *_messageBox, screen());
	prompt();

	_isActive = true;
	goTo(START);
}

void TownsOverworld::freeResources() {
	delete _statusBox;
	delete _valueBox;
	delete _messageBox;
	_statusBox = nullptr;
	_valueBox = nullptr;
	_messageBox = nullptr;

	if (_isActive) {
		sound().clearPendingEffects();
		sound().stopTune();
	}
	_isActive = false;
	Shared::TownsView::freeResources();
}

Shared::TownsScreen &TownsOverworld::screen() const {
	return *g_engine->_townsScreen;
}

Shared::TownsSound &TownsOverworld::sound() const {
	return *g_engine->_townsSound;
}

TownsOverworld::TownsOverworld() : Shared::TownsView("TownsOverworld"), _player(START) {
}

TownsOverworld::~TownsOverworld() {
	TownsOverworld::freeResources();
}

bool TownsOverworld::goTo(const Data::TownsPosition &position) {
	if (!_isActive || position._world < 0 || position._world >= Data::TOWNS_WORLD_COUNT ||
			position._x != Data::TownsMap::wrap(position._x) ||
			position._y != Data::TownsMap::wrap(position._y))
		return false;

	if (_map.world() != position._world) {
		if (!_tiles.loadMapTiles(Data::TownsWorld::getTileSet(position._world)))
			return false;
		_map.enterWorld(position._world);
		sound().playTune(position._world < Data::TownsWorld::kEras ? TUNE_ERAS : TUNE_PLANETS);
	}

	_player = position;
	drawPosition();
	drawMap();
	present();
	return true;
}

bool TownsOverworld::msgKeypress(const Graphics::Views::KeypressMessage &msg) {
	if (!_isActive)
		return true;

	switch (msg.keycode) {
	case Common::KEYCODE_LEFT:
	case Common::KEYCODE_KP4:
		move(-1, 0, "move.west");
		break;
	case Common::KEYCODE_RIGHT:
	case Common::KEYCODE_KP6:
		move(1, 0, "move.east");
		break;
	case Common::KEYCODE_UP:
	case Common::KEYCODE_KP8:
		move(0, -1, "move.north");
		break;
	case Common::KEYCODE_DOWN:
	case Common::KEYCODE_KP2:
		move(0, 1, "move.south");
		break;
	case Common::KEYCODE_p:
	case Common::KEYCODE_RETURN:
	case Common::KEYCODE_KP_ENTER:
	case Common::KEYCODE_ESCAPE:
		message("move.pass");
		break;
	default:
		if (msg.ascii == 0)
			return true;
		sound().playEffect(Shared::kEffectWhat);
		message("turn.what");
		break;
	}

	prompt();
	drawMap();
	present();
	return true;
}

bool TownsOverworld::tick() {
	const uint32 now = g_system->getMillis();
	if (_isActive && now >= _nextFrameTime) {
		_nextFrameTime = now + FRAME_MILLIS;
		animate();
	}
	return Shared::TownsView::tick();
}

} // namespace Views
} // namespace Ultima2
} // namespace Ultima
