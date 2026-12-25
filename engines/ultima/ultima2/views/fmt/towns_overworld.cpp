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
#include "common/util.h"
#include "ultima/shared/fmt/fmtowns_resources.h"
#include "ultima/shared/fmt/towns_layout.h"
#include "ultima/shared/fmt/towns_screen.h"
#include "ultima/shared/fmt/towns_sjis_rasterizer.h"
#include "ultima/ultima2/data/towns_world_state.h"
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
static const int LIST_LINES = 9;

static const char *const ATTRIBUTE_KEYS[] = {
	"status_page.strength", "status_page.agility", "status_page.intelli",
	"status_page.wisdom", "status_page.charisma", "status_page.stamina",
	"status_page.wea", "status_page.arm"
};

static const char *const COMMAND_KEYS[LIST_LINES] = {
	"status_page.commands1", "status_page.commands2", "status_page.commands3",
	"status_page.commands4", "status_page.commands5", "status_page.commands6",
	"status_page.commands7", "status_page.commands8", "status_page.commands9"
};

static const char *const MAGIC_KEYS[LIST_LINES] = {
	"status_page.b_light", "status_page.c_down_ladder", "status_page.d_up_ladder",
	"status_page.e_pass_wall", "status_page.f_surface", "status_page.g_prayer",
	"status_page.h_magic_missile", "status_page.i_blink", "status_page.j_kill"
};

Data::TownsCharacter &TownsOverworld::player() const {
	return g_engine->_townsRoster->current();
}

void TownsOverworld::drawLabels() {
	printName(*_statusBox, 0, 0, player()._name);
	printAt(*_statusBox, 2, 1, "status.h_e");
	printAt(*_statusBox, 2, 2, "status.f_g");
}

void TownsOverworld::drawStatus() {
	const int LOW_HITS = 50;
	const Data::TownsCharacter &c = player();
	const struct {
		int _column;
		int _row;
		int _value;
	} VALUES[] = {
		{ 5, 1, c._hits },
		{ 19, 1, c._experience },
		{ 5, 2, c._food / Data::TOWNS_FOOD_UNIT },
		{ 19, 2, c._gold }
	};

	_statusBox->setFontColor(c._hits < LOW_HITS ? 11 : 15);
	_statusBox->applyFont();
	for (const auto &value : VALUES) {
		_statusBox->setCursor(value._column, value._row);
		printNumber(*_statusBox, value._value, 4);
	}
	_statusBox->setFontColor(15);

	drawPlayerImage();
	drawValues();
	drawPosition();
}

void TownsOverworld::drawPlayerImage() {
	const int TILE_SIZE = Gfx::TownsTiles::kTileSize;
	byte image[Gfx::TownsTiles::kTilePixels] = {};

	_tiles.drawSprite(image, TILE_SIZE, player()._sprite);
	screen().putPixelBlock(image, sizeof(image), 594, 63, TILE_SIZE, TILE_SIZE, 8);
}

void TownsOverworld::openValuePage(int page) {
	_valuePage = page;
	_valueBox->applyFont();
	_valueBox->fillArea(0, 0, 31, 10);

	if (page == kPageAttributes) {
		for (int i = 0; i < ARRAYSIZE(ATTRIBUTE_KEYS); ++i)
			printAt(*_valueBox, 0, 1 + i, ATTRIBUTE_KEYS[i]);
	} else {
		const bool isMagic = page == kPageMagic;
		printAt(*_valueBox, 2, 0, isMagic ? "status_page.magic" : "status_page.commands");
		for (int i = 0; i < LIST_LINES; ++i)
			printAt(*_valueBox, 0, 1 + i, isMagic ? MAGIC_KEYS[i] : COMMAND_KEYS[i]);
	}
	drawValues();
	drawPosition();
}

void TownsOverworld::drawValues() {
	if (_valuePage != kPageAttributes)
		return;

	const Data::TownsCharacter &c = player();
	const int attributes[] = {
		c._strength, c._agility, c._intelligence, c._wisdom, c._charisma, c._stamina
	};

	_valueBox->applyFont();
	for (int i = 0; i < ARRAYSIZE(attributes); ++i) {
		_valueBox->setCursor(20, 1 + i);
		printNumber(*_valueBox, attributes[i], 2);
	}
	_valueBox->fillArea(8, 7, 31, 8);
	printAt(*_valueBox, 8, 7, Data::TownsItems::getWeaponKey(c._readyWeapon));
	printAt(*_valueBox, 8, 8, Data::TownsItems::getArmourKey(c._readyArmour));
}

void TownsOverworld::drawPosition() {
	const int ROW = 10;
	if (player().getCheatMode() == Data::TCHEAT_NONE)
		return;

	_valueBox->applyFont();
	_valueBox->fillArea(0, ROW, 31, ROW);
	printAt(*_valueBox, 0, ROW, "status.x");
	printNumber(*_valueBox, player()._x, 2);
	print(*_valueBox, "status.y");
	printNumber(*_valueBox, player()._y, 2);
}

