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

#include "ultima/ultima3/views/fmt/towns_overworld.h"

#include "common/algorithm.h"
#include "common/system.h"
#include "common/translation.h"
#include "ultima/shared/fmt/towns_screen.h"
#include "ultima/ultima3/towns_music.h"
#include "ultima/ultima3/ultima3.h"

namespace Ultima {
namespace Ultima3 {
namespace Views {

// The original runs as fast as it can draw, so this is an estimate
static const uint32 FRAME_MILLIS = 100;
static const uint PARTY_FRAMES = 3;
static const int WIND_FRAMES = 25;

// Position of the map on page 1
static const int VIEW_X = 64;
static const int VIEW_Y = 96;

static const int PROMPT_COLUMN = 2;

// Picture of the first member, the others are below
static const int PLAYER_PICTURE_X = 580;
static const int PLAYER_PICTURE_Y = 63;
static const int PLAYER_DISTANCE = 64;
static const int DEAD_SPRITE = 0x7f;
static const int ASHES_SPRITE = 0x80;
static const int LOW_HITS = 50;

static const char *const WIND_KEYS[] = {
	"status.calm_wind", "status.north_wind", "status.east_wind",
	"status.south_wind", "status.west_wind"
};

static int getTune(int place) {
	switch (place) {
	case Data::TPLACE_NONE:
		return kTuneWorld;
	case Data::TPLACE_CASTLE_OF_BRITISH:
		return kTuneCastle;
	case Data::TPLACE_CASTLE_OF_EXODUS:
		return kTuneExodus;
	default:
		return kTuneTown;
	}
}

Data::TownsParty &TownsOverworld::party() const {
	return *g_engine->_townsParty;
}

Data::TownsWorldState &TownsOverworld::world() const {
	return *g_engine->_townsWorld;
}

void TownsOverworld::openPlayerBoxes() {
	for (int i = 0; i < Data::TOWNS_PARTY_SIZE; ++i) {
		_playerBoxes[i] = createBox(370, 47 + i * PLAYER_DISTANCE, 263, 52, 31, 2, 15, 15, 0);
		printName(*_playerBoxes[i], 0, 0, party().member(i)._name);
		printAt(*_playerBoxes[i], 2, 1, "status.hits_magic");
		printAt(*_playerBoxes[i], 2, 2, "status.food_level");
		drawPlayer(i);
	}
}

void TownsOverworld::drawPlayer(int index) {
	const int SIZE = Gfx::TownsTiles::kTileSize;
	const Data::TownsCharacter &c = party().member(index);
	Shared::TextBox &box = *_playerBoxes[index];

	if (!c.isAlive())
		box.setFontColor(14);
	else
		box.setFontColor(c._hits < LOW_HITS ? 11 : 15);
	box.applyFont();
	box.setCursor(6, 1);
	printNumber(box, c._hits, 4);
	box.setCursor(20, 1);
	printNumber(box, c._magic, 2);
	box.setCursor(6, 2);
	printNumber(box, c._food / Data::TOWNS_FOOD_UNIT, 4);
	box.setCursor(20, 2);
	printNumber(box, c.getLevel(), 2);
	box.setFontColor(15);

	int sprite = c.getSprite();
	if (c._status == Data::TSTATUS_DEAD)
		sprite = DEAD_SPRITE;
	else if (c._status == Data::TSTATUS_ASHES)
		sprite = ASHES_SPRITE;

	byte pixels[Gfx::TownsTiles::kTilePixels] = {};
	_tiles.drawSprite(pixels, SIZE, sprite, false);
	if (c._status == Data::TSTATUS_POISONED) {
		for (byte &pixel : pixels)
			pixel &= 0x0e;
	}
	screen().putPixelBlock(pixels, sizeof(pixels), PLAYER_PICTURE_X,
		PLAYER_PICTURE_Y + index * PLAYER_DISTANCE, SIZE, SIZE, 8);
}

void TownsOverworld::drawMap() {
	const int TILE_SIZE = Gfx::TownsTiles::kTileSize;
	const int CENTER = kViewTiles / 2;
	const bool isWorld = _map.place() == Data::TPLACE_NONE;
	byte view[kViewTiles * kViewTiles];
	_map.getView(_x, _y, view);

	Common::fill(_viewPixels.begin(), _viewPixels.end(), 0);
	for (int y = 0; y < kViewTiles; ++y) {
		for (int x = 0; x < kViewTiles; ++x) {
			// Hidden cells stay black
			_tiles.drawTile(&_viewPixels[(y * kViewSize + x) * TILE_SIZE], kViewSize,
				view[y * kViewTiles + x], isWorld);
		}
	}

	if (isWorld) {
		const Data::TownsPosition gate = world()._moons.getGate();
		const int x = Data::TownsMap::wrap(gate._x - _x + CENTER);
		const int y = Data::TownsMap::wrap(gate._y - _y + CENTER);
		if (x < kViewTiles && y < kViewTiles &&
				view[y * kViewTiles + x] != Data::TownsMap::kHiddenTile)
			_tiles.drawGate(&_viewPixels[(y * kViewSize + x) * TILE_SIZE], kViewSize,
				world()._moons.getGateSize());
	}
	_tiles.drawSprite(&_viewPixels[(CENTER * kViewSize + CENTER) * TILE_SIZE],
		kViewSize, _sprite);

	screen().setWritePage(1);
	screen().putPixelBlock(&_viewPixels[0], _viewPixels.size(), VIEW_X, VIEW_Y,
		kViewSize, kViewSize, 8);
	screen().setWritePage(0);
}

void TownsOverworld::drawMoons() {
	drawMoon(1, world()._moons.phase1());
	drawMoon(4, world()._moons.phase2());
}

void TownsOverworld::drawMoon(int column, int phase) {
	const int SIZE = Data::TownsMoons::kPictureSize;
	const Shared::TextBoxState &box = _moonBox->state();
	const uint16 *rows = Data::TownsMoons::getPicture(phase);
	byte pixels[SIZE * SIZE];

	for (int y = 0; y < SIZE; ++y) {
		for (int x = 0; x < SIZE; ++x) {
			const bool isSet = (rows[y] & (0x8000 >> x)) != 0;
			pixels[y * SIZE + x] = (byte)(isSet ? box.fontColor : box.backgroundColor);
		}
	}
	screen().putPixelBlock(pixels, sizeof(pixels), box.x + 4 + column * 8, box.y + 2,
		SIZE, SIZE, 8);
}

void TownsOverworld::updateWind() {
	if (--_windFrames >= 0)
		return;

	_windFrames = WIND_FRAMES;
	for (;;) {
		int wind = getRandomNumber(9);
		const bool isFinal = wind < ARRAYSIZE(WIND_KEYS);
		wind %= ARRAYSIZE(WIND_KEYS);
		if (isFinal || wind != _wind) {
			_wind = wind;
			break;
		}
	}

	_windBox->applyFont();
	_windBox->fillArea(0, 0, 19, 0);
	printAt(*_windBox, 0, 0, WIND_KEYS[_wind]);
}

void TownsOverworld::animate() {
	_tiles.animate();
	if (++_frame % PARTY_FRAMES == 0)
		_tiles.swapSprite(_sprite);

	drawMap();
	updateWind();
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
	const int x = _x + deltaX;
	const int y = _y + deltaY;

	message(directionKey);
	switch (_map.checkMove(x, y)) {
	case Data::TMOVE_OK:
		_x = Data::TownsMap::wrap(x);
		_y = Data::TownsMap::wrap(y);
		break;
	case Data::TMOVE_BLOCKED:
		sound().playEffect(Shared::kEffectBump);
		message(Data::TownsWorld::getTileKey(_map.getTerrain(x, y)));
		message("move.blocks_thing_spaced");
		_messageBox->advanceLine();
		break;
	case Data::TMOVE_NO_WAY:
		message("move.counter_blocks");
		_messageBox->advanceLine();
		break;
	case Data::TMOVE_END:
		sound().playEffect(Shared::kEffectBump);
		break;
	default:
		break;
	}
}

void TownsOverworld::saveGame() {
	message("quit.command");
	if (_map.place() != Data::TPLACE_NONE) {
		sound().playEffect(Shared::kEffectFuzz);
		message("quit.only_outdoors");
		return;
	}

	message("quit.please_wait");
	present();
	party()._x = _x;
	party()._y = _y;
	if (world().save() && party().saveParty())
		message("quit.save_end");
	else
		showDialog(_("Could not save the game."));

	_messageBox->applyFont();
	print(*_messageBox, "quit.exit_question");
	showInfo("ask.yes_or_no");
	_state = kStateConfirmExit;
}

void TownsOverworld::answerExit(const Graphics::Views::KeypressMessage &msg) {
	const char *key;
	switch (msg.keycode) {
	case Common::KEYCODE_y:
		replaceView("TownsTitle");
		return;
	case Common::KEYCODE_n:
		key = "ask.no";
		break;
	case Common::KEYCODE_ESCAPE:
		key = "ask.pass";
		break;
	default:
		return;
	}

	clearInfo();
	message(key);
	_state = kStateCommand;
	endTurn();
	prompt();
	drawMap();
	present();
}

void TownsOverworld::endTurn() {
	++party()._moves;

	// The moons only move in Sosaria
	if (_map.place() != Data::TPLACE_NONE)
		return;

	world()._moons.passTurn();
	_map.setDawnVisible(world()._moons.isDawnVisible());
	drawMoons();
}

void TownsOverworld::start() {
	// The party was loaded by the title. A world can be made again.
	const bool hasWorld = world().load() == Data::TLOAD_OK || world().create();
	if (!hasWorld || !_tiles.load()) {
		showDialog(_("Could not load the FM Towns map."));
		g_engine->quitGame();
		return;
	}

	_viewPixels.resize(kViewSize * kViewSize);
	_frame = 0;
	_windFrames = 0;
	_sprite = party().leader().getSprite();

	openScreen();
	screen().drawMainScreenFrame(0, 24, 640, 400, 13);
	openPlayerBoxes();
	_messageBox = createBox(370, 303, 263, 117, 31, 6, 15, 15, 0);
	_windBox = createBox(95, 401, 180, 20, 20, 0, 15, 15, 10);
	_moonBox = createBox(152, 25, 68, 20, 7, 0, 11, 14, 9);
	drawMoons();
	updateWind();
	prompt();

	_state = kStateCommand;
	if (!goTo(Data::TPLACE_NONE, party()._x, party()._y)) {
		_state = kStateNone;
		showDialog(_("Could not load the FM Towns map."));
		g_engine->quitGame();
	}
}

void TownsOverworld::freeResources() {
	for (Shared::TextBox *&box : _playerBoxes) {
		delete box;
		box = nullptr;
	}
	delete _messageBox;
	delete _windBox;
	delete _moonBox;
	_messageBox = nullptr;
	_windBox = nullptr;
	_moonBox = nullptr;

	if (isActive()) {
		sound().clearPendingEffects();
		sound().stopTune();
	}
	_state = kStateNone;
	TownsGameView::freeResources();
}

TownsOverworld::TownsOverworld() : TownsGameView("TownsOverworld") {
}

TownsOverworld::~TownsOverworld() {
	TownsOverworld::freeResources();
}

bool TownsOverworld::goTo(int place, int x, int y) {
	if (!isActive() || x != Data::TownsMap::wrap(x) || y != Data::TownsMap::wrap(y))
		return false;

	if (place == Data::TPLACE_NONE) {
		if (!_map.enterWorld())
			return false;
		_map.setDawnVisible(world()._moons.isDawnVisible());
	} else {
		if (place < 0 || place >= Data::TPLACE_COUNT)
			return false;
		// Dungeons and Ambrosia are shown in another way
		const Data::TownsMapKind kind = Data::TownsWorld::getPlace(place)._kind;
		if ((kind != Data::TMAP_TOWN && kind != Data::TMAP_EXODUS) || !_map.enterPlace(place))
			return false;
	}

	_x = x;
	_y = y;
	sound().playTune(getTune(place));
	drawMap();
	present();
	return true;
}

void TownsOverworld::setMoons(int phase1, int phase2) {
	if (!isActive())
		return;

	world()._moons.set(phase1, phase2);
	_map.setDawnVisible(world()._moons.isDawnVisible());
	drawMoons();
	drawMap();
	present();
}

bool TownsOverworld::msgKeypress(const Graphics::Views::KeypressMessage &msg) {
	if (_state == kStateConfirmExit) {
		answerExit(msg);
		return true;
	}
	if (_state != kStateCommand)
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
	case Common::KEYCODE_RETURN:
	case Common::KEYCODE_KP_ENTER:
	case Common::KEYCODE_ESCAPE:
		message("common.pass");
		break;
	case Common::KEYCODE_q:
		saveGame();
		if (_state != kStateCommand) {
			present();
			return true;
		}
		break;
	default:
		if (msg.ascii == 0)
			return true;
		sound().playEffect(Shared::kEffectWhat);
		message("turn.what");
		break;
	}

	endTurn();
	prompt();
	drawMap();
	present();
	return true;
}

bool TownsOverworld::tick() {
	const uint32 now = g_system->getMillis();
	if (isActive() && now >= _nextFrameTime) {
		_nextFrameTime = now + FRAME_MILLIS;
		animate();
	}
	return TownsGameView::tick();
}

} // namespace Views
} // namespace Ultima3
} // namespace Ultima
