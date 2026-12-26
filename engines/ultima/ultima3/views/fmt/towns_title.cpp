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

#include "ultima/ultima3/views/fmt/towns_title.h"

#include "common/system.h"
#include "ultima/shared/fmt/tiff_loader.h"
#include "ultima/shared/fmt/towns_screen.h"
#include "ultima/ultima3/data/towns_party.h"
#include "ultima/ultima3/towns_music.h"
#include "ultima/ultima3/ultima3.h"

namespace Ultima {
namespace Ultima3 {
namespace Views {

// The original waits with busy loops, so these are estimates. It polls the
// keyboard 10000 times for the text, and doesn't wait between dissolve steps.
static const uint32 TEXT_MILLIS = 15000;
static const uint32 DISSOLVE_MILLIS = 15;
static const uint32 DELAY_MILLIS = 10;
static const uint32 CHOSEN_MILLIS = 200;

// Pictures are drawn on page 1, whose visible part starts at (54,49)
static const int PICTURE_X = 54;
static const int PICTURE_Y = 75;
static const int PICTURE_WIDTH = 640;
static const int PICTURE_HEIGHT = 400;
static const int NEW_PICTURE_HEIGHT = 209;
static const int NAME_WIDTH = 480;
static const int NAME_HEIGHT = 144;
static const int DRAGON_WIDTH = 120;
static const int DRAGON_END_WIDTH = 160;
static const int DRAGON_HEIGHT = 80;
static const int DRAGON_Y = 300;
static const int DRAGON_FRAMES = 4;
static const int MAN_WIDTH = 80;
static const int MAN_HEIGHT = 32;
static const int MAN_Y = 348;
static const int MAN_FRAMES = 4;

// The dissolve copies 16 pixels of a row at a time, out of each 64x64 block.
// It has two passes, one for each half of the picture.
static const int DISSOLVE_BLOCK = 64;
static const int DISSOLVE_COLUMNS = 4;
static const int DISSOLVE_WIDTH = 16;
static const int DISSOLVE_PASS_STEPS = 8 * 8 * DISSOLVE_COLUMNS;
static const int DISSOLVE_PASS_HEIGHT = 104;

static const byte DISSOLVE_X[DISSOLVE_COLUMNS] = { 32, 16, 0, 48 };

static const byte DISSOLVE_ORDER[8][8] = {
	{ 6, 1, 7, 4, 5, 3, 0, 2 },
	{ 6, 5, 2, 0, 3, 7, 1, 4 },
	{ 0, 5, 3, 4, 2, 6, 1, 7 },
	{ 6, 0, 1, 2, 5, 3, 7, 4 },
	{ 1, 6, 2, 4, 3, 5, 0, 7 },
	{ 7, 1, 6, 2, 5, 3, 4, 0 },
	{ 4, 1, 7, 3, 0, 2, 5, 6 },
	{ 2, 0, 3, 5, 1, 7, 4, 6 }
};

static const byte DRAGON_ORDER[] = { 0, 1, 2, 1, 0, 1, 2, 3, 0, 1, 2, 1 };

struct DragonStep {
	int16 _manX;
	int16 _dragonX;
};

static const DragonStep DRAGON_PATH[] = {
	{ 200, 352 }, { 206, 352 }, { 212, 352 }, { 218, 349 }, { 224, 349 }, { 230, 349 },
	{ 236, 352 }, { 242, 352 }, { 248, 350 }, { 254, 350 }, { 257, 347 }, { 260, 347 },
	{ 256, 343 }, { 254, 341 }, { 256, 338 }, { 259, 334 }, { 256, 330 }, { 256, 330 },
	{ 256, 326 }, { 255, 328 }, { 255, 330 }, { 257, 334 }, { 257, 332 }, { 260, 328 },
	{ 255, 326 }, { 250, 322 }, { 245, 318 }, { 240, 314 }, { 235, 310 }, { 230, 306 },
	{ 225, 302 }, { 220, 302 }, { 222, 304 }, { 220, 306 }, { 224, 310 }, { 228, 314 },
	{ 232, 318 }, { 236, 322 }, { 240, 326 }, { 244, 330 }, { 255, 326 }, { 250, 322 },
	{ 245, 318 }, { 240, 314 }, { 235, 310 }, { 230, 306 }, { 225, 302 }, { 220, 302 },
	{ 222, 304 }, { 220, 306 }, { 224, 310 }, { 228, 314 }, { 232, 317 }, { 236, 322 },
	{ 240, 326 }, { 244, 330 }, { 243, 335 }, { 248, 340 }, { 250, 345 }, { 255, 350 },
	{ 260, 345 }, { 255, 340 }, { 252, 335 }, { 253, 333 }
};

// The color of the name while it flashes
struct FlashStep {
	bool _isBright;
	byte _delay;
};

static const FlashStep FLASH_STEPS[] = {
	{ false, 5 }, { true, 10 }, { false, 10 }, { true, 3 }
};
static const int FLASH_COUNT = 3;

static const char *const MENU_KEYS[] = {
	"option.return_item", "option.organize_item", "option.journey_item"
};

static const char *const MENU_CHOSEN_KEYS[] = {
	"option.return", "option.organize", "option.journey"
};

void TownsTitle::showText() {
	Shared::TownsScreen &scr = screen();
	scr.setLegacyDisplayPage(0);
	scr.setWritePage(1);
	scr.drawColoredRectangle(0, 0, scr.getLayerWidth(1) - 1, scr.getLayerHeight(1) - 1, 0);

	delete _titleBox;
	_titleBox = createBox(92, 131, 566, 230, 69, 12, 15, 11, 10);
	_titleBox->setFontColor(13);
	printAt(*_titleBox, 23, 1, "title.line");
	printAt(*_titleBox, 23, 3, "title.line");
	_titleBox->setFontColor(15);
	printAt(*_titleBox, 24, 2, "title.name");
	printAt(*_titleBox, 3, 5, "title.copyright");
	printAt(*_titleBox, 8, 6, "title.trademark");
	printAt(*_titleBox, 6, 7, "title.trademark2");
	printAt(*_titleBox, 14, 9, "title.presented");
	printAt(*_titleBox, 8, 11, "title.motto1");
	printAt(*_titleBox, 8, 12, "title.motto2");

	scr.setLegacyDisplayPage(2);
	scr.setWritePage(0);
	enterState(kStateText, TEXT_MILLIS);
}

void TownsTitle::loadPicture(const char *name, Common::Array<byte> &pixels, int size) {
	// A missing picture stays black
	pixels.clear();
	pixels.resize(size);
	Shared::TIFFLoader::loadTiles(name, pixels.data(), size);
}

void TownsTitle::startPictures() {
	loadPicture("DEMO3_1.TIF", _picture, PICTURE_WIDTH * PICTURE_HEIGHT);
	loadPicture("DEMO3_2.TIF", _newPicture, PICTURE_WIDTH * NEW_PICTURE_HEIGHT);
	loadPicture("DEMO3_3.TIF", _name, NAME_WIDTH * NAME_HEIGHT);
	loadPicture("SDRAGON.TIF", _dragon, DRAGON_WIDTH * DRAGON_HEIGHT * DRAGON_FRAMES);
	loadPicture("SDRAGON2.TIF", _dragonEnd, DRAGON_END_WIDTH * DRAGON_HEIGHT);
	loadPicture("HITO.TIF", _man, MAN_WIDTH * MAN_HEIGHT * MAN_FRAMES);

	Shared::TownsScreen &scr = screen();
	setFlashColor(false);
	scr.setWritePage(1);
	scr.drawColoredRectangle(0, 0, scr.getLayerWidth(1) - 1, scr.getLayerHeight(1) - 1, 0);
	scr.setWritePage(0);
	drawImage(_picture.data(), PICTURE_X, PICTURE_Y, PICTURE_WIDTH, PICTURE_HEIGHT);
	present();

	sound().playCdTrack(kCdTrackTitle);
	enterState(kStateDissolve, DISSOLVE_MILLIS);
}

void TownsTitle::drawImage(const byte *pixels, int x, int y, int width, int height) {
	screen().setWritePage(1);
	screen().putPixelBlock(pixels, width * height, x, y, width, height, 8);
	screen().setWritePage(0);
}

void TownsTitle::setFlashColor(bool isBright) {
	static const byte DARK[] = { 25, 100, 0 };
	static const byte BRIGHT[] = { 255, 255, 0 };
	screen().setPaletteForPage(1, isBright ? BRIGHT : DARK, 6, 1);
}

void TownsTitle::enterState(State state, uint32 delay) {
	_state = state;
	_step = 0;
	_nextTime = g_system->getMillis() + delay;
}

uint32 TownsTitle::showNextStep() {
	switch (_state) {
	case kStateDissolve:
		dissolve();
		if (++_step == 2 * DISSOLVE_PASS_STEPS) {
			_state = kStateDragon;
			_step = 0;
		}
		return DISSOLVE_MILLIS;

	case kStateDragon:
		drawDragon();
		if (++_step < ARRAYSIZE(DRAGON_PATH))
			return 10 * DELAY_MILLIS;
		_state = kStateFlash;
		_step = 0;
		return 17 * DELAY_MILLIS;

	case kStateFlash: {
		if (_step == 0)
			drawImage(_name.data(), 149, 235, NAME_WIDTH, NAME_HEIGHT);
		if (_step < FLASH_COUNT * ARRAYSIZE(FLASH_STEPS)) {
			const FlashStep &flash = FLASH_STEPS[_step++ % ARRAYSIZE(FLASH_STEPS)];
			setFlashColor(flash._isBright);
			return flash._delay * DELAY_MILLIS;
		}

		screen().setWritePage(1);
		screen().drawColoredRectangle(291, DRAGON_Y, 491, 379, 0);
		drawImage(_dragonEnd.data(), 307, DRAGON_Y, DRAGON_END_WIDTH, DRAGON_HEIGHT);
		_state = kStateEnd;
		return 50 * DELAY_MILLIS;
	}

	default:
		return 0;
	}
}

void TownsTitle::dissolve() {
	const int step = _step % DISSOLVE_PASS_STEPS;
	const int bottom = (_step / DISSOLVE_PASS_STEPS + 1) * DISSOLVE_PASS_HEIGHT;
	const int column = step % DISSOLVE_COLUMNS;
	const int band = step / DISSOLVE_COLUMNS % 8;
	const int line = step / DISSOLVE_COLUMNS / 8;

	int y = DISSOLVE_ORDER[column][band] * 8 + DISSOLVE_ORDER[band][line];
	for (; y < bottom; y += DISSOLVE_BLOCK) {
		// Like the original, it leaves out the first row of each half
		if (y <= bottom - DISSOLVE_PASS_HEIGHT)
			continue;
		for (int x = DISSOLVE_X[column]; x < PICTURE_WIDTH; x += DISSOLVE_BLOCK) {
			const int offset = y * PICTURE_WIDTH + x;
			memcpy(&_picture[offset], &_newPicture[offset], DISSOLVE_WIDTH);
		}
	}
	drawImage(_picture.data(), PICTURE_X, PICTURE_Y, PICTURE_WIDTH, NEW_PICTURE_HEIGHT);
}

void TownsTitle::drawDragon() {
	const DragonStep &pos = DRAGON_PATH[_step];
	// The animation starts with the fourth picture
	const int dragonFrame = DRAGON_ORDER[(_step + 3) % ARRAYSIZE(DRAGON_ORDER)];
	const int manFrame = _step % MAN_FRAMES;

	screen().setWritePage(1);
	screen().drawColoredRectangle(374, DRAGON_Y, 406, 379, 0);
	drawImage(&_dragon[dragonFrame * DRAGON_WIDTH * DRAGON_HEIGHT],
		PICTURE_X + pos._dragonX, DRAGON_Y, DRAGON_WIDTH, DRAGON_HEIGHT);
	drawImage(&_man[manFrame * MAN_WIDTH * MAN_HEIGHT],
		PICTURE_X + pos._manX, MAN_Y, MAN_WIDTH, MAN_HEIGHT);
}

void TownsTitle::openMenu() {
	clearInfo();
	delete _menuBox;
	_menuBox = createBox(157, 346, 326, 70, 39, 3, 11, 15, 13);
	printAt(*_menuBox, 4, 0, "title.option");
	for (int i = 0; i < ARRAYSIZE(MENU_KEYS); ++i)
		printAt(*_menuBox, 2, 1 + i, MENU_KEYS[i]);

	_state = kStateMenu;
	openList(*_menuBox, 2, 1, 36, "ROJ");
	present();
}

void TownsTitle::chooseMenuItem() {
	printAt(*_menuBox, 18, 0, MENU_CHOSEN_KEYS[_selection]);
	present();
	enterState(kStateChosen, CHOSEN_MILLIS);
}

void TownsTitle::runMenuItem() {
	_menuBox->hide(0);
	present();
	_state = kStateNone;

	switch (_selection) {
	case kMenuReturn:
		g_engine->quitGame();
		break;
	case kMenuOrganize:
		replaceView("TownsRegister");
		break;
	default:
		startJourney();
		break;
	}
}

void TownsTitle::startJourney() {
	if (!Data::TownsParty::hasFiles()) {
		refuse("title.no_roster");
		return;
	}

	g_engine->_townsParty->load();
	if (g_engine->_townsParty->isFormed())
		replaceView("TownsOverworld");
	else
		refuse("form.form_first");
}

void TownsTitle::refuse(const char *key) {
	sound().playEffect(Shared::kEffectFuzz);
	showInfo(key);
	_state = kStateMessage;
	present();
}

void TownsTitle::start() {
	openScreen();
	showText();
	present();
}

void TownsTitle::freeResources() {
	delete _titleBox;
	delete _menuBox;
	_titleBox = nullptr;
	_menuBox = nullptr;
	_picture.clear();
	_newPicture.clear();
	_dragon.clear();
	_dragonEnd.clear();
	_man.clear();
	_name.clear();

	_state = kStateNone;
	TownsGameView::freeResources();
}

TownsTitle::TownsTitle() : TownsGameView("TownsTitle") {
}

TownsTitle::~TownsTitle() {
	TownsTitle::freeResources();
}

bool TownsTitle::msgKeypress(const Graphics::Views::KeypressMessage &msg) {
	int item;

	switch (_state) {
	case kStateText:
		sound().playCdTrack(kCdTrackTitle);
		openMenu();
		break;

	case kStateDissolve:
	case kStateDragon:
	case kStateFlash:
	case kStateEnd:
	case kStateMessage:
		openMenu();
		break;

	case kStateMenu:
		item = handleListKey(msg);
		if (item != kListNone) {
			_selection = item == kListCanceled ? (int)kMenuReturn : item;
			chooseMenuItem();
		}
		break;

	default:
		break;
	}
	return true;
}

bool TownsTitle::tick() {
	const uint32 time = g_system->getMillis();

	switch (_state) {
	case kStateText:
		if (time >= _nextTime)
			startPictures();
		break;

	case kStateDissolve:
	case kStateDragon:
	case kStateFlash:
		if (time >= _nextTime) {
			// The dissolve has several steps per frame
			do {
				_nextTime += showNextStep();
			} while (_state == kStateDissolve && time >= _nextTime);
			present();
		}
		break;

	case kStateEnd:
		if (time >= _nextTime)
			openMenu();
		break;

	case kStateChosen:
		if (time >= _nextTime)
			runMenuItem();
		break;

	default:
		break;
	}
	return TownsGameView::tick();
}

} // namespace Views
} // namespace Ultima3
} // namespace Ultima
