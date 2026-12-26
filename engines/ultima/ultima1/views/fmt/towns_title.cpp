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

#include "ultima/ultima1/views/fmt/towns_title.h"

#include "common/system.h"
#include "common/textconsole.h"
#include "ultima/ultima1/towns_music.h"
#include "ultima/ultima1/ultima1.h"
#include "ultima/shared/fmt/tiff_loader.h"
#include "ultima/shared/fmt/towns_screen.h"

namespace Ultima {
namespace Ultima1 {
namespace Views {

// The original waits with busy loops, so these are estimates
static const uint32 TEXT_MILLIS = 15000;
static const uint32 PICTURE_MILLIS = 100;
static const uint32 CHOSEN_MILLIS = 200;

static const char *const ANIMATION_FILES[] = {
	"UT1T_3.TIF", "UT1T_4.TIF", "UT1T_5.TIF"
};

static const char *const MENU_KEYS[] = {
	"menu.return_to_os", "menu.generate", "menu.continue"
};

static const char *const MENU_CHOSEN_KEYS[] = {
	"menu.return_to_os_chosen", "menu.generate_chosen", "menu.continue_chosen"
};

void TownsTitle::showText() {
	Shared::TownsScreen &scr = screen();
	scr.setLegacyDisplayPage(0);
	scr.setWritePage(1);
	scr.drawColoredRectangle(0, 0, scr.getLayerWidth(1) - 1, scr.getLayerHeight(1) - 1, 0);

	delete _titleBox;
	_titleBox = createBox(92, 99, 566, 230, 69, 12, 15, 11, 10);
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
	showInfo("ui.mode_english");

	_state = kStateText;
	_nextTime = g_system->getMillis() + TEXT_MILLIS;
}

void TownsTitle::showPicture() {
	Shared::TownsScreen &scr = screen();
	clearInfo();
	scr.setWritePage(1);
	scr.drawColoredRectangle(0, 0, scr.getLayerWidth(1) - 1, scr.getLayerHeight(1) - 1, 0);

	Graphics::Surface image;
	if (Shared::TIFFLoader::loadTIFFImage("UT1T_2.TIF", &image))
		drawImage(image, 446, 91);
	if (Shared::TIFFLoader::loadTIFFImage("UT1T_1.TIF", &image))
		drawImage(image, 62, 83);
	image.free();

	for (uint i = 0; i < ARRAYSIZE(ANIMATION_FILES); ++i)
		Shared::TIFFLoader::loadTIFFImage(ANIMATION_FILES[i], &_animation[i]);
	scr.setWritePage(0);

	sound().playCdTrack(kCdTrackTitle);
	_state = kStatePicture;
	_pictureFrame = 0;
	drawAnimation();
}

void TownsTitle::drawImage(const Graphics::Surface &image, int x, int y) {
	if (image.getPixels() && image.format.isCLUT8())
		screen().putPixelBlock((const byte *)image.getPixels(),
			image.pitch * image.h, x, y, image.w, image.h, 8);
}

void TownsTitle::drawAnimation() {
	static const uint FRAMES[] = { 0, 1, 2, 1 };

	screen().setWritePage(1);
	drawImage(_animation[FRAMES[_pictureFrame]], 382, 227);
	screen().setWritePage(0);
	present();

	_pictureFrame = (_pictureFrame + 1) % ARRAYSIZE(FRAMES);
	_nextTime = g_system->getMillis() + PICTURE_MILLIS;
}

void TownsTitle::openMenu() {
	clearInfo();
	delete _menuBox;
	_menuBox = createBox(21, 314, 326, 70, 39, 3, 11, 15, 13);
	printAt(*_menuBox, 4, 0, "roster.option");
	for (int i = 0; i < ARRAYSIZE(MENU_KEYS); ++i)
		printAt(*_menuBox, 2, 1 + i, MENU_KEYS[i]);

	_state = kStateMenu;
	openList(*_menuBox, 2, 1, 36, "RGC");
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
		_roster.load();
		if (_roster.isEmpty()) {
			sound().playEffect(Shared::kEffectFuzz);
			showInfo("roster.generate_first");
			present();
			_state = kStateNoPlayers;
		} else {
			openSelection();
		}
		break;
	}
}

void TownsTitle::openSelection() {
	delete _selectBox;
	_selectBox = createBox(8, 184, 624, 192, 77, 23, 11, 15, 13);
	printAt(*_selectBox, 24, 1, "roster.select_player");
	for (int i = 0; i < Data::TOWNS_ROSTER_SIZE; ++i) {
		_selectBox->setCursor(22, 4 + i);
		printNumber(*_selectBox, i + 1, 2);
		_selectBox->printMappedAscii(":");
	}
	listPlayers();
}

void TownsTitle::listPlayers() {
	_selectBox->fillArea(28, 4, 72, 11);
	for (int i = 0; i < Data::TOWNS_ROSTER_SIZE; ++i)
		printName(*_selectBox, 28, 4 + i, _roster[i]._name);
	printAt(*_selectBox, 28, 10, "roster.select_with_arrows");

	_state = kStateSelect;
	openList(*_selectBox, 28, 4, 28, "ABCD");
	present();
}

void TownsTitle::choosePlayer() {
	if (_roster[_selection].isEmpty()) {
		printAt(*_selectBox, 31, 11, "roster.no_one_there");
		showInfo("ui.press_space");
		_state = kStateEmptySlot;
	} else {
		printName(*_selectBox, 24, 9, _roster[_selection]._name);
		printAt(*_selectBox, 28, 10, "roster.confirm_player");
		showInfo("ui.push_y_n");
		_state = kStateConfirm;
	}
	present();
}

void TownsTitle::cancelSelection() {
	printAt(*_selectBox, 28, 10, "roster.canceled");
	showInfo("ui.press_space");
	_state = kStateCanceled;
	present();
}

void TownsTitle::closeSelection() {
	_selectBox->hide(0);
	openMenu();
}

void TownsTitle::start() {
	openScreen();
	showText();
	if (_startWithMenu)
		openMenu();
	else
		present();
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
	case kStatePicture:
	case kStateNoPlayers:
		openMenu();
		break;

	case kStateMenu:
		if (msg.keycode == Common::KEYCODE_j) {
			// The Japanese menu names this key, but the original wants C
			closeList();
			item = kMenuContinue;
		} else {
			item = handleListKey(msg);
		}
		if (item != kListNone) {
			_selection = item == kListCanceled ? (int)kMenuReturn : item;
			chooseMenuItem();
		}
		break;

	case kStateSelect:
		item = handleListKey(msg);
		if (item == kListCanceled) {
			cancelSelection();
		} else if (item != kListNone) {
			_selection = item;
			choosePlayer();
		}
		break;

	case kStateEmptySlot:
		clearInfo();
		listPlayers();
		break;

	case kStateConfirm:
		if (msg.keycode == Common::KEYCODE_y) {
			g_engine->_townsCharacter = _roster[_selection];
			g_engine->_townsSlot = _selection;
			replaceView("TownsOverworld");
		} else if (msg.keycode == Common::KEYCODE_n || msg.keycode == Common::KEYCODE_ESCAPE) {
			clearInfo();
			_selectBox->fillArea(24, 9, 60, 9);
			listPlayers();
		}
		break;

	case kStateCanceled:
		closeSelection();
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
} // namespace Ultima1
} // namespace Ultima
