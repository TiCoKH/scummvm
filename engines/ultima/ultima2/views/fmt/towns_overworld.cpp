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
#include "graphics/surface.h"
#include "ultima/shared/fmt/fmtowns_resources.h"
#include "ultima/shared/fmt/tiff_loader.h"
#include "ultima/shared/fmt/towns_layout.h"
#include "ultima/shared/fmt/towns_screen.h"
#include "ultima/shared/fmt/towns_sjis_rasterizer.h"
#include "ultima/ultima2/towns_music.h"
#include "ultima/ultima2/ultima2.h"

namespace Ultima {
namespace Ultima2 {
namespace Views {

// The original runs as fast as it can draw, so this is an estimate
static const uint32 FRAME_MILLIS = 100;
static const uint PLAYER_FRAMES = 3;
static const uint32 SLEEP_MILLIS = 800;

// Position of the map on page 1
static const int VIEW_X = 64;
static const int VIEW_Y = 96;

static const int PROMPT_COLUMN = 2;
static const int LIST_LINES = 9;

static const int FOOD_PER_TURN = 15;
static const int FOOD_PER_DUNGEON_TURN = 10;
static const int HUNGER_DAMAGE = 10;
static const int FIELD_DAMAGE = 1000;
static const int MARSH_DAMAGE = 1;
static const int STOPPED_TURNS = 10;

// Sprites of the player in a vehicle. Frigate and horse have two more for east.
static const int FRIGATE_SPRITE = 0x8c;
static const int HORSE_SPRITE = 0x90;
static const int PLANE_SPRITE = 0x94;
static const int ROCKET_SPRITE = 0x96;

struct Vehicle {
	int _object;
	int _shape;
	int _item;					// Needed and used up, -1 for none
	const char *_boardKey;
	const char *_refusedKey;
};

static const Vehicle VEHICLES[] = {
	{ Data::TOBJECT_HORSE_1, Data::TVEHICLE_HORSE, -1,
		"command.b_mount_a_horse", nullptr },
	{ Data::TOBJECT_HORSE_2, Data::TVEHICLE_HORSE, -1,
		"command.b_mount_a_horse", nullptr },
	{ Data::TOBJECT_FRIGATE_1, Data::TVEHICLE_FRIGATE, Data::TITEM_BLUE_TASSLE,
		"command.board_a_frigate", "command.the_crew_of_this_ship" },
	{ Data::TOBJECT_FRIGATE_2, Data::TVEHICLE_FRIGATE, Data::TITEM_BLUE_TASSLE,
		"command.board_a_frigate", "command.the_crew_of_this_ship" },
	{ Data::TOBJECT_PIRATES, Data::TVEHICLE_FRIGATE, Data::TITEM_BLUE_TASSLE,
		"command.board_a_frigate", "command.the_crew_of_this_ship" },
	{ Data::TOBJECT_PLANE & 0xff, Data::TVEHICLE_PLANE, Data::TITEM_SKULL_KEY,
		"command.board_a_plane", "command.strange_you_cant_get_in" },
	{ Data::TOBJECT_ROCKET & 0xff, Data::TVEHICLE_ROCKET, Data::TITEM_ANKH,
		"command.board_a_shuttle", "command.a_metalic_voice_commands_you" }
};

// Vehicles that wait in 1423 B.C. for a dungeon master
static const Data::TownsObject CHEAT_VEHICLES[] = {
	{ Data::TOBJECT_PLANE, 34, 20 },
	{ Data::TOBJECT_ROCKET, 35, 21 },
	{ Data::TOBJECT_FRIGATE_2, 33, 22 },
	{ Data::TOBJECT_HORSE_2, 36, 21 }
};

struct FlashColor {
	byte _index;
	byte _rgb[3];
};

static const FlashColor SPELL_COLORS[] = {
	{ 1, { 200, 150, 0 } }, { 2, { 0, 255, 0 } }, { 4, { 0, 200, 5 } },
	{ 5, { 0, 100, 0 } }, { 6, { 0, 255, 150 } }, { 7, { 255, 255, 255 } }
};
static const int SPELL_FLASH_FRAMES = 4;
static const int VICTORY_FLASH_FRAMES = 3 * SPELL_FLASH_FRAMES;
static const int GATE_FLASH_FRAMES = 7;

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

static const char *getObjectKey(int object) {
	switch (object) {
	case Data::TOBJECT_HORSE_1:
	case Data::TOBJECT_HORSE_2:
		return "tile.horse";
	case Data::TOBJECT_FRIGATE_1:
	case Data::TOBJECT_FRIGATE_2:
		return "tile.ship";
	case Data::TTILE_TIME_GATE:
		return "tile.time_door";
	default:
		return nullptr;
	}
}

Data::TownsCharacter &TownsOverworld::player() {
	return g_engine->_townsRoster->current();
}

Data::TownsWorldState &TownsOverworld::worlds() {
	return *g_engine->_townsWorlds;
}

int TownsOverworld::playerSprite() const {
	const int facing = _facingEast ? 2 : 0;
	switch (player()._shape) {
	case Data::TVEHICLE_FRIGATE:
		return FRIGATE_SPRITE + facing;
	case Data::TVEHICLE_HORSE:
		return HORSE_SPRITE + facing;
	case Data::TVEHICLE_PLANE:
		return PLANE_SPRITE;
	case Data::TVEHICLE_ROCKET:
		return ROCKET_SPRITE;
	default:
		return player()._sprite;
	}
}

int TownsOverworld::mapNumber() const {
	return _map.place() ? (int)Data::TownsWorldState::kPlace : _map.world();
}

void TownsOverworld::drawLabels() {
	_statusBox->applyFont();
	_statusBox->fillArea(0, 0, _statusBox->state().maxColumns, 2);
	printName(*_statusBox, 0, 0, player()._name);
	if (_flight == kFlightSpace) {
		printAt(*_statusBox, 0, 1, "status.h_fuel");
		printAt(*_statusBox, 0, 2, "status.x_y_z");
	} else {
		printAt(*_statusBox, 2, 1, "status.h_e");
		printAt(*_statusBox, 2, 2, "status.f_g");
	}
}

void TownsOverworld::drawStatus() {
	if (_flight == kFlightSpace)
		drawSpaceStatus();
	else
		drawStatusValues();
	drawPlayerImage();
	drawValues();
	drawPosition();
}

void TownsOverworld::drawStatusValues() {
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
}

void TownsOverworld::drawPlayerImage() {
	const int TILE_SIZE = Gfx::TownsTiles::kTileSize;
	const Data::TownsCharacter &c = player();
	byte image[Gfx::TownsTiles::kTilePixels] = {};

	_tiles.drawSprite(image, TILE_SIZE, c._sprite);
	// The part that the player can't move has other colors
	for (int i = 0; i < ARRAYSIZE(image); ++i) {
		const int paralyzed = i < ARRAYSIZE(image) / 2 ? c._armsParalyzed : c._legsParalyzed;
		if (paralyzed > 0 || c._sleeping > 0)
			image[i] &= 0xe;
	}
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
	_valueBox->applyFont();
	_valueBox->fillArea(0, ROW, 31, ROW);
	if (player().getCheatMode() == Data::TCHEAT_NONE)
		return;

	printAt(*_valueBox, 0, ROW, "status.x");
	printNumber(*_valueBox, player()._x, 2);
	print(*_valueBox, "status.y");
	printNumber(*_valueBox, player()._y, 2);
}

void TownsOverworld::drawMap() {
	// The stars in space are already in the view
	if (_dungeon.isActive())
		drawDungeon();
	else if (_flight != kFlightSpace)
		drawTiles();

	screen().setWritePage(1);
	screen().putPixelBlock(&_viewPixels[0], _viewPixels.size(), VIEW_X, VIEW_Y,
		kViewSize, kViewSize, 8);
	screen().setWritePage(0);
}

void TownsOverworld::drawTiles() {
	const int TILE_SIZE = Gfx::TownsTiles::kTileSize;
	const Data::TownsCharacter &c = player();

	for (int y = 0; y < kViewTiles; ++y) {
		for (int x = 0; x < kViewTiles; ++x) {
			const int mapX = Data::TownsMap::wrap(c._x - kViewCenter + x);
			const int mapY = Data::TownsMap::wrap(c._y - kViewCenter + y);
			byte *dest = &_viewPixels[(y * kViewSize + x) * TILE_SIZE];
			if (_map.isOutside(c._x - kViewCenter + x, c._y - kViewCenter + y)) {
				_tiles.drawTile(dest, kViewSize, Data::TTILE_GRASS);
				continue;
			}

			_tiles.drawTile(dest, kViewSize, isTimeGate(mapX, mapY) ?
				(int)Data::TTILE_TIME_GATE : _map.getTile(mapX, mapY));
			const int object = worlds().getObject(mapNumber(), mapX, mapY);
			if (object != Data::TOBJECT_NONE)
				_tiles.drawSprite(dest, kViewSize, object,
					worlds().isAnimated(mapNumber(), mapX, mapY));
		}
	}
	if (!_effects.empty())
		_tiles.drawSprite(&_viewPixels[(_effects[0]._y * kViewSize + _effects[0]._x) *
			TILE_SIZE], kViewSize, _effects[0]._sprite);
	_tiles.drawSprite(&_viewPixels[(kViewCenter * kViewSize + kViewCenter) * TILE_SIZE],
		kViewSize, playerSprite());
}

void TownsOverworld::redrawAll() {
	drawStatus();
	if (_dungeon.isActive())
		drawDungeonStatus();
	if (!isFieldCovered())
		drawMap();
	present();
}

void TownsOverworld::animate() {
	if (_flash != kFlashNone)
		showFlashFrame();
	if (_state == kStateOverview)
		drawOverview();
	if (isFieldCovered()) {
		present();
		return;
	}

	if (!_effects.empty())
		_effects.remove_at(0);
	_tiles.animate();
	if (++_frame % PLAYER_FRAMES == 0)
		_tiles.swapSprite(playerSprite());

	const Data::TownsCharacter &c = player();
	for (int y = -kViewCenter; y <= kViewCenter; ++y) {
		for (int x = -kViewCenter; x <= kViewCenter; ++x) {
			if (_map.isOutside(c._x + x, c._y + y) ||
					!worlds().isAnimated(mapNumber(), c._x + x, c._y + y))
				continue;
			const int object = worlds().getObject(mapNumber(), c._x + x, c._y + y);
			if (object != Data::TOBJECT_NONE && getRandomNumber(6) == 0)
				_tiles.swapSprite(object);
		}
	}

	drawMap();
	if (_state != kStateAsleep && _state != kStateMore &&
			_state != kStateCountdown && _state != kStateHyperdrive &&
			_state != kStateVictory)
		drawCursor(*_messageBox);
	present();
}

void TownsOverworld::startFlash(Flash flash) {
	_flash = flash;
	_flashFrame = 0;
	showFlashFrame();
}

void TownsOverworld::showFlashFrame() {
	byte palette[sizeof(Shared::FMTOWNS_DEFAULT_PALETTE)];
	Common::copy(Shared::FMTOWNS_DEFAULT_PALETTE,
		Shared::FMTOWNS_DEFAULT_PALETTE + ARRAYSIZE(palette), palette);

	const int frame = _flashFrame++;
	int frames;
	if (_flash == kFlashGate) {
		// The colors become white one after the other
		frames = GATE_FLASH_FRAMES;
		if (frame < frames - 1)
			Common::fill(palette + 3, palette + 3 * (frame + 2), 255);
	} else {
		frames = _flash == kFlashVictory ? VICTORY_FLASH_FRAMES : SPELL_FLASH_FRAMES;
		if (frame % 2 == 0) {
			for (const FlashColor &color : SPELL_COLORS)
				Common::copy(color._rgb, color._rgb + 3, palette + color._index * 3);
		}
	}

	screen().setPaletteForPage(1, palette, 0, 16);
	if (_flashFrame >= frames)
		_flash = kFlashNone;
}

void TownsOverworld::printText(const char *key) {
	_messageBox->applyFont();
	if (key)
		print(*_messageBox, key);
}

void TownsOverworld::message(const char *key) {
	printText(key);
	_messageBox->advanceLine();
}

void TownsOverworld::say(const char *key) {
	_messageBox->setFontColor(11);
	message(key);
	_messageBox->setFontColor(15);
}

void TownsOverworld::prompt() {
	_messageBox->setCursor(PROMPT_COLUMN, _messageBox->state().cursorRow);
}

void TownsOverworld::handleCommand(const KeypressMessage &msg) {
	if (_dungeon.isActive()) {
		handleDungeonCommand(msg);
		return;
	}

	_effects.clear();
	bool isMove = true;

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
	case Common::KEYCODE_a:
		attack();
		break;
	case Common::KEYCODE_f:
		fire();
		break;
	default:
		isMove = false;
		break;
	}

