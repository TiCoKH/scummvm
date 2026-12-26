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

#include "ultima/ultima2/views/fmt/towns_title.h"

#include "common/system.h"
#include "ultima/shared/fmt/tiff_loader.h"
#include "ultima/shared/fmt/towns_screen.h"
#include "ultima/ultima2/data/towns_roster.h"
#include "ultima/ultima2/data/towns_world_state.h"
#include "ultima/ultima2/towns_music.h"
#include "ultima/ultima2/ultima2.h"

namespace Ultima {
namespace Ultima2 {
namespace Views {

// The original waits with busy loops, so these are estimates. It polls the
// keyboard 10000 times for the text and 1000 times for a picture.
static const uint32 TEXT_MILLIS = 15000;
static const uint32 PICTURE_MILLIS = 1500;
static const uint32 CHOSEN_MILLIS = 200;

static const int PROMPT_COLUMN = 26;
static const int PROMPT_ROW = 9;
static const int LAST_COLUMN = 75;
static const int NAME_COLUMN = 28;
static const int NAME_ROW = 4;

static const char *const ANIMATION_FILES[] = {
	"U2TITLE2.TIF", "U2TITLE3.TIF", "U2TITLE4.TIF"
};

static const char *const MENU_KEYS[] = {
	"option.return_item", "option.generate_item", "option.journey_item"
};

static const char *const MENU_CHOSEN_KEYS[] = {
	"option.return", "option.generate", "option.journey"
};

void TownsTitle::clearBackPage() {
	Shared::TownsScreen &scr = screen();
	scr.setWritePage(1);
	scr.drawColoredRectangle(0, 0, scr.getLayerWidth(1) - 1, scr.getLayerHeight(1) - 1, 0);
}

void TownsTitle::showText() {
	_pictureShown = false;
	Shared::TownsScreen &scr = screen();
	scr.setLegacyDisplayPage(0);
	clearBackPage();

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
	printAt(*_titleBox, 13, 9, "title.presented");
	printAt(*_titleBox, 6, 11, "title.motto1");
	printAt(*_titleBox, 6, 12, "title.motto2");

	scr.setLegacyDisplayPage(2);
	scr.setWritePage(0);
	showInfo("title.mode_english");

	_state = kStateText;
	_nextTime = g_system->getMillis() + TEXT_MILLIS;
}

void TownsTitle::showPicture() {
	clearInfo();
	drawPicture();

	for (uint i = 0; i < ARRAYSIZE(ANIMATION_FILES); ++i)
		Shared::TIFFLoader::loadTIFFImage(ANIMATION_FILES[i], &_animation[i]);

	sound().playCdTrack(kCdTrackTitle);
	_state = kStatePicture;
	_pictureShown = true;
	_pictureFrame = 0;
	drawAnimation();
}

void TownsTitle::drawPicture() {
	clearBackPage();

	Graphics::Surface image;
	if (Shared::TIFFLoader::loadTIFFImage("U2TITLE1.TIF", &image))
		drawImage(image, 54, 75);
	image.free();
	screen().setWritePage(0);
}

void TownsTitle::drawImage(const Graphics::Surface &image, int x, int y) {
	if (image.getPixels() && image.format.isCLUT8())
		screen().putPixelBlock((const byte *)image.getPixels(),
			image.pitch * image.h, x, y, image.w, image.h, 8);
}

void TownsTitle::drawAnimation() {
	screen().setWritePage(1);
	drawImage(_animation[_pictureFrame], 244, 245);
	screen().setWritePage(0);
	present();

	_pictureFrame = (_pictureFrame + 1) % ARRAYSIZE(ANIMATION_FILES);
	_nextTime = g_system->getMillis() + PICTURE_MILLIS;
}

void TownsTitle::openMenu() {
	clearInfo();
	delete _menuBox;
	_menuBox = createBox(157, 346, 326, 70, 39, 3, 11, 15, 13);
	printAt(*_menuBox, 4, 0, "title.option");
	for (int i = 0; i < ARRAYSIZE(MENU_KEYS); ++i)
		printAt(*_menuBox, 2, 1 + i, MENU_KEYS[i]);

	_state = kStateMenu;
	openList(*_menuBox, 2, 1, 36, "RGJ");
	present();
}

void TownsTitle::chooseMenuItem() {
	printAt(*_menuBox, 18, 0, MENU_CHOSEN_KEYS[_selection]);
	present();

	_state = kStateChosen;
	_nextTime = g_system->getMillis() + CHOSEN_MILLIS;
}

void TownsTitle::runMenuItem() {
	_menuBox->hide(0);
	present();

	switch (_selection) {
	case kMenuReturn:
		_state = kStateNone;
		g_engine->quitGame();
		break;
	case kMenuGenerate:
		replaceView("TownsRoster");
		break;
	default:
		startJourney();
		break;
	}
}

void TownsTitle::showMessage(const char *key) {
	showInfo(key);
	_state = kStateMessage;
	present();
}

void TownsTitle::startJourney() {
	switch (g_engine->_townsRoster->load()) {
	case Data::TLOAD_OK:
		if (g_engine->_townsRoster->isEmpty())
			showMessage("title.no_character");
		else
			openSelection();
		break;
	case Data::TLOAD_MISSING:
		sound().playEffect(Shared::kEffectFuzz);
		showMessage("title.no_roster");
		break;
	default:
		showMessage("title.cant_load_roster");
		break;
	}
}

void TownsTitle::openSelection() {
	delete _selectBox;
	_selectBox = createBox(8, 184, 624, 192, 77, 23, 11, 15, 13);
	printAt(*_selectBox, 22, 1, "create.select_player");
	for (int i = 0; i < Data::TOWNS_ROSTER_SIZE; ++i) {
		_selectBox->setCursor(22, NAME_ROW + i);
		printNumber(*_selectBox, i + 1, 2);
		_selectBox->printMappedAscii(":");
	}
	listPlayers();
}

void TownsTitle::listPlayers() {
	for (int i = 0; i < Data::TOWNS_ROSTER_SIZE; ++i)
		printName(*_selectBox, NAME_COLUMN, NAME_ROW + i, (*g_engine->_townsRoster)[i]._name);
	selectWithArrows();
}

void TownsTitle::selectWithArrows() {
	showPrompt("create.select_with_arrows");
	_state = kStateSelect;
	openList(*_selectBox, NAME_COLUMN, NAME_ROW, 16, "ABCD");
	present();
}

void TownsTitle::showPrompt(const char *key) {
	_selectBox->fillArea(PROMPT_COLUMN, PROMPT_ROW, LAST_COLUMN, PROMPT_ROW);
	printAt(*_selectBox, PROMPT_COLUMN, PROMPT_ROW, key);
}

void TownsTitle::choosePlayer() {
	const Data::TownsCharacter &c = (*g_engine->_townsRoster)[_selection];
	if (c.isEmpty()) {
		showPrompt("create.no_one_there");
		showInfo("create.press_space");
		_state = kStateEmptySlot;
	} else {
		_selectBox->fillArea(PROMPT_COLUMN, PROMPT_ROW, LAST_COLUMN, PROMPT_ROW);
		printName(*_selectBox, PROMPT_COLUMN, PROMPT_ROW, c._name);
		print(*_selectBox, "create.select_question");
		showInfo("create.ok");
		_state = kStateConfirm;
	}
	present();
}

void TownsTitle::enterWorld() {
	_selectBox->hide(0);
	g_engine->_townsRoster->select(_selection);
	if (g_engine->_townsWorlds->load(_selection) == Data::TLOAD_OK)
		replaceView("TownsOverworld");
	else
		showMessage("title.cant_load_world");
}

void TownsTitle::start() {
	openScreen();
	if (_startWithMenu && _pictureShown) {
		drawPicture();
		screen().setLegacyDisplayPage(2);
	} else {
		showText();
	}

	if (_startWithMenu) {
		sound().playCdTrack(kCdTrackTitle);
		openMenu();
	} else {
		present();
	}
}

void TownsTitle::freeResources() {
	delete _titleBox;
	delete _menuBox;
	delete _selectBox;
	_titleBox = nullptr;
	_menuBox = nullptr;
	_selectBox = nullptr;
	for (Graphics::Surface &image : _animation)
		image.free();

	_state = kStateNone;
	TownsView::freeResources();
}

TownsTitle::TownsTitle() : Shared::TownsView("TownsTitle") {
}

TownsTitle::~TownsTitle() {
	TownsTitle::freeResources();
}

bool TownsTitle::msgFocus(const Graphics::Views::FocusMessage &msg) {
	_startWithMenu = msg._priorView && msg._priorView->getName() == "TownsRoster";
	return TownsView::msgFocus(msg);
}

bool TownsTitle::msgKeypress(const Graphics::Views::KeypressMessage &msg) {
	int item;

	switch (_state) {
	case kStateText:
		sound().playCdTrack(kCdTrackTitle);
		openMenu();
		break;

	case kStatePicture:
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

	case kStateSelect:
		item = handleListKey(msg);
		if (item == kListCanceled) {
			showPrompt("create.canceled");
			showInfo("create.press_space");
			_state = kStateCanceled;
			present();
		} else if (item != kListNone) {
			_selection = item;
			choosePlayer();
		}
		break;

	case kStateEmptySlot:
		clearInfo();
		selectWithArrows();
		break;

	case kStateConfirm:
		if (msg.keycode == Common::KEYCODE_y) {
			_selectBox->fillArea(22, NAME_ROW, 48, NAME_ROW + 4);
			showPrompt("create.selected");
			showInfo("create.press_space");
			_state = kStateSelected;
			present();
		} else if (msg.keycode == Common::KEYCODE_n || msg.keycode == Common::KEYCODE_ESCAPE) {
			clearInfo();
			selectWithArrows();
		}
		break;

	case kStateSelected:
		clearInfo();
		enterWorld();
		break;

	case kStateCanceled:
		_selectBox->hide(0);
		openMenu();
		break;

	default:
		break;
	}
	return true;
}

bool TownsTitle::tick() {
	if (_state == kStateText || _state == kStatePicture || _state == kStateChosen) {
		if (g_system->getMillis() >= _nextTime) {
			if (_state == kStateText)
				showPicture();
			else if (_state == kStatePicture)
				drawAnimation();
			else
				runMenuItem();
		}
	}
	return TownsView::tick();
}

} // namespace Views
} // namespace Ultima2
} // namespace Ultima
