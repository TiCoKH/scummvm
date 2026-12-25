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

#include "ultima/ultima1/views/fmt/towns_game_view.h"

#include "common/system.h"
#include "common/textconsole.h"
#include "gui/message.h"
#include "ultima/ultima1/ultima1.h"
#include "ultima/ultima1/gfx/fmt/darkness_layout.h"
#include "ultima/shared/fmt/fmtowns_resources.h"
#include "ultima/shared/fmt/tiff_loader.h"
#include "ultima/shared/fmt/towns_screen.h"
#include "ultima/shared/fmt/towns_sjis_rasterizer.h"

namespace Ultima {
namespace Ultima1 {
namespace Views {

// Estimate, as the original counts its polls of the keyboard
static const uint32 CURSOR_MILLIS = 500;

void TownsGameView::freeResources() {
	_listBox = nullptr;
	delete _infoBox;
	delete _rasterizer;
	delete _resources;
	_infoBox = nullptr;
	_rasterizer = nullptr;
	_resources = nullptr;
}

Shared::TownsScreen &TownsGameView::screen() const {
	return *g_engine->_townsScreen;
}

Shared::TownsSound &TownsGameView::sound() const {
	return *g_engine->_townsSound;
}

void TownsGameView::openScreen() {
	screen().setupDarknessLayout(Shared::FMTOWNS_DEFAULT_PALETTE);
	screen().drawMainScreenFrame(0, 24, 640, 400, 0);

	delete _infoBox;
	_infoBox = new Shared::TextBox(screen(), *_rasterizer);
	Gfx::setupInfoLineBox(*_infoBox, screen());

	Graphics::Surface header;
	if (!Shared::TIFFLoader::loadTIFFImage("HEADTTL.TIF", &header))
		warning("Could not load the FM Towns header");
	screen().drawHeader(header, _resources->text("title.header"), *_rasterizer);
	header.free();
}

void TownsGameView::present() {
	screen().update(*g_engine->getScreen());
}

Shared::TextBox *TownsGameView::createBox(int x, int y, int width, int height,
		int columns, int rows, uint16 fontColor, uint16 borderColor,
		uint16 backColor) {
	Shared::TextBoxConfig config;
	config.x = x;
	config.y = y;
	config.width = width;
	config.height = height;
	config.requestedColumns = columns;
	config.requestedRows = rows;
	config.fontColor = fontColor;
	config.borderColor = borderColor;
	config.backgroundColor = backColor;

	Shared::TextBox *box = new Shared::TextBox(screen(), *_rasterizer);
	box->initialize(config);
	box->drawFrame();
	box->applyFont();
	return box;
}

bool TownsGameView::hasText(const char *key) const {
	return _resources->hasText(key);
}

void TownsGameView::print(Shared::TextBox &box, const char *key) {
	box.printSjis(_resources->text(key).c_str());
}

void TownsGameView::printAt(Shared::TextBox &box, int column, int row, const char *key) {
	box.applyFont();
	box.setCursor(column, row);
	print(box, key);
}

void TownsGameView::printNumber(Shared::TextBox &box, int value, int digits) {
	box.printMappedAscii(Common::String::format("%*d", digits, value).c_str());
}

void TownsGameView::printName(Shared::TextBox &box, int column, int row,
		const Common::String &name) {
	box.applyFont();
	box.setCursor(column, row);
	box.printMappedAscii(name.c_str());
}

void TownsGameView::drawCursor(Shared::TextBox &box) {
	// Four characters of the ExtFont
	const char cursor[] = {
		'\xeb', (char)(0x8c + g_system->getMillis() / CURSOR_MILLIS % 4), '\0'
	};
	const int column = box.state().cursorColumn;
	const int row = box.state().cursorRow;

	box.applyFont();
	box.printSjis(cursor);
	box.setCursor(column, row);
}

void TownsGameView::openList(Shared::TextBox &box, int column, int row, int width,
		const char *letters) {
	_listBox = &box;
	_listColumn = column;
	_listRow = row;
	_listWidth = width;
	_listLetters = letters;
	_listItem = 0;
	highlightListItem();
}

int TownsGameView::handleListKey(const KeypressMessage &msg) {
	const int count = _listLetters.size();
	int item = _listItem;

	switch (msg.keycode) {
	case Common::KEYCODE_UP:
	case Common::KEYCODE_KP8:
		item = (item + count - 1) % count;
		break;
	case Common::KEYCODE_DOWN:
	case Common::KEYCODE_KP2:
		item = (item + 1) % count;
		break;
	case Common::KEYCODE_RETURN:
	case Common::KEYCODE_KP_ENTER:
		closeList();
		return item;
	case Common::KEYCODE_ESCAPE:
		closeList();
		return kListCanceled;
	default:
		for (int i = 0; i < count; ++i) {
			if (msg.keycode == Common::KEYCODE_a + _listLetters[i] - 'A') {
				closeList();
				return i;
			}
		}
		return kListNone;
	}

	highlightListItem();
	_listItem = item;
	highlightListItem();
	present();
	return kListNone;
}

void TownsGameView::closeList() {
	if (_listBox)
		highlightListItem();
	_listBox = nullptr;
}

void TownsGameView::showInfo(const char *key) {
	_infoBox->applyFont();
	_infoBox->advanceLine();
	print(*_infoBox, key);
}

void TownsGameView::clearInfo() {
	_infoBox->applyFont();
	_infoBox->advanceLine();
}

void TownsGameView::showDialog(const Common::U32String &text) {
	GUI::MessageDialog dialog(text);
	dialog.runModal();
	redraw();
}

TownsGameView::TownsGameView(const Common::String &name) : Shared::View(name) {
}

TownsGameView::~TownsGameView() {
	TownsGameView::freeResources();
}

bool TownsGameView::msgFocus(const FocusMessage &msg) {
	_resources = new Shared::FMTownsResources();
	if (!_resources->hasText("menu.continue"))
		warning("The FM Towns game texts are missing, strings_fmt.yml is out of date");
	_rasterizer = new Shared::TownsSjisRasterizer();
	_rasterizer->loadFonts();

	_startPending = true;
	return View::msgFocus(msg);
}

bool TownsGameView::msgUnfocus(const UnfocusMessage &msg) {
	freeResources();
	return View::msgUnfocus(msg);
}

bool TownsGameView::tick() {
	if (_startPending) {
		_startPending = false;
		start();
	}
	sound().update();
	return Shared::View::tick();
}

void TownsGameView::draw() {
	present();
}

void TownsGameView::highlightListItem() {
	// Inverts the colors, so doing it again removes the highlight
	_listBox->highlightArea(_listColumn, _listRow + _listItem,
		_listColumn + _listWidth - 1, _listRow + _listItem);
}

} // namespace Views
} // namespace Ultima1
} // namespace Ultima