	if (!isMove) {
		switch (msg.keycode) {
		case Common::KEYCODE_b:
			board();
			break;
		case Common::KEYCODE_c:
			cast();
			break;
		case Common::KEYCODE_e:
			enter();
			if (_dungeon.isActive()) {
				// Its first turn begins at once
				beginTurn();
				return;
			}
			break;
		case Common::KEYCODE_g:
			get();
			break;
		case Common::KEYCODE_i:
			igniteTorch();
			break;
		case Common::KEYCODE_h:
			sound().playEffect(Shared::kEffectWhat);
			message("command.hyper_space");
			break;
		case Common::KEYCODE_j:
			jump();
			break;
		case Common::KEYCODE_k:
			sound().playEffect(Shared::kEffectWhat);
			sound().playEffect(Shared::kEffectFuzz);
			message("command.climb_nothere");
			break;
		case Common::KEYCODE_l:
			launch();
			break;
		case Common::KEYCODE_m:
			openSpellList();
			break;
		case Common::KEYCODE_n:
			negateTime();
			break;
		case Common::KEYCODE_o:
			printText("offer.offer_gold_whom_to");
			askDirection(kUseOffer);
			break;
		case Common::KEYCODE_q:
			saveAndQuit();
			break;
		case Common::KEYCODE_r:
			openReadyList(kStateReadyWeapon);
			break;
		case Common::KEYCODE_s:
			askSteal();
			break;
		case Common::KEYCODE_t:
			printText("transact.transact");
			askDirection(kUseTransact);
			break;
		case Common::KEYCODE_u:
			message("command.unlock");
			if (player()._keys > 0) {
				askDirection(kUseUnlock);
			} else {
				sound().playEffect(Shared::kEffectBump);
				message("command.no_key");
			}
			break;
		case Common::KEYCODE_v:
			viewMap();
			break;
		case Common::KEYCODE_w:
			openReadyList(kStateReadyArmour);
			break;
		case Common::KEYCODE_x:
			leaveVehicle();
			break;
		case Common::KEYCODE_y:
			openYell();
			break;
		case Common::KEYCODE_z:
			openZtats();
			break;
		case Common::KEYCODE_SLASH:
		case Common::KEYCODE_KP_DIVIDE:
			// Takes no time
			openValuePage((_valuePage + 1) % kPageCount);
			return;
		default:
			if (msg.ascii == 0)
				return;
			sound().playEffect(Shared::kEffectWhat);
			message("turn.what");
			break;
		}
	}

