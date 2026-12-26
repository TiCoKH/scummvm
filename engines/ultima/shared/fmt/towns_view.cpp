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

#include "ultima/shared/fmt/towns_view.h"

#include "common/system.h"
#include "common/textconsole.h"
#include "common/util.h"
#include "gui/message.h"
#include "ultima/shared/fmt/fmtowns_resources.h"
#include "ultima/shared/fmt/tiff_loader.h"
#include "ultima/shared/fmt/towns_layout.h"
#include "ultima/shared/fmt/towns_sjis_rasterizer.h"
#include "ultima/shared/fmt/towns_system.h"

namespace Ultima {
namespace Shared {

// Estimate, as the original counts its polls of the keyboard
static const uint32 CURSOR_MILLIS = 500;

void TownsView::freeResources() {
	_listBox = nullptr;
	delete _infoBox;
	delete _rasterizer;
	delete _resources;
	_infoBox = nullptr;
	_rasterizer = nullptr;
	_resources = nullptr;
}

TownsScreen &TownsView::screen() {
	return g_townsSystem->screen();
}

TownsSound &TownsView::sound() {
	return g_townsSystem->sound();
}

void TownsView::openScreen() {
	screen().setupDarknessLayout(FMTOWNS_DEFAULT_PALETTE);
	screen().drawMainScreenFrame(0, 24, 640, 400, 0);

	delete _infoBox;
	_infoBox = new TextBox(screen(), *_rasterizer);
	setupInfoLineBox(*_infoBox, screen());

	Graphics::Surface header;
	if (!TIFFLoader::loadTIFFImage("HEADTTL.TIF", &header))
		warning("Could not load the FM Towns header");
	screen().drawHeader(header, _resources->text("title.header"), *_rasterizer);
	header.free();
}

void TownsView::present() {
	screen().update(*Graphics::Views::g_events->getScreen());
}

TextBox *TownsView::createBox(int x, int y, int width, int height,
		int columns, int rows, uint16 fontColor, uint16 borderColor,
		uint16 backColor) {
	TextBoxConfig config;
	config.x = x;
	config.y = y;
	config.width = width;
	config.height = height;
	config.requestedColumns = columns;
	config.requestedRows = rows;
	config.fontColor = fontColor;
	config.borderColor = borderColor;
	config.backgroundColor = backColor;

	TextBox *box = new TextBox(screen(), *_rasterizer);
	box->initialize(config);
	box->drawFrame();
	box->applyFont();
	return box;
}

bool TownsView::hasText(const char *key) const {
	return _resources->hasText(key);
}

void TownsView::print(TextBox &box, const char *key) {
	box.printSjis(_resources->text(key).c_str());
}

void TownsView::printAt(TextBox &box, int column, int row, const char *key) {
	box.applyFont();
	box.setCursor(column, row);
	print(box, key);
}

void TownsView::printNumber(TextBox &box, int value, int digits) {
	box.printMappedAscii(Common::String::format("%*d", digits, value).c_str());
}

void TownsView::printName(TextBox &box, int column, int row,
		const Common::String &name) {
	box.applyFont();
	box.setCursor(column, row);
	box.printMappedAscii(name.c_str());
}

void TownsView::drawCursor(TextBox &box) {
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

void TownsView::typeCharacter(TextBox &box, char c) {
	const char text[] = { c, '\0' };
	_entry += c;
	box.applyFont();
	box.printMappedAscii(text);
	present();
}

void TownsView::eraseCharacter(TextBox &box) {
	if (_entry.empty())
		return;

	// Together with the cursor behind it
	const int column = box.state().cursorColumn - 2;
	const int row = box.state().cursorRow;
	_entry.deleteLastChar();
	box.fillArea(column, row, MIN<int>(column + 3, box.state().maxColumns), row);
	box.setCursor(column, row);
	present();
}

void TownsView::eraseCursor(TextBox &box) {
	const int column = box.state().cursorColumn;
	const int row = box.state().cursorRow;
	box.applyFont();
	box.printMappedAscii(" ");
	box.setCursor(column, row);
}

TownsView::EntryResult TownsView::handleEntryKey(TextBox &box,
		const Graphics::Views::KeypressMessage &msg, uint maxLength, int flags) {
	switch (msg.keycode) {
	case Common::KEYCODE_ESCAPE:
		return kEntryCanceled;
	case Common::KEYCODE_RETURN:
	case Common::KEYCODE_KP_ENTER:
		return kEntryDone;
	case Common::KEYCODE_LEFT:
		if (!(flags & kEntryLeftErases))
			return kEntryOpen;
		// fall through
	case Common::KEYCODE_BACKSPACE:
		if (_entry.empty() && (flags & kEntryBeepsWhenEmpty))
			sound().playEffect(kEffectWhat);
		eraseCharacter(box);
		return kEntryOpen;
	default:
		break;
	}

	bool isValid;
	if (flags & kEntryNumber)
		isValid = Common::isDigit(msg.ascii) &&
			!(msg.ascii == '0' && _entry.empty() && (flags & kEntryNoZeroFirst));
	else
		isValid = Common::isAlnum(msg.ascii) || msg.ascii == ' ';

	if (!isValid) {
		if (msg.ascii != 0 && (flags & kEntryBeeps))
			sound().playEffect(kEffectWhat);
		return kEntryOpen;
	}

	// The font has only capital letters
	if (_entry.size() < maxLength)
		typeCharacter(box, (char)toupper(msg.ascii));
	return (flags & kEntryEndsWhenFull) && _entry.size() >= maxLength ?
		kEntryDone : kEntryOpen;
}

Common::String TownsView::getFirstWord() const {
	Common::String word = _entry;
	word.trim();
	const size_t end = word.findFirstOf(' ');
	return end == Common::String::npos ? word : word.substr(0, end);
}

int TownsView::getDirection(const Graphics::Views::KeypressMessage &msg, bool withLetters) {
	switch (msg.keycode) {
	case Common::KEYCODE_UP:
	case Common::KEYCODE_KP8:
		return kNorth;
	case Common::KEYCODE_RIGHT:
	case Common::KEYCODE_KP6:
		return kEast;
	case Common::KEYCODE_DOWN:
	case Common::KEYCODE_KP2:
		return kSouth;
	case Common::KEYCODE_LEFT:
	case Common::KEYCODE_KP4:
		return kWest;
	case Common::KEYCODE_n:
		return withLetters ? kNorth : kNoDirection;
	case Common::KEYCODE_e:
		return withLetters ? kEast : kNoDirection;
	case Common::KEYCODE_s:
		return withLetters ? kSouth : kNoDirection;
	case Common::KEYCODE_w:
		return withLetters ? kWest : kNoDirection;
	default:
		return kNoDirection;
	}
}

int TownsView::getDeltaX(int direction) {
	return (direction == kEast) - (direction == kWest);
}

int TownsView::getDeltaY(int direction) {
	return (direction == kSouth) - (direction == kNorth);
}

bool TownsView::isYes(const Graphics::Views::KeypressMessage &msg) {
	return msg.keycode == Common::KEYCODE_y;
}

bool TownsView::isNo(const Graphics::Views::KeypressMessage &msg) {
	return msg.keycode == Common::KEYCODE_n || msg.keycode == Common::KEYCODE_ESCAPE;
}

void TownsView::openList(TextBox &box, int column, int row, int width,
		const char *letters) {
	_listBox = &box;
	_listColumn = column;
	_listRow = row;
	_listWidth = width;
	_listLetters = letters;
	_listItem = 0;
	highlightListItem();
}

int TownsView::handleListKey(const Graphics::Views::KeypressMessage &msg) {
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

void TownsView::closeList() {
	if (_listBox)
		highlightListItem();
	_listBox = nullptr;
}

void TownsView::showInfo(const char *key) {
	_infoBox->applyFont();
	_infoBox->advanceLine();
	print(*_infoBox, key);
}

void TownsView::clearInfo() {
	_infoBox->applyFont();
	_infoBox->advanceLine();
}

void TownsView::showDialog(const Common::U32String &text) {
	GUI::MessageDialog dialog(text);
	dialog.runModal();
	redraw();
}

TownsView::TownsView(const Common::String &name) : View(name) {
}

TownsView::~TownsView() {
	TownsView::freeResources();
}

bool TownsView::msgFocus(const Graphics::Views::FocusMessage &msg) {
	_resources = new FMTownsResources();
	if (!_resources->hasText("title.header"))
		warning("The FM Towns game texts are missing, strings_fmt.yml is out of date");
	_rasterizer = new TownsSjisRasterizer();
	_rasterizer->loadFonts();

	_startPending = true;
	return View::msgFocus(msg);
}

bool TownsView::msgUnfocus(const Graphics::Views::UnfocusMessage &msg) {
	freeResources();
	return View::msgUnfocus(msg);
}

bool TownsView::tick() {
	if (_startPending) {
		_startPending = false;
		start();
	}
	sound().update();
	return View::tick();
}

void TownsView::draw() {
	present();
}

void TownsView::highlightListItem() {
	// Inverts the colors, so doing it again removes the highlight
	_listBox->highlightArea(_listColumn, _listRow + _listItem,
		_listColumn + _listWidth - 1, _listRow + _listItem);
}

} // namespace Shared
} // namespace Ultima
