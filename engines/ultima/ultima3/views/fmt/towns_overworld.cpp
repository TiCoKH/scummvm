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
#include "common/util.h"
#include "ultima/shared/fmt/tiff_loader.h"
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

// The part of the screen that has the map, on both pages
static const int FIELD[] = { 11, 48, 360, 397 };
static const int FIELD_1[] = { 64, 96, 415, 447 };

static const int PROMPT_COLUMN = 2;
static const uint MAX_WORD_LENGTH = 10;

// Picture of the first member, the others are below
static const int PLAYER_PICTURE_X = 580;
static const int PLAYER_PICTURE_Y = 63;
static const int PLAYER_DISTANCE = 64;
static const int DEAD_SPRITE = 0x7f;
static const int ASHES_SPRITE = 0x80;
static const int LOW_HITS = 50;

static const int WHIRLPOOL_SPRITE = 0x79;
static const int SHIP_SPRITE = 0x9a;
static const int HORSE_SPRITE = 0x9e;

static const int FOOD_PER_TURN = 3;
static const int HUNGER_DAMAGE = 5;
static const int POISON_DAMAGE = 1;
static const int LAVA_DAMAGE = 500;
static const int FORCE_FIELD_DAMAGE = 1000;

static const int HIT_FLASH_FRAMES = 4;
static const int GATE_FLASH_FRAMES = 7;
static const int FADE_FLASH_FRAMES = 8;
static const int PLAYER_FLASH_FRAMES = 2;

struct FlashColor {
	byte _index;
	byte _rgb[3];
};

static const FlashColor HIT_COLORS[] = {
	{ 1, { 200, 150, 0 } }, { 2, { 0, 255, 0 } }, { 4, { 0, 200, 5 } },
	{ 5, { 0, 100, 0 } }, { 6, { 0, 255, 150 } }, { 7, { 255, 255, 255 } }
};

struct DirectionInfo {
	int _deltaX;
	int _deltaY;
	const char *_moveKey;
	const char *_answerKey;
};

static const DirectionInfo DIRECTIONS[] = {
	{ 0, -1, "move.north", "ask.north" },
	{ 1, 0, "move.east", "ask.east" },
	{ 0, 1, "move.south", "ask.south" },
	{ -1, 0, "move.west", "ask.west" }
};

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
	case Data::TPLACE_AMBROSIA:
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

bool TownsOverworld::isInTown() const {
	return _map.place() != Data::TPLACE_NONE &&
		Data::TownsWorld::getPlace(_map.place())._kind == Data::TMAP_TOWN;
}