	_isMove = isMove;
	if (_state == kStateCommand)
		endTurn();
}

void TownsOverworld::move(int deltaX, int deltaY, const char *directionKey) {
	Data::TownsCharacter &c = player();

	message(directionKey);
	if (c._shape == Data::TVEHICLE_ROCKET) {
		message("move.exit_first");
	} else if (c._legsParalyzed > 0) {
		message("move.cant_move");
	} else {
		const int x = Data::TownsMap::wrap(c._x + deltaX);
		const int y = Data::TownsMap::wrap(c._y + deltaY);
		if (deltaX != 0)
			_facingEast = deltaX > 0;
		if (tryToEnter(x, y) || c.getCheatMode() == Data::TCHEAT_DUNGEON_MASTER) {
			c._x = x;
			c._y = y;
		}
	}
	_messageBox->advanceLine();
}

bool TownsOverworld::tryToEnter(int x, int y) {
	const Data::TownsCharacter &c = player();
	const Data::TownsMonster *monster = worlds().findMonster(mapNumber(), x, y);
	const int object = getObject(x, y);
	const int tile = object != Data::TOBJECT_NONE ? object : _map.getTerrain(x, y);
	bool isBlocked = false;

	if (c._shape == Data::TVEHICLE_FRIGATE) {
		isBlocked = monster || tile != Data::TTILE_WATER;
	} else if (monster) {
		// The ship of the pirates can be boarded
		isBlocked = monster->_type != Data::TMONSTER_PIRATES;
	} else {
		switch (tile) {
		case Data::TTILE_WATER:
		case Data::TTILE_MOUNTAIN:
		case Data::TTILE_DOOR:
		case Data::TTILE_WALL:
			isBlocked = true;
			break;
		case Data::TTILE_BUSH:
		case Data::TTILE_WOODS:
			isBlocked = c._shape == Data::TVEHICLE_PLANE;
			break;
		case Data::TTILE_FORCE_FIELD:
			sound().playEffect(Shared::kEffectHit);
			startFlash(kFlashSpell);
			if (c._items[Data::TITEM_RING] > 0) {
				message("move.ring_protects_from_field");
			} else {
				damagePlayer(FIELD_DAMAGE);
				message("move.field_causes_1000_damage");
			}
			break;
		case Data::TTILE_MARSH:
			damagePlayer(MARSH_DAMAGE);
			break;
		default:
			if (tile >= Data::TTILE_COUNTER && tile <= Data::TTILE_LETTER_Z) {
				sound().playEffect(Shared::kEffectFuzz);
				message("move.you_cant_go_that_way");
				return false;
			}
			break;
		}
	}
	if (!isBlocked)
		return true;

	sound().playEffect(Shared::kEffectBump);
	if (monster) {
		message(Data::TownsMonsters::getInfo(monster->_type)->_typeKey);
		message("move.blocks_person_spaced");
	} else {
		message(object != Data::TOBJECT_NONE ? getObjectKey(object) :
			Data::TownsWorld::getTileKey(tile));
		message("move.blocks_thing_spaced");
	}
	return false;
}

void TownsOverworld::askDirection(DirectionUse use) {
	_messageBox->advanceLine();
	printText("ask.direction");
	showInfo("ask.direction_help");
	_directionUse = use;
	_state = kStateDirection;
}

void TownsOverworld::handleDirection(const KeypressMessage &msg) {
	const char *directionKey = nullptr;
	int deltaX = 0;
	int deltaY = 0;

	switch (msg.keycode) {
	case Common::KEYCODE_LEFT:
	case Common::KEYCODE_KP4:
	case Common::KEYCODE_w:
		directionKey = "ask.west";
		deltaX = -1;
		break;
	case Common::KEYCODE_RIGHT:
	case Common::KEYCODE_KP6:
	case Common::KEYCODE_e:
		directionKey = "ask.east";
		deltaX = 1;
		break;
	case Common::KEYCODE_UP:
	case Common::KEYCODE_KP8:
	case Common::KEYCODE_n:
		directionKey = "ask.north";
		deltaY = -1;
		break;
	case Common::KEYCODE_DOWN:
	case Common::KEYCODE_KP2:
	case Common::KEYCODE_s:
		directionKey = "ask.south";
		deltaY = 1;
		break;
	case Common::KEYCODE_ESCAPE:
		break;
	default:
		if (msg.ascii != 0)
			sound().playEffect(Shared::kEffectWhat);
		return;
	}

	// The answer replaces the question
	const int row = _messageBox->state().cursorRow;
	clearInfo();
	_messageBox->applyFont();
	_messageBox->fillArea(0, row, _messageBox->state().maxColumns, row);
	_messageBox->setCursor(0, row);
	_state = kStateCommand;

	if (!directionKey) {
		message("move.pass");
	} else {
		message(directionKey);
		switch (_directionUse) {
		case kUseAttack:
			strike(deltaX, deltaY);
			break;
		case kUseFire:
			fireCannon(deltaX, deltaY);
			break;
		case kUseTransact:
			transact(deltaX, deltaY);
			break;
		case kUseOffer:
			offer(deltaX, deltaY);
			break;
		case kUseSteal:
			steal(deltaX, deltaY);
			break;
		case kUseUnlock:
			unlock(deltaX, deltaY);
			break;
		}
	}
	if (_state == kStateCommand)
		endTurn();
}

void TownsOverworld::board() {
	Data::TownsCharacter &c = player();
	if (c._shape != Data::TOWNS_ON_FOOT) {
		message("command.board");
		sound().playEffect(Shared::kEffectWhat);
		message("command.exit_first");
		return;
	}

	const int object = getObject(c._x, c._y);
	const Vehicle *vehicle = nullptr;
	for (const Vehicle &v : VEHICLES) {
		if (v._object == object)
			vehicle = &v;
	}
	if (!vehicle) {
		message("command.board");
		sound().playEffect(Shared::kEffectWhat);
		message("command.think_again");
		return;
	}

	message(vehicle->_boardKey);
	if (vehicle->_item >= 0 && c.getCheatMode() != Data::TCHEAT_DUNGEON_MASTER) {
		if (c._items[vehicle->_item] <= 0) {
			sound().playEffect(Shared::kEffectFuzz);
			message(vehicle->_refusedKey);
			return;
		}
		--c._items[vehicle->_item];
	}

	c._shape = vehicle->_shape;
	_facingEast = false;
	// The pirates stay on their ship
	if (object != Data::TOBJECT_PIRATES)
		worlds().setObject(mapNumber(), c._x, c._y, Data::TOBJECT_NONE);
}

void TownsOverworld::leaveVehicle() {
	Data::TownsCharacter &c = player();
	const int terrain = getObject(c._x, c._y) != Data::TOBJECT_NONE ?
		(int)Data::TTILE_BLANK : _map.getTerrain(c._x, c._y);
	const bool isLand = terrain == Data::TTILE_GRASS || terrain == Data::TTILE_FLOOR;
	int object = Data::TOBJECT_NONE;

	message("command.x_it");
	switch (c._shape) {
	case Data::TVEHICLE_FRIGATE:
		if (terrain == Data::TTILE_WATER)
			object = _facingEast ? Data::TOBJECT_FRIGATE_2 : Data::TOBJECT_FRIGATE_1;
		break;
	case Data::TVEHICLE_HORSE:
		if (isLand)
			object = _facingEast ? Data::TOBJECT_HORSE_2 : Data::TOBJECT_HORSE_1;
		break;
	case Data::TVEHICLE_PLANE:
		if (isLand)
			object = Data::TOBJECT_PLANE;
		break;
	case Data::TVEHICLE_ROCKET:
		if (isLand)
			object = Data::TOBJECT_ROCKET;
		break;
	default:
		sound().playEffect(Shared::kEffectWhat);
		message("command.xit_nothing");
		return;
	}

	if (object == Data::TOBJECT_NONE) {
		sound().playEffect(Shared::kEffectFuzz);
		message("command.cant_xit");
		return;
	}
	worlds().setObject(mapNumber(), c._x, c._y, object);
	_lastVehicle = c._shape;
	c._shape = Data::TOWNS_ON_FOOT;
}

void TownsOverworld::negateTime() {
	int &coins = player()._items[Data::TITEM_STRANGE_COIN];

	message("command.negate_time");
	if (coins < 1) {
		sound().playEffect(Shared::kEffectWhat);
		message("command.how_you_are_not_einstein");
		return;
	}
	message("command.you_rub_a_coin");
	sound().playEffect(Shared::kEffectCast);
	--coins;
	_timeStopped = STOPPED_TURNS;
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
	if (worlds().save(roster.currentSlot()) && roster.save())
		message("command.save_end");
	else
		message("disk.save_error");

	printText("command.exit_to_menu");
	askYesNo(&TownsOverworld::exitToTitle, nullptr);
}

void TownsOverworld::exitToTitle() {
	replaceView("TownsTitle");
}

void TownsOverworld::askYesNo(Action yesAction, Action noAction) {
	showInfo("ask.yes_or_no");
	_nextAction = yesAction;
	_noAction = noAction;
	_state = kStateYesNo;
}

void TownsOverworld::handleYesNoKey(const KeypressMessage &msg) {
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
	runAction(msg.keycode == Common::KEYCODE_y ? _nextAction : _noAction);
}

void TownsOverworld::waitForKey(Action nextAction) {
	showInfo("ask.more");
	_nextAction = nextAction;
	_state = kStateMore;
}

void TownsOverworld::askNumber(int maxDigits, Action nextAction) {
	_entry.clear();
	_maxDigits = maxDigits;
	_nextAction = nextAction;
	_state = kStateNumber;
}

void TownsOverworld::handleNumberKey(const KeypressMessage &msg) {
	bool isDone = false;

	switch (msg.keycode) {
	case Common::KEYCODE_ESCAPE:
		while (!_entry.empty())
			eraseCharacter(*_messageBox);
		isDone = true;
		break;
	case Common::KEYCODE_RETURN:
	case Common::KEYCODE_KP_ENTER:
		isDone = true;
		break;
	case Common::KEYCODE_BACKSPACE:
	case Common::KEYCODE_LEFT:
		if (_entry.empty())
			sound().playEffect(Shared::kEffectWhat);
		eraseCharacter(*_messageBox);
		break;
	default:
		if (!Common::isDigit(msg.ascii) || (_entry.empty() && msg.ascii == '0')) {
			if (msg.ascii != 0)
				sound().playEffect(Shared::kEffectWhat);
		} else if ((int)_entry.size() < _maxDigits) {
			typeCharacter(*_messageBox, (char)msg.ascii);
		}
		break;
	}
	if (!isDone)
		return;

	eraseCursor(*_messageBox);
	_number = atoi(_entry.c_str());
	_messageBox->advanceLine();
	runAction(_nextAction);
}

void TownsOverworld::runAction(Action action) {
	_state = kStateCommand;
	if (action)
		(this->*action)();
	if (_state == kStateCommand)
		endTurn();
}

void TownsOverworld::beginTurn() {
	if (player()._hits <= 0) {
		die();
		return;
	}

	passTurn();
	if (player()._sleeping > 0) {
		_state = kStateAsleep;
		_wakeTime = g_system->getMillis() + SLEEP_MILLIS;
	} else {
		_state = kStateCommand;
		prompt();
	}
}

void TownsOverworld::passTurn() {
	Data::TownsCharacter &c = player();
	// As in the original, the light only burns down while the time stands still
	if (_timeStopped > 0 && _light > 0)
		--_light;

	c._food = MAX(c._food - (_dungeon.isActive() ? FOOD_PER_DUNGEON_TURN : FOOD_PER_TURN), 0);
	if (c._food == 0) {
		damagePlayer(HUNGER_DAMAGE);
		message("turn.starving");
	}

	if (_dungeon.isActive())
		return;

	// The player only recovers inside
	if (--_healCounter < 0)
		_healCounter = kHealTurns;
	if (_healCounter == 0 && c._mapKind != Data::TMAP_WORLD && c._hits < c._maxHits)
		++c._hits;

	if (c._sleeping > 0 && --c._sleeping > 0) {
		_messageBox->setFontColor(14);
		_messageBox->applyFont();
		_messageBox->printMappedAscii("ZZZZZZZZ");
		_messageBox->setFontColor(15);
		_messageBox->advanceLine();
	}
	if (c._armsParalyzed > 0)
		--c._armsParalyzed;
	if (c._legsParalyzed > 0)
		--c._legsParalyzed;
}

void TownsOverworld::endTurn() {
	if (_flight != kFlightNone) {
		// Nothing else happens during a flight
		continueFlight();
		return;
	}

	if (_dungeon.isActive()) {
		if (_timeStopped > 0)
			--_timeStopped;
		else
			moveDungeonMonsters();
		if (_light == 0 && player()._hits > 0)
			message("dungeon.its_dark");
		beginTurn();
		return;
	}

	++player()._moves;
	if (_map.isEdge(player()._x, player()._y))
		leavePlace();
	updateTimeGate();

	// The player gets two moves in a vehicle for one of the monsters
	if (player()._shape == Data::TOWNS_ON_FOOT)
		_isHalfTurn = false;
	else if (_isMove)
		_isHalfTurn = !_isHalfTurn;

	if (_timeStopped > 0) {
		--_timeStopped;
	} else if (!_isHalfTurn) {
		moveMonsters();
		if (!_map.place())
			spawnMonster();
	}
	beginTurn();
}

void TownsOverworld::updateTimeGate() {
	Data::TownsCharacter &c = player();
	if (_map.place() || _map.world() >= Data::TownsWorld::kEras)
		return;

	if (isTimeGate(c._x, c._y)) {
		enterTimeGate();
	} else if (--c._gateTime < 1) {
		c._gateTime = Data::TownsWorld::kGateMoves;
		c._gatePhase = (c._gatePhase + 1) % Data::TownsWorld::kGatePhases;
		openTimeGate();
	}
}

void TownsOverworld::damagePlayer(int damage) {
	Data::TownsCharacter &c = player();
	sound().playEffect(Shared::kEffectHit);
	c._hits -= damage;
	if (c._hits < 0) {
		c._hits = 0;
		if (c.getCheatMode() == Data::TCHEAT_ZOMBIE)
			c.refill();
	}
}

void TownsOverworld::die() {
	const int PICTURE_POS = 64;
	Shared::TownsScreen &scr = screen();

	sound().stopTune();
	_effects.clear();
	startFlash(kFlashSpell);
	scr.setWritePage(1);
	scr.drawColoredRectangle(0, 0, scr.getLayerWidth(1) - 1, scr.getLayerHeight(1) - 1, 0);

	Graphics::Surface image;
	if (Shared::TIFFLoader::loadTIFFImage("GAI.TIF", &image) && image.format.isCLUT8())
		scr.putPixelBlock((const byte *)image.getPixels(), image.pitch * image.h,
			PICTURE_POS, PICTURE_POS, image.w, image.h, 8);
	image.free();
	scr.setWritePage(0);

	delete _deathBox;
	_deathBox = createBox(42, 335, 288, 32, 31, 4, 11, 14, 0);
	printAt(*_deathBox, 4, 2, "turn.thou_art_dead");
	showInfo("ask.more");
	_state = kStateDead;
}

void TownsOverworld::revive() {
	const int MIN_VALUE = 400;
	const int MIN_GOLD = 100;
	const int cheatMode = player().getCheatMode();
	Data::TownsRoster &roster = *g_engine->_townsRoster;
	Shared::TownsScreen &scr = screen();

	clearInfo();
	delete _deathBox;
	_deathBox = nullptr;
	closeDungeon();
	scr.setWritePage(1);
	scr.drawColoredRectangle(0, 0, scr.getLayerWidth(1) - 1, scr.getLayerHeight(1) - 1, 0);
	scr.setWritePage(0);
	scr.drawColoredRectangle(11, 48, 360, 397, 0);

	if (roster.load() != Data::TLOAD_OK || player().isEmpty() ||
			worlds().load(roster.currentSlot()) == Data::TLOAD_DAMAGED) {
		showDialog(_("Could not load the saved FM Towns game."));
		replaceView("TownsTitle");
		return;
	}

	Data::TownsCharacter &c = player();
	c._cheatMode = cheatMode;
	c._hits = MAX(c._hits, MIN_VALUE);
	if (c._food < MIN_VALUE)
		c._food = MIN_VALUE * Data::TOWNS_FOOD_UNIT;
	c._gold = MAX(c._gold / 2, MIN_GOLD);
	preparePlayer();
	if (!enterWorld(c._world)) {
		showDialog(_("Could not load the FM Towns map."));
		g_engine->quitGame();
		return;
	}
	drawLabels();
	message("turn.you_returned_to_sosaria");
	beginTurn();
}

void TownsOverworld::preparePlayer() {
	Data::TownsCharacter &c = player();
	c._sprite = c.getSprite();
	if (c._shape < Data::TVEHICLE_FRIGATE || c._shape > Data::TVEHICLE_ROCKET)
		c._shape = Data::TOWNS_ON_FOOT;
	// The game is only saved in the worlds, but the original could be changed
	if (c._mapKind != Data::TMAP_WORLD) {
		c._mapKind = Data::TMAP_WORLD;
		c._x = Data::TownsMap::wrap(c._worldX);
		c._y = Data::TownsMap::wrap(c._worldY);
	}

	_facingEast = false;
	_isMove = false;
	_isHalfTurn = false;
	_timeStopped = 0;
	_light = 0;
	_flight = kFlightNone;
	_effects.clear();
}

bool TownsOverworld::enterWorld(int world) {
	if (!loadWorld(world))
		return false;
	playWorldTune(world);
	return true;
}

bool TownsOverworld::loadWorld(int world) {
	if (!_tiles.loadMapTiles(Data::TownsWorld::getTileSet(world)))
		return false;
	_map.enterWorld(world);
	// The monsters recover while the player is away
	prepareMonsters();

	if (world == Data::TWORLD_1423_BC &&
			player().getCheatMode() == Data::TCHEAT_DUNGEON_MASTER) {
		for (const Data::TownsObject &object : CHEAT_VEHICLES)
			worlds().setObject(world, object._x, object._y, object._type);
	}
	return true;
}

void TownsOverworld::playWorldTune(int world) {
	sound().playTune(world < Data::TownsWorld::kEras ? kTuneEras : kTunePlanets);
}

bool TownsOverworld::returnToWorld() {
	Data::TownsCharacter &c = player();
	c._mapKind = Data::TMAP_WORLD;
	c._x = c._worldX;
	c._y = c._worldY;
	_effects.clear();
	if (enterWorld(c._world))
		return true;

	showDialog(_("Could not load the FM Towns map."));
	g_engine->quitGame();
	return false;
}

void TownsOverworld::prepareMonsters() {
	const int OTHER_TILE_CHANCE = 6;
	Data::TownsMonster *monsters = worlds().monsters(mapNumber());

	for (int i = 0; i < Data::TOWNS_MAX_PEOPLE; ++i) {
		Data::TownsMonster &monster = monsters[i];
		const Data::TownsMonsterInfo *info = Data::TownsMonsters::getInfo(monster._type);
		if (!info)
			continue;
		monster._hits = info->_hits;
		monster._tile = getRandomNumber(OTHER_TILE_CHANCE - 1) == 0 ?
			info->_tile2 : info->_tile;
		worlds().setObject(mapNumber(), monster._x, monster._y, monster._tile);
	}
}

void TownsOverworld::openTimeGate() {
	Data::TownsCharacter &c = player();
	if (c._world >= Data::TownsWorld::kEras)
		return;
	const Data::TownsPosition gate = Data::TownsWorld::getTimeGate(c._world, c._gatePhase);
	c._gateX = gate._x;
	c._gateY = gate._y;
}

bool TownsOverworld::isTimeGate(int x, int y) const {
	const Data::TownsCharacter &c = player();
	return x == c._gateX && y == c._gateY &&
		_map.getTile(x, y) == Data::TTILE_CLOSED_GATE;
}

void TownsOverworld::enterTimeGate() {
	Data::TownsCharacter &c = player();
	message("time_gate.you_entered_timedoor");
	sound().playEffect(Shared::kEffectCast);

	const Data::TownsPosition goal = Data::TownsWorld::getGateGoal(c._world, c._gatePhase);
	c._gatePhase = (c._gatePhase + 1) % Data::TownsWorld::kGatePhases;
	c._gateTime = Data::TownsWorld::kGateMoves;
	goTo(goal);
	startFlash(kFlashGate);
	message("time_gate.when_am_i");
}

int TownsOverworld::getObject(int x, int y) const {
	return isTimeGate(x, y) ? (int)Data::TTILE_TIME_GATE :
		worlds().getObject(mapNumber(), x, y);
}

void TownsOverworld::start() {
	if (!_map.load() || !_tiles.load() || !_dungeonView.load()) {
		showDialog(_("Could not load the FM Towns map."));
		g_engine->quitGame();
		return;
	}

	_viewPixels.resize(kViewSize * kViewSize);
	_frame = 0;
	_flash = kFlashNone;
	player().startCheatMode();
	preparePlayer();

	openScreen();
	screen().drawMainScreenFrame(0, 24, 640, 400, 13);
	_statusBox = new Shared::TextBox(screen(), *_rasterizer);
	_valueBox = new Shared::TextBox(screen(), *_rasterizer);
	_messageBox = new Shared::TextBox(screen(), *_rasterizer);
	Shared::setupStatusColumn(*_statusBox, *_valueBox, *_messageBox, screen());
	drawLabels();
	openValuePage(kPageAttributes);

	if (!enterWorld(player()._world)) {
		showDialog(_("Could not load the FM Towns map."));
		g_engine->quitGame();
		return;
	}
	beginTurn();
	redrawAll();
}

void TownsOverworld::freeResources() {
	delete _statusBox;
	delete _valueBox;
	delete _messageBox;
	delete _deathBox;
	delete _ztatsBox;
	delete _headingBox;
	delete _levelBox;
	_statusBox = nullptr;
	_valueBox = nullptr;
	_messageBox = nullptr;
	_deathBox = nullptr;
	_ztatsBox = nullptr;
	_headingBox = nullptr;
	_levelBox = nullptr;
	_dungeon.leave();
	_flight = kFlightNone;

	if (_state != kStateNone) {
		sound().clearPendingEffects();
		sound().stopTune();
	}
	_state = kStateNone;
	TownsView::freeResources();
}

TownsOverworld::TownsOverworld() : Shared::TownsView("TownsOverworld") {
}

TownsOverworld::~TownsOverworld() {
	TownsOverworld::freeResources();
}

bool TownsOverworld::goTo(const Data::TownsPosition &position) {
	if (_state == kStateNone || _state == kStateDead || _state == kStateVictory ||
			_state == kStateCountdown || _state == kStateOverview ||
			_state == kStateZtats || _flight != kFlightNone ||
			position._world < 0 || position._world >= Data::TOWNS_WORLD_COUNT ||
			position._x != Data::TownsMap::wrap(position._x) ||
			position._y != Data::TownsMap::wrap(position._y))
		return false;

	Data::TownsCharacter &c = player();
	if (_map.world() != position._world || _map.place() || _dungeon.isActive()) {
		closeDungeon();
		if (!enterWorld(position._world))
			return false;
		c._mapKind = Data::TMAP_WORLD;
		c._world = position._world;
		openTimeGate();
	}

	c._x = position._x;
	c._y = position._y;
	_effects.clear();
	redrawAll();
	return true;
}

Data::TownsPosition TownsOverworld::position() const {
	const Data::TownsCharacter &c = player();
	const Data::TownsPosition position = { c._world, c._x, c._y };
	return position;
}

bool TownsOverworld::msgKeypress(const KeypressMessage &msg) {
	switch (_state) {
	case kStateCommand:
		handleCommand(msg);
		break;
	case kStateYesNo:
		handleYesNoKey(msg);
		break;
	case kStateMore:
		if (msg.ascii != 0) {
			clearInfo();
			// Esc ends the long list of the dialogs
			if (msg.keycode == Common::KEYCODE_ESCAPE &&
					_nextAction == &TownsOverworld::showNextDialog)
				_nextAction = nullptr;
			runAction(_nextAction);
		}
		break;
	case kStateNumber:
		handleNumberKey(msg);
		break;
	case kStateDirection:
		handleDirection(msg);
		break;
	case kStateArticle:
		handleArticleKey(msg);
		break;
	case kStateReadyWeapon:
	case kStateReadyArmour:
		handleReadyKey(msg);
		break;
	case kStateReadySpell:
		handleSpellKey(msg);
		break;
	case kStateYell:
		handleYellKey(msg);
		break;
	case kStateOverview:
		handleOverviewKey(msg);
		break;
	case kStateZtats:
		handleZtatsKey(msg);
		break;
	case kStateFlying:
		if (_flight == kFlightSpace)
			handleSpaceCommand(msg);
		else
			handleFlightCommand(msg);
		break;
	case kStateCoordinate:
		handleCoordinateKey(msg);
		break;
	case kStateDead:
		if (msg.ascii != 0)
			revive();
		break;
	default:
		return true;
	}

	// The view may have been closed
	if (_state != kStateNone)
		redrawAll();
	return true;
}

bool TownsOverworld::tick() {
	const uint32 now = g_system->getMillis();
	if (_state == kStateAsleep && now >= _wakeTime) {
		_effects.clear();
		endTurn();
		redrawAll();
	}
	if (_state == kStateCountdown || _state == kStateFlying || _state == kStateHyperdrive)
		updateFlight(now);
	if (_state == kStateVictory && now >= _nextStepTime) {
		replaceView("TownsEnding");
		return true;
	}
	if (_state != kStateNone && now >= _nextFrameTime) {
		_nextFrameTime = now + FRAME_MILLIS;
		animate();
	}
	return TownsView::tick();
}

} // namespace Views
} // namespace Ultima2
} // namespace Ultima