void TownsOverworld::drawMap() {
	const int TILE_SIZE = Gfx::TownsTiles::kTileSize;
	const int CENTER = kViewTiles / 2;
	const Data::TownsCharacter &c = player();

	for (int y = 0; y < kViewTiles; ++y) {
		for (int x = 0; x < kViewTiles; ++x) {
			_tiles.drawTile(&_viewPixels[(y * kViewSize + x) * TILE_SIZE], kViewSize,
				_map.getTile(c._x - CENTER + x, c._y - CENTER + y));
		}
	}
	_tiles.drawSprite(&_viewPixels[(CENTER * kViewSize + CENTER) * TILE_SIZE],
		kViewSize, c._sprite);

	screen().setWritePage(1);
	screen().putPixelBlock(&_viewPixels[0], _viewPixels.size(), VIEW_X, VIEW_Y,
		kViewSize, kViewSize, 8);
	screen().setWritePage(0);
}

void TownsOverworld::animate() {
	_tiles.animate();
	if (++_frame % PLAYER_FRAMES == 0)
		_tiles.swapSprite(player()._sprite);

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
	Data::TownsCharacter &c = player();
	const int x = Data::TownsMap::wrap(c._x + deltaX);
	const int y = Data::TownsMap::wrap(c._y + deltaY);

	message(directionKey);
	switch (_map.checkMove(x, y)) {
	case Data::TMOVE_OK:
		c._x = x;
		c._y = y;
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

void TownsOverworld::saveAndQuit() {
	message("command.quit_and_save_game");

	if (player()._mapKind != Data::TMAP_WORLD || _map.world() >= Data::TownsWorld::kEras) {
		sound().playEffect(Shared::kEffectFuzz);
		message("command.only_on_suface");
		return;
	}

	Data::TownsRoster &roster = *g_engine->_townsRoster;
	message("command.please_wait");
	player()._japanese = Shared::FMTownsResources::isJapanese();
	if (g_engine->_townsWorlds->save(roster.currentSlot()) && roster.save())
		message("command.save_end");
	else
		message("disk.save_error");

	_messageBox->applyFont();
	print(*_messageBox, "command.exit_to_menu");
	showInfo("ask.yes_or_no");
	_askExit = true;
}

void TownsOverworld::handleExitKey(const Graphics::Views::KeypressMessage &msg) {
	const char *answerKey;
	switch (msg.keycode) {
	case Common::KEYCODE_y:
		answerKey = "ask.yes";
		break;
	case Common::KEYCODE_n:
		answerKey = "ask.no";
		break;
	case Common::KEYCODE_ESCAPE:
		answerKey = "ask.pass";
		break;
	default:
		return;
	}

	eraseCursor(*_messageBox);
	message(answerKey);
	clearInfo();
	_askExit = false;
	if (msg.keycode == Common::KEYCODE_y) {
		replaceView("TownsTitle");
		return;
	}
	prompt();
	present();
}

void TownsOverworld::start() {
	if (!_map.load() || !_tiles.load()) {
		showDialog(_("Could not load the FM Towns map."));
		g_engine->quitGame();
		return;
	}

	_viewPixels.resize(kViewSize * kViewSize);
	_frame = 0;
	_askExit = false;

	Data::TownsCharacter &c = player();
	c._sprite = c.getSprite();
	if (c._shape < 1 || c._shape > 4)
		c._shape = Data::TOWNS_ON_FOOT;
	// The game is only saved in the worlds, but the original could be changed
	if (c._mapKind != Data::TMAP_WORLD) {
		c._mapKind = Data::TMAP_WORLD;
		c._x = Data::TownsMap::wrap(c._worldX);
		c._y = Data::TownsMap::wrap(c._worldY);
	}

	openScreen();
	screen().drawMainScreenFrame(0, 24, 640, 400, 13);
	_statusBox = new Shared::TextBox(screen(), *_rasterizer);
	_valueBox = new Shared::TextBox(screen(), *_rasterizer);
	_messageBox = new Shared::TextBox(screen(), *_rasterizer);
	Shared::setupStatusColumn(*_statusBox, *_valueBox, *_messageBox, screen());
	drawLabels();
	openValuePage(kPageAttributes);
	prompt();

	_isActive = true;
	if (!goTo(position())) {
		_isActive = false;
		showDialog(_("Could not load the FM Towns map."));
		g_engine->quitGame();
	}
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
	TownsGameView::freeResources();
}

TownsOverworld::TownsOverworld() : TownsGameView("TownsOverworld") {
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
		sound().playTune(position._world < Data::TownsWorld::kEras ? kTuneEras : kTunePlanets);
	}

	Data::TownsCharacter &c = player();
	c._world = position._world;
	c._x = position._x;
	c._y = position._y;
	drawStatus();
	drawMap();
	present();
	return true;
}

Data::TownsPosition TownsOverworld::position() const {
	const Data::TownsCharacter &c = player();
	const Data::TownsPosition position = { c._world, c._x, c._y };
	return position;
}

bool TownsOverworld::msgKeypress(const Graphics::Views::KeypressMessage &msg) {
	if (!_isActive)
		return true;

	if (_askExit) {
		handleExitKey(msg);
		return true;
	}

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
	case Common::KEYCODE_q:
		saveAndQuit();
		break;
	case Common::KEYCODE_SLASH:
	case Common::KEYCODE_KP_DIVIDE:
		openValuePage((_valuePage + 1) % kPageCount);
		break;
	default:
		if (msg.ascii == 0)
			return true;
		sound().playEffect(Shared::kEffectWhat);
		message("turn.what");
		break;
	}

	if (!_askExit)
		prompt();
	drawStatus();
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
	return TownsGameView::tick();
}

} // namespace Views
} // namespace Ultima2
} // namespace Ultima