int TownsOverworld::getObject(int x, int y) const {
	return world().getObject(_map, x, y);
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

void TownsOverworld::closePlayerBoxes() {
	for (Shared::TextBox *&box : _playerBoxes) {
		delete box;
		box = nullptr;
	}
}

void TownsOverworld::closeBoxes() {
	closePlayerBoxes();
	delete _messageBox;
	delete _windBox;
	delete _moonBox;
	delete _deathBox;
	delete _statusBox;
	_messageBox = nullptr;
	_windBox = nullptr;
	_moonBox = nullptr;
	_deathBox = nullptr;
	_statusBox = nullptr;
}

void TownsOverworld::drawPlayer(int index) {
	stopPlayerFlash(index);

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

void TownsOverworld::flashPlayer(int index) {
	if (_playerFlashes[index] == 0)
		_playerBoxes[index]->highlightArea(0, 0, 31, 2);
	_playerFlashes[index] = PLAYER_FLASH_FRAMES;
}

void TownsOverworld::stopPlayerFlash(int index) {
	if (_playerFlashes[index] != 0)
		_playerBoxes[index]->highlightArea(0, 0, 31, 2);
	_playerFlashes[index] = 0;
}

void TownsOverworld::updateSprite() {
	_facing = kNorth;
	if (party()._vehicle == Data::TMONSTER_SHIP)
		_sprite = SHIP_SPRITE;
	else if (party()._vehicle == Data::TMONSTER_HORSE)
		_sprite = HORSE_SPRITE;
	else
		_sprite = party().leader().getSprite();
}

void TownsOverworld::drawMap() {
	if (_battle.isActive()) {
		drawArena();
		return;
	}
	if (_isDark && _flash == kFlashNone) {
		Common::fill(_viewPixels.begin(), _viewPixels.end(), 0);
		showView();
		return;
	}
	if (_dungeon.isActive() || !_picture.empty()) {
		drawDungeon();
		return;
	}

	const int TILE_SIZE = Gfx::TownsTiles::kTileSize;
	const bool isWorld = isInWorld();
	int column;
	int row;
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
		if (getViewPosition(gate._x, gate._y, column, row) &&
				view[row * kViewTiles + column] != Data::TownsMap::kHiddenTile)
			_tiles.drawGate(&_viewPixels[(row * kViewSize + column) * TILE_SIZE], kViewSize,
				world()._moons.getGateSize());
	}
	if (world().hasWhirlpool() &&
			getViewPosition(world()._whirlpoolX, world()._whirlpoolY, column, row))
		drawSprite(view, column, row, WHIRLPOOL_SPRITE);
	for (const Data::TownsMonster &monster : world()._monsters) {
		if (monster._type != Data::TMONSTER_NONE &&
				getViewPosition(monster._x, monster._y, column, row))
			drawSprite(view, column, row, monster._tile);
	}
	if (!_effects.empty())
		drawSprite(view, _effects[0]._x, _effects[0]._y, _effects[0]._sprite);
	drawSprite(view, kViewCenter, kViewCenter, _sprite);
	showView();
}

void TownsOverworld::showView() {
	screen().setWritePage(1);
	screen().putPixelBlock(&_viewPixels[0], _viewPixels.size(), VIEW_X, VIEW_Y,
		kViewSize, kViewSize, 8);
	screen().setWritePage(0);
}

void TownsOverworld::drawSprite(const byte *view, int column, int row, int sprite) {
	if (view[row * kViewTiles + column] != Data::TownsMap::kHiddenTile)
		_tiles.drawSprite(&_viewPixels[(row * kViewSize + column) * Gfx::TownsTiles::kTileSize],
			kViewSize, sprite);
}

bool TownsOverworld::getViewPosition(int x, int y, int &column, int &row) const {
	column = x - _x + kViewCenter;
	row = y - _y + kViewCenter;
	if (isInWorld()) {
		column = Data::TownsMap::wrap(column);
		row = Data::TownsMap::wrap(row);
	}
	return column >= 0 && column < kViewTiles && row >= 0 && row < kViewTiles;
}

void TownsOverworld::clearField() {
	Shared::TownsScreen &scr = screen();
	scr.drawColoredRectangle(FIELD[0], FIELD[1], FIELD[2], FIELD[3], 0);
	scr.setWritePage(1);
	scr.drawColoredRectangle(FIELD_1[0], FIELD_1[1], FIELD_1[2], FIELD_1[3], 0);
	scr.setWritePage(0);
}

bool TownsOverworld::isFieldCovered() const {
	return _state == kStateDead || _state == kStateZtats || _state == kStateOverview;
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
	if (--_windFrames >= 0 || _dungeon.isActive())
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
	showWind();
}

void TownsOverworld::showWind() {
	_windBox->applyFont();
	_windBox->fillArea(0, 0, 19, 0);
	printAt(*_windBox, 0, 0, WIND_KEYS[_wind]);
}

void TownsOverworld::playPlaceTune() {
	sound().playTune(_dungeon.isActive() ? (int)kTuneDungeon : getTune(_map.place()));
}

void TownsOverworld::animate() {
	if (_flash != kFlashNone)
		showFlashFrame();
	if (_state == kStateDead) {
		present();
		return;
	}

	for (int i = 0; i < Data::TOWNS_PARTY_SIZE; ++i) {
		if (_playerFlashes[i] == 1)
			stopPlayerFlash(i);
		else if (_playerFlashes[i] > 1)
			--_playerFlashes[i];
	}
	if (!_effects.empty())
		_effects.remove_at(0);
	if (_state == kStateBattle && _effects.empty()) {
		continueBattle();
		if (_state == kStateDead) {
			present();
			return;
		}
	} else if (_state == kStateScene) {
		continueScene();
		// It may have gone on to the ending
		if (_state == kStateNone)
			return;
	}

	_tiles.animate();
	if (++_frame % PARTY_FRAMES == 0)
		_tiles.swapSprite(_sprite);
	if (_battle.isActive()) {
		_battle.animate();
		++_markFrame;
	} else if (!_dungeon.isActive()) {
		int column;
		int row;
		for (const Data::TownsMonster &monster : world()._monsters) {
			if (monster.isAnimated() && getViewPosition(monster._x, monster._y, column, row) &&
					getRandomNumber(6) == 0)
				_tiles.swapSprite(monster._tile);
		}
	}

	if (!isFieldCovered())
		drawMap();
	else if (_state == kStateOverview)
		drawOverviewParty();
	updateWind();
	if (_state != kStateBattle && _state != kStateScene && !isFieldCovered())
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
	int frames = HIT_FLASH_FRAMES;
	if (_flash == kFlashGate)
		frames = GATE_FLASH_FRAMES;
	else if (_flash == kFlashFade)
		frames = FADE_FLASH_FRAMES;

	if (_flash == kFlashFade) {
		// The map is gone when the colors come back
		if (frame < frames - 1) {
			for (byte &value : palette)
				value = (byte)(value * (frames - 2 - frame) / (frames - 1));
		}
	} else if (_flash == kFlashGate) {
		// The colors become white one after the other
		if (frame < frames - 1)
			Common::fill(palette + 3, palette + 3 * (frame + 2), 255);
	} else if (frame % 2 == 0) {
		for (const FlashColor &color : HIT_COLORS)
			Common::copy(color._rgb, color._rgb + 3, palette + color._index * 3);
	}

	screen().setPaletteForPage(1, palette, 0, 16);
	if (_flashFrame >= frames)
		_flash = kFlashNone;
}

void TownsOverworld::printText(const char *key) {
	_messageBox->applyFont();
	print(*_messageBox, key);
}

void TownsOverworld::message(const char *key) {
	printText(key);
	_messageBox->advanceLine();
}

void TownsOverworld::prompt() {
	_messageBox->setCursor(PROMPT_COLUMN, _messageBox->state().cursorRow);
}

void TownsOverworld::move(int direction) {
	const DirectionInfo &info = DIRECTIONS[direction];
	const int x = _x + info._deltaX;
	const int y = _y + info._deltaY;

	_isMove = true;
	message(info._moveKey);
	if (_map.isOutside(x, y)) {
		sound().playEffect(Shared::kEffectBump);
		return;
	}

	if (party()._vehicle != Data::TMONSTER_PARTY && direction != _facing) {
		_sprite = party()._vehicle == Data::TMONSTER_SHIP ? SHIP_SPRITE : HORSE_SPRITE;
		if (direction != kWest)
			_sprite += 2;
		_facing = direction;
	}

	// A ship can't go against the wind
	if (party()._vehicle == Data::TMONSTER_SHIP && _wind == direction + 1)
		return;

	if (tryToEnter(Data::TownsMap::wrap(x), Data::TownsMap::wrap(y))) {
		_x = Data::TownsMap::wrap(x);
		_y = Data::TownsMap::wrap(y);
	}
}

bool TownsOverworld::tryToEnter(int x, int y) {
	const int object = getObject(x, y);

	if (party()._vehicle == Data::TMONSTER_SHIP) {
		if (object == Data::TTILE_WATER || object == Data::TMONSTER_WHIRLPOOL)
			return true;
		tellObstacle(object);
		return false;
	}

	switch (object) {
	case Data::TMONSTER_WHIRLPOOL:
		message("move.whirlpool_blocks");
		return false;
	case Data::TMONSTER_CHEST:
	case Data::TMONSTER_HORSE:
	case Data::TMONSTER_SHIP:
		return true;
	case Data::TTILE_LAVA:
	case Data::TTILE_FORCE_FIELD:
		burnParty(object);
		return true;
	default:
		break;
	}
	if (object >= Data::TMONSTER_SERPENT) {
		tellObstacle(object);
		return false;
	}

	switch (_map.checkMove(x, y)) {
	case Data::TMOVE_OK:
		return true;
	case Data::TMOVE_BLOCKED:
		tellObstacle(object);
		return false;
	default:
		message("move.counter_blocks");
		_messageBox->advanceLine();
		return false;
	}
}

void TownsOverworld::tellObstacle(int object) {
	const bool isPerson = object == Data::TMONSTER_HORSE ||
		(object >= Data::TMONSTER_SERPENT && object != Data::TMONSTER_SUNK_SHIP);

	sound().playEffect(Shared::kEffectBump);
	message(Data::TownsWorld::getTileKey(object));
	if (party()._vehicle == Data::TMONSTER_SHIP)
		message(isPerson ? "move.blocks_person" : "move.blocks_thing");
	else
		message(isPerson ? "move.blocks_person_spaced" : "move.blocks_thing_spaced");
	_messageBox->advanceLine();
}

void TownsOverworld::burnParty(int tile) {
	const bool isLava = tile == Data::TTILE_LAVA;

	sound().playEffect(Shared::kEffectHit);
	startFlash(kFlashHit);
	for (int i = 0; i < Data::TOWNS_PARTY_SIZE; ++i) {
		Data::TownsCharacter &c = party().member(i);
		if (!c.isAlive() || c._marks[isLava ? Data::TMARK_FIRE : Data::TMARK_FORCE])
			continue;

		c.damage(isLava ? LAVA_DAMAGE : FORCE_FIELD_DAMAGE);
		sound().playEffect(Shared::kEffectHit);
		drawPlayer(i);
		flashPlayer(i);
		updateSprite();
		// A force field only hits the first one
		if (!isLava)
			break;
	}
}

void TownsOverworld::askDirection(AnswerAction action) {
	_messageBox->advanceLine();
	printText("ask.direction");
	showInfo("ask.direction_help");
	_answerAction = action;
	_state = kStateDirection;
	present();
}

void TownsOverworld::handleDirection(const KeypressMessage &msg) {
	int direction;

	switch (msg.keycode) {
	case Common::KEYCODE_UP:
	case Common::KEYCODE_KP8:
	case Common::KEYCODE_n:
		direction = kNorth;
		break;
	case Common::KEYCODE_RIGHT:
	case Common::KEYCODE_KP6:
	case Common::KEYCODE_e:
		direction = kEast;
		break;
	case Common::KEYCODE_DOWN:
	case Common::KEYCODE_KP2:
	case Common::KEYCODE_s:
		direction = kSouth;
		break;
	case Common::KEYCODE_LEFT:
	case Common::KEYCODE_KP4:
	case Common::KEYCODE_w:
		direction = kWest;
		break;
	case Common::KEYCODE_ESCAPE:
		direction = kDirectionCount;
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

	if (direction == kDirectionCount) {
		message("common.pass");
		finishTurn();
	} else {
		message(DIRECTIONS[direction]._answerKey);
		answer(direction);
	}
}

void TownsOverworld::askPlayer(AnswerAction action, bool canBeDead) {
	showInfo("ask.player_help");
	_answerAction = action;
	_canBeDead = canBeDead;
	_state = kStatePlayer;
}

void TownsOverworld::handlePlayer(const KeypressMessage &msg) {
	const int index = msg.ascii - '1';

	if (msg.keycode == Common::KEYCODE_ESCAPE) {
		clearInfo();
		answer(kNoAnswer);
	} else if (index >= 0 && index < Data::TOWNS_PARTY_SIZE) {
		const Data::TownsCharacter &c = party().member(index);
		if (!c.isAlive() && !_canBeDead) {
			showInfo(c._sex == Data::TSEX_FEMALE ? "ask.she_is_dead" : "ask.he_is_dead");
			present();
			return;
		}

		clearInfo();
		_messageBox->applyFont();
		_messageBox->printMappedAscii(c._name.c_str());
		message("combat.colon");
		answer(index);
	}
}

void TownsOverworld::askLetter(AnswerAction action, const Common::String &letters, int effect) {
	_answerAction = action;
	_letters = letters;
	_letterEffect = effect;
	_state = kStateLetter;
}

void TownsOverworld::handleLetter(const KeypressMessage &msg) {
	if (msg.keycode == Common::KEYCODE_ESCAPE) {
		clearInfo();
		answer(kNoAnswer);
		return;
	}
	if (msg.keycode == Common::KEYCODE_SPACE && _statusBox && _nextItem > 0) {
		showItems(_answerAction == &TownsOverworld::wearArmour);
		present();
		return;
	}

	const char letter = msg.ascii < 0x80 ? (char)toupper(msg.ascii) : '\0';
	const size_t position = letter ? _letters.findFirstOf(letter) : Common::String::npos;
	if (position != Common::String::npos) {
		clearInfo();
		answer((int)position);
	} else if (msg.ascii != 0) {
		sound().playEffect(_letterEffect);
	}
}

void TownsOverworld::askNumber(AnswerAction action, int digits) {
	_answerAction = action;
	_maxDigits = digits;
	_entry.clear();
	_state = kStateNumber;
}

void TownsOverworld::handleNumber(const KeypressMessage &msg) {
	const bool isLong = _maxDigits > 2;

	switch (msg.keycode) {
	case Common::KEYCODE_ESCAPE:
		while (!_entry.empty())
			eraseCharacter(*_messageBox);
		if (isLong)
			printText("ask.pass_number");
		break;
	case Common::KEYCODE_RETURN:
	case Common::KEYCODE_KP_ENTER:
		break;
	case Common::KEYCODE_BACKSPACE:
	case Common::KEYCODE_LEFT:
		if (_entry.empty())
			sound().playEffect(Shared::kEffectWhat);
		eraseCharacter(*_messageBox);
		return;
	default:
		if (!Common::isDigit(msg.ascii) || (isLong && _entry.empty() && msg.ascii == '0')) {
			if (msg.ascii != 0)
				sound().playEffect(Shared::kEffectWhat);
			return;
		}
		if ((int)_entry.size() < _maxDigits)
			typeCharacter(*_messageBox, (char)msg.ascii);
		// The second digit of a short number ends it
		if (isLong || (int)_entry.size() < _maxDigits)
			return;
		break;
	}

	eraseCursor(*_messageBox);
	_messageBox->advanceLine();
	answer(_entry.empty() ? kNoAnswer : atoi(_entry.c_str()));
}

void TownsOverworld::askWord(AnswerAction action) {
	_answerAction = action;
	_entry.clear();
	_state = kStateWord;
}

void TownsOverworld::handleWord(const KeypressMessage &msg) {
	switch (msg.keycode) {
	case Common::KEYCODE_ESCAPE:
		_entry.clear();
		break;
	case Common::KEYCODE_RETURN:
	case Common::KEYCODE_KP_ENTER:
		break;
	case Common::KEYCODE_BACKSPACE:
		eraseCharacter(*_messageBox);
		return;
	default:
		if (msg.ascii == ' ' || (msg.ascii < 0x80 && Common::isAlnum(msg.ascii))) {
			if (_entry.size() < MAX_WORD_LENGTH)
				typeCharacter(*_messageBox, (char)toupper(msg.ascii));
		} else if (msg.ascii != 0) {
			sound().playEffect(Shared::kEffectWhat);
		}
		return;
	}

	eraseCursor(*_messageBox);
	_messageBox->advanceLine();
	_entry.trim();
	answer(_entry.empty() ? kNoAnswer : (int)_entry.size());
}

void TownsOverworld::askYesNo(AnswerAction action) {
	showInfo("ask.yes_or_no");
	_answerAction = action;
	_state = kStateYesNo;
}

void TownsOverworld::handleYesNo(const KeypressMessage &msg) {
	int result;
	switch (msg.keycode) {
	case Common::KEYCODE_y:
		message("ask.yes");
		result = 1;
		break;
	case Common::KEYCODE_n:
		message("ask.no");
		result = 0;
		break;
	case Common::KEYCODE_ESCAPE:
		message("ask.pass");
		result = kNoAnswer;
		break;
	default:
		return;
	}

	clearInfo();
	answer(result);
}

void TownsOverworld::waitForKey(AnswerAction action) {
	showInfo("ask.more");
	_answerAction = action;
	_state = kStateMore;
}

void TownsOverworld::handleMore(const KeypressMessage &msg) {
	if (msg.ascii == 0 || _flash == kFlashFade)
		return;
	clearInfo();
	answer(0);
}

void TownsOverworld::answer(int answer) {
	_state = kStateCommand;
	(this->*_answerAction)(answer);
	if (_state == kStateCommand)
		finishTurn();
	else
		present();
}

void TownsOverworld::saveGame() {
	message("quit.command");
	if (!isInWorld()) {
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

void TownsOverworld::answerExit(const KeypressMessage &msg) {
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
	finishTurn();
}

void TownsOverworld::finishTurn() {
	if (_battle.isActive()) {
		_playerBoxes[_fighter]->drawBorder(_playerBoxes[_fighter]->state().borderColor);
		++party()._moves;
		if (_map.place() == Data::TPLACE_CASTLE_OF_EXODUS)
			_timeStopped = 0;
		_state = kStateBattle;
	} else {
		endTurn();
	}

	if (_state == kStateCommand)
		prompt();
	if (!isFieldCovered())
		drawMap();
	present();
}

void TownsOverworld::endTurn() {
	if (_dungeon.isActive()) {
		endDungeonTurn();
		return;
	}

	if (!_isInEvent) {
		++party()._moves;
		if (!isInWorld() && _map.place() != Data::TPLACE_AMBROSIA &&
				(_x == 0 || _x == Data::TOWNS_MAP_SIZE - 1 ||
				_y == 0 || _y == Data::TOWNS_MAP_SIZE - 1))
			leavePlace();
		passTime();

		if (isInWorld()) {
			enterMoonGate();
			world()._moons.passTurn();
			_map.setDawnVisible(world()._moons.isDawnVisible());
			drawMoons();
			enterMoonGate();
		}
		if (world().isWhirlpool(_x, _y)) {
			// The rest of the turn comes after that
			_isInEvent = true;
			enterWhirlpool();
			return;
		}
	}
	_isInEvent = false;

	if (_map.place() == Data::TPLACE_CASTLE_OF_EXODUS) {
		_timeStopped = 0;
		shootFromFloor();
	}
	world().passTurn();

	// With a vehicle the party makes two moves in the time of one
	if (party()._vehicle == Data::TMONSTER_PARTY)
		_isHalfTurn = false;
	else if (_isMove)
		_isHalfTurn = !_isHalfTurn;
	_isMove = false;

	if (_timeStopped > 0) {
		--_timeStopped;
	} else if (!_isHalfTurn) {
		moveMonsters();
		// They come after a combat, if one has started
		if (isInWorld() && !_battle.isActive())
			world().spawnMonsters(_map, _x, _y);
	}
	if (!party().leader().isAlive()) {
		die();
	} else if (isInWorld() && !_battle.isActive() && world().moveWhirlpool(_map, _x, _y)) {
		sound().playEffect(Shared::kEffectWhirl);
		message("whirlpool.ship_destroyed");
	}
}

void TownsOverworld::passTime() {
	if (!isInWorld() || _battle.isActive()) {
		if (--_eatCounter > 0)
			return;
		_eatCounter = kEatTurns;
	}
	if (--_healCounter < 0)
		_healCounter = kHealTurns - 1;

	for (int i = 0; i < Data::TOWNS_PARTY_SIZE; ++i) {
		Data::TownsCharacter &c = party().member(i);
		bool isHurt = false;
		if (!c.isAlive())
			continue;

		c.recoverMagic();
		c._food = MAX(c._food - FOOD_PER_TURN, 0);
		if (c._food == 0) {
			sound().playEffect(Shared::kEffectHit);
			message("turn.starving");
			c.damage(HUNGER_DAMAGE);
			isHurt = true;
		}
		if (c._status == Data::TSTATUS_POISONED) {
			c.damage(POISON_DAMAGE);
			message("turn.poisoned");
			isHurt = true;
		}
		if (_healCounter == 0 && c.isAlive() && c._hits < c._maxHits)
			++c._hits;

		if (_battle.isActive() && !c.isAlive())
			_battle.remove(i);
		drawPlayer(i);
		if (isHurt)
			flashPlayer(i);
	}
	if (party()._vehicle == Data::TMONSTER_PARTY)
		_sprite = party().leader().getSprite();
}

void TownsOverworld::enterMoonGate() {
	if (!world().isGate(_x, _y))
		return;

	const Data::TownsPosition goal =
		Data::TownsWorld::getGate(world()._moons.phase2());
	_x = goal._x;
	_y = goal._y;
	updateSprite();
	sound().playEffect(Shared::kEffectCast);
	startFlash(kFlashGate);
}

void TownsOverworld::die() {
	const int PICTURE_POS = 64;
	Shared::TownsScreen &scr = screen();

	sound().stopTune();
	_effects.clear();
	startFlash(kFlashHit);
	scr.setWritePage(1);
	scr.drawColoredRectangle(0, 0, scr.getLayerWidth(1) - 1, scr.getLayerHeight(1) - 1, 0);

	Graphics::Surface image;
	if (Shared::TIFFLoader::loadTIFFImage("GAI.TIF", &image) && image.format.isCLUT8())
		scr.putPixelBlock((const byte *)image.getPixels(), image.pitch * image.h,
			PICTURE_POS, PICTURE_POS, image.w, image.h, 8);
	image.free();
	scr.setWritePage(0);

	delete _deathBox;
	_deathBox = createBox(74, 335, 224, 32, 27, 4, 11, 14, 0);
	printAt(*_deathBox, 0, 0, "turn.all_dead");
	showInfo("common.press_space");
	_state = kStateDead;
}

void TownsOverworld::revive() {
	clearInfo();
	party().load();
	if (!party().isFormed()) {
		showDialog(_("Could not load the saved FM Towns game."));
		replaceView("TownsTitle");
		return;
	}

	closeBoxes();
	start();
	if (_state == kStateCommand) {
		message("turn.returned");
		prompt();
		present();
	}
}

bool TownsOverworld::changePlace(int place, int x, int y) {
	closeDungeon();
	const bool wasInWorld = isInWorld();

	if (place == Data::TPLACE_NONE) {
		if (!_map.enterWorld())
			return false;
		_map.setDawnVisible(world()._moons.isDawnVisible());
		world().leavePlace();
	} else {
		if (!_map.enterPlace(place))
			return false;
		// To come back there
		if (wasInWorld) {
			party()._x = _x;
			party()._y = _y;
		}
		world().enterPlace(place);
	}

	_x = x;
	_y = y;
	_cardCount = 0;
	_tiles.setRed(place == Data::TPLACE_AMBROSIA);
	_effects.clear();
	playPlaceTune();
	return true;
}

void TownsOverworld::start() {
	// The party was loaded by the title. A world can be made again.
	const bool hasWorld = world().load() == Data::TLOAD_OK || world().create();
	if (!hasWorld || !_tiles.load() || !_battle.load() || !_dungeonView.load()) {
		showDialog(_("Could not load the FM Towns map."));
		g_engine->quitGame();
		return;
	}

	_viewPixels.resize(kViewSize * kViewSize);
	_frame = 0;
	_windFrames = 0;
	_isMove = false;
	_isHalfTurn = true;
	_timeStopped = 0;
	_dungeon.leave();
	_light = 0;
	_isInEvent = false;
	_isDark = false;
	_picture.clear();
	Common::fill(_playerFlashes, _playerFlashes + ARRAYSIZE(_playerFlashes), 0);
	updateSprite();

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
	closeBoxes();
	_effects.clear();
	_steps.clear();
	_battle.clear();
	_flash = kFlashNone;

	if (_state != kStateNone) {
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
	if (!isWaiting() || x != Data::TownsMap::wrap(x) || y != Data::TownsMap::wrap(y))
		return false;

	if (place != Data::TPLACE_NONE) {
		if (place < 0 || place >= Data::TPLACE_COUNT)
			return false;
		const Data::TownsMapKind kind = Data::TownsWorld::getPlace(place)._kind;
		if (kind == Data::TMAP_DUNGEON) {
			// The party stands at the entrance meanwhile
			const Data::TownsPlace &info = Data::TownsWorld::getPlace(place);
			if (x >= Data::TownsDungeon::kSize || y >= Data::TownsDungeon::kSize ||
					!changePlace(Data::TPLACE_NONE, info._x, info._y) || !enterDungeon(place))
				return false;
			_dungeon.setPosition(x, y);
			finishTurn();
			return true;
		}
	}
	if (!changePlace(place, x, y))
		return false;

	drawMap();
	present();
	return true;
}

bool TownsOverworld::goToLevel(int level) {
	if (!isWaiting() || !_dungeon.isActive() || level < 1 || level > Data::TOWNS_DUNGEON_LEVELS)
		return false;

	_dungeon.changeLevel(level);
	drawDungeonStatus();
	drawMap();
	present();
	return true;
}

void TownsOverworld::setMoons(int phase1, int phase2) {
	if (!isWaiting() || _dungeon.isActive())
		return;

	world()._moons.set(phase1, phase2);
	_map.setDawnVisible(world()._moons.isDawnVisible());
	drawMoons();
	drawMap();
	present();
}

void TownsOverworld::setVehicle(int type) {
	if (!isWaiting())
		return;

	party()._vehicle = type;
	updateSprite();
	drawMap();
	present();
}

bool TownsOverworld::startFight(int spawn) {
	if (!isWaiting() || !isInWorld())
		return false;

	for (Data::TownsMonster &monster : world()._monsters) {
		if (monster._type != Data::TMONSTER_NONE)
			continue;

		const Data::TownsSpawn &info = Data::TownsMonsters::getSpawn(spawn);
		monster = Data::TownsMonster();
		monster._type = info._type;
		monster._tile = info._tile;
		monster._x = _x;
		monster._y = _y;
		return fight(monster, false);
	}
	return false;
}

void TownsOverworld::fillMagic() {
	const int MAX_MAGIC = 99;

	if (_state != kStateCommand)
		return;
	for (int i = 0; i < Data::TOWNS_PARTY_SIZE; ++i) {
		if (party().member(i).isAlive()) {
			party().member(i)._magic = MAX_MAGIC;
			drawPlayer(i);
		}
	}
	present();
}

bool TownsOverworld::msgKeypress(const Graphics::Views::KeypressMessage &msg) {
	switch (_state) {
	case kStateConfirmExit:
		answerExit(msg);
		return true;
	case kStateDirection:
		handleDirection(msg);
		return true;
	case kStatePlayer:
		handlePlayer(msg);
		return true;
	case kStateLetter:
		handleLetter(msg);
		return true;
	case kStateNumber:
		handleNumber(msg);
		return true;
	case kStateWord:
		handleWord(msg);
		return true;
	case kStateYesNo:
		handleYesNo(msg);
		return true;
	case kStateMore:
		handleMore(msg);
		return true;
	case kStateZtats:
		handleZtatsKey(msg);
		return true;
	case kStateOverview:
		closeOverview(msg);
		return true;
	case kStateDead:
		// Not at once with the key of the last turn
		if (_flash == kFlashNone)
			revive();
		return true;
	case kStateCommand:
		break;
	default:
		return true;
	}

	_effects.clear();
	if (_battle.isActive()) {
		handleBattleKey(msg);
		return true;
	}
	if (_dungeon.isActive() && handleDungeonKey(msg))
		return true;

	switch (msg.keycode) {
	case Common::KEYCODE_LEFT:
	case Common::KEYCODE_KP4:
		move(kWest);
		break;
	case Common::KEYCODE_RIGHT:
	case Common::KEYCODE_KP6:
		move(kEast);
		break;
	case Common::KEYCODE_UP:
	case Common::KEYCODE_KP8:
		move(kNorth);
		break;
	case Common::KEYCODE_DOWN:
	case Common::KEYCODE_KP2:
		move(kSouth);
		break;
	case Common::KEYCODE_RETURN:
	case Common::KEYCODE_KP_ENTER:
	case Common::KEYCODE_ESCAPE:
		_isMove = true;
		message("common.pass");
		break;
	case Common::KEYCODE_a:
		printText("attack.command");
		askDirection(&TownsOverworld::attack);
		break;
	case Common::KEYCODE_b:
		board();
		break;
	case Common::KEYCODE_c:
		printText("cast.command");
		askPlayer(&TownsOverworld::castBy, false);
		break;
	case Common::KEYCODE_e:
		enter();
		break;
	case Common::KEYCODE_f:
		fire();
		break;
	case Common::KEYCODE_g:
		message("chest.command");
		if (isInTown()) {
			sound().playEffect(Shared::kEffectWhat);
			message("chest.not_in_towne");
			break;
		}
		message("chest.question");
		askPlayer(&TownsOverworld::getChest, false);
		break;
	case Common::KEYCODE_h:
		printText("hand.command");
		askPlayer(&TownsOverworld::handFrom, false);
		break;
	case Common::KEYCODE_i:
		message("ignite.command");
		if (!_dungeon.isActive()) {
			message("ignite.not_here");
			break;
		}
		message("ignite.question");
		askPlayer(&TownsOverworld::igniteTorch, false);
		break;
	case Common::KEYCODE_j:
		message("join.command");
		printText("join.to_whom");
		askPlayer(&TownsOverworld::joinGold, false);
		break;
	case Common::KEYCODE_l:
		printText("look.command");
		askDirection(&TownsOverworld::look);
		break;
	case Common::KEYCODE_m:
		printText("modify.command");
		askPlayer(&TownsOverworld::modifyOrder, true);
		break;
	case Common::KEYCODE_n:
		message("negate.command");
		message("negate.question");
		askPlayer(&TownsOverworld::stopTime, false);
		break;
	case Common::KEYCODE_o:
		message("other.command");
		message("other.question");
		askPlayer(&TownsOverworld::askOtherCommand, false);
		break;
	case Common::KEYCODE_p:
		printText("peer.command");
		askPlayer(&TownsOverworld::peerAtGem, true);
		break;
	case Common::KEYCODE_q:
		saveGame();
		break;
	case Common::KEYCODE_r:
		message("ready.command");
		askPlayer(&TownsOverworld::chooseWeapon, false);
		break;
	case Common::KEYCODE_s:
		if (!isInTown()) {
			message("steal.command");
			sound().playEffect(Shared::kEffectWhat);
			message("steal.not_here");
			break;
		}
		printText("steal.question");
		askPlayer(&TownsOverworld::stealChest, true);
		break;
	case Common::KEYCODE_t:
		message("transact.question");
		askPlayer(&TownsOverworld::transactBy, false);
		break;
	case Common::KEYCODE_u:
		printText("unlock.command");
		askPlayer(&TownsOverworld::unlockBy, true);
		break;
	case Common::KEYCODE_v:
		changeVolume();
		break;
	case Common::KEYCODE_w:
		message("wear.command");
		askPlayer(&TownsOverworld::chooseArmour, false);
		break;
	case Common::KEYCODE_x:
		leaveVehicle();
		break;
	case Common::KEYCODE_y:
		message("yell.command");
		askPlayer(&TownsOverworld::yellBy, false);
		break;
	case Common::KEYCODE_z:
		printText("ztats.question");
		askPlayer(&TownsOverworld::openZtats, true);
		break;
	default:
		if (msg.ascii == 0)
			return true;
		sound().playEffect(Shared::kEffectWhat);
		message("turn.what");
		break;
	}

	// Some commands ask for something first
	if (_state == kStateCommand)
		finishTurn();
	else
		present();
	return true;
}

bool TownsOverworld::tick() {
	const uint32 now = g_system->getMillis();
	if (_state != kStateNone && now >= _nextFrameTime) {
		_nextFrameTime = now + FRAME_MILLIS;
		animate();
	}
	return TownsGameView::tick();
}

} // namespace Views
} // namespace Ultima3
} // namespace Ultima
