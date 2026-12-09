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

#include "wizardry/ui/title_screens.h"

namespace Wizardry {

int TitleScreens::titlePictureColumn(int count, int index) {
	static const int8 COLUMNS[4][4] = {
		{ 15, 0, 0, 0 }, { 11, 19, 0, 0 }, { 7, 15, 23, 0 }, { 3, 11, 19, 27 }
	};
	return COLUMNS[CLIP(count, 1, 4) - 1][CLIP(index, 0, 3)];
}

Common::String TitleScreens::titleText(uint id) const {
	// Japanese Wizardry I has these four lines in kana only. With the
	// English text the IBM-PC re-release's lines are shown instead, written
	// here: its message file is not there when the PC-98 release is played.
	// Line 2018 above them, the subtitle, is English in the original.
	static const char *const ENGLISH[] = {
		"YOU CANNOT PLAY WITHOUT MAKING A",
		"SCENARIO DISK!",
		"S)TART GAME",
		"M)AKE SCENARIO DISK"
	};
	enum {
		kFirst = 2019
	};

	const Common::String &text = (_titleLines && id >= kTitleFirst && id < kTitleFirst + kTitleLines) ?
		_titleLines[id - kTitleFirst] : _messages.get(id);
	if (!_kanaTitle && id >= kFirst && id < kFirst + ARRAYSIZE(ENGLISH)) {
		for (uint i = 0; i < text.size(); ++i) {
			if ((byte)text[i] >= 0x80)
				return ENGLISH[id - kFirst];
		}
	}
	return text;
}

void TitleScreens::drawTitle(const TileImage *logo, const Common::Array<TileImage> &pictures, int slide) {
	enum {
		kMsgWelcome = 2018,
		kMsgFirstLine = 2019,      // two lines, then a gap, then the two choices
		kMsgChoices = 2021
	};

	_screen.clear();

	// The logo goes straight into video memory at the top left of the
	// main window's inside; the driver never paints over it as long as
	// the tiles below it stay blank
	TextWindow main = openWindow(1, 1, 38, 22);
	if (logo && !logo->empty()) {
		if (logo->cols == TileScreen::kCols) {
			// The PC-98 driver of I to III copies whole lines of the screen
			// into the red plane from tile row 2: the logo's place across is
			// in its data, and the frame, in another plane, shows through
			TextWindow screen(_screen, Common::Rect(TileScreen::kCols, TileScreen::kRows), false);
			screen.showImage(*logo, 0, 2, true);
		} else {
			main.showImage(*logo, 0, 0);
		}
	}

	// The Japanese releases of III end it with a space that leaves it one
	// wider than the window; the driver, which does not clip, never showed it
	Common::String welcome = titleText(kMsgWelcome);
	while (welcome.hasSuffix(" "))
		welcome.deleteLastChar();
	main.MVCURSOR(0, 7);
	main.printCenteredLine(welcome);
	drawTitlePictures(main, pictures, slide);

	TextWindow choices = openWindow(0, 18, 40, 7);
	choices.printCenteredLine(titleText(kMsgFirstLine));
	choices.printCenteredLine(titleText(kMsgFirstLine + 1));
	choices.MVCURSOR(0, 3);
	choices.printCenteredLine(titleText(kMsgChoices));
	choices.printCenteredLine(titleText(kMsgChoices + 1));
}

void TitleScreens::drawWerdnaTitle(const Common::Array<TileImage> &pictures, int slide) {
	enum {
		kMsgCredits = 2040,   // six lines
		kMsgChoices = 2021
	};

	// The original also shows 200.TITLE or 400.TITLE when IS.TITLE is on
	// the disk; the IBM-PC and PC-98 releases have neither
	_screen.clear();
	TextWindow main = openWindow(1, 1, 38, 22);
	for (uint i = 0; i < 6; ++i)
		main.printCenteredLine(_messages.get(kMsgCredits + i));
	drawTitlePictures(main, pictures, slide);

	// KANJIREA 14
	TextWindow choices = openWindow(0, row24(18), 40, 7);
	choices.MVCURSOR(0, 2);
	choices.printCenteredLine(titleText(kMsgChoices));
	choices.printCenteredLine(titleText(kMsgChoices + 1));
}

void TitleScreens::drawBlockTitle(BlockTitlePage page, const TileImage &picture) {
	enum {
		kMsgName = 114,        // two lines
		kMsgCopyright = 110,   // four lines
		kMsgCredits = 116,     // two lines
		kMsgMakeDisks = 118,   // two lines, the choices last
		kTitleHeartX = 14,
		kTitleHeartY = 8
	};

	_screen.clear();
	TextWindow main = openWindow(1, 1, 38, 22);
	main.printCenteredLine(_messages.get(kMsgName));
	main.printCenteredLine(_messages.get(kMsgName + 1));

	// KANJIREA 14 (the PC-98's 39): so many lines from a row
	uint first = kMsgCredits;
	uint count = 2;
	int row = 3;
	if (page == kBlockTitleCopyright) {
		first = kMsgCopyright;
		count = 4;
		row = 2;
	} else if (page == kBlockTitleMakeDisks) {
		first = kMsgMakeDisks;
	}
	main.MVCURSOR(0, row);
	for (uint i = 0; i < count; ++i)
		main.printCenteredLine(_messages.get(first + i));

	// Three columns left and three rows up of where the fights show theirs
	if (!picture.empty())
		_screen.addImage(picture, kTitleHeartX, kTitleHeartY);
}

void TitleScreens::drawTitlePictures(TextWindow &main, const Common::Array<TileImage> &pictures, int slide) {
	// The creatures slide down a row at a time; what passes the last of
	// their rows is gone
	const int count = MIN<int>(pictures.size(), 4);
	for (int i = 0; i < count; ++i) {
		const TileImage &image = pictures[i];
		if (image.empty())
			continue;

		const int col = titlePictureColumn(count, i);
		main.showImage(image, col, kTitlePictureRow + slide);

		const int lastRow = kTitlePictureRow + kTitlePictureRows - 1;
		for (int row = lastRow + 1; row <= lastRow + slide; ++row)
			main.CLRRECT(col, row, col + image.cols, row + 1);
	}
}

void TitleScreens::drawWerdnaWelcome(Menu &menu) {
	enum {
		kMsgWelcome = 220,   // lines 223 to 239 at the rows of their number
		kMsgMenu = 502
	};

	_screen.clear();
	TextWindow main = openWindow(1, 1, 38, 22);
	for (int row = 3; row <= 19; ++row) {
		main.MVCURSOR(0, row);
		main.printCenteredLine(_messages.get(kMsgWelcome + row));
	}

	const Common::String &options = _messages.get(kMsgMenu);
	TextWindow window(_screen, TextWindow::centeredBounds(Menu::textWidth(_screen, options), 0, 5), true);
	window.clear();
	menu.print(window, options);
}

void TitleScreens::drawWerdnaQuestion(int row, uint firstMessage, uint lines) {
	TextWindow window = openWindow(0, row, 40, 2 + lines);
	for (uint i = 0; i < lines; ++i)
		window.printCenteredLine(_messages.get(firstMessage + i));
}

void TitleScreens::drawWerdnaBlank() {
	_screen.clear();
	openWindow(1, 1, 38, 22);
}

void TitleScreens::drawWerdnaStory(const Common::Array<TileImage> &pictures, uint top, uint bottom) {
	_screen.clear();
	TextWindow main = openWindow(1, 1, 38, 22);

	// SHOPS 3: the pictures stand where the title puts four, then each
	// row is pushed together and centred. Only empty cells and spaces
	// go; a picture's cells all stay, blank or not, so the four join.
	const int count = MIN<int>(pictures.size(), 4);
	for (int i = 0; i < count; ++i) {
		if (!pictures[i].empty())
			main.showImage(pictures[i], titlePictureColumn(count, i), kTitlePictureRow);
	}
	for (int r = 0; r < kTitlePictureRows; ++r) {
		const int row = main.innerTop() + kTitlePictureRow + r;
		Common::Array<TileScreen::Tile> shown;
		for (int col = main.innerLeft(); col < main.innerLeft() + main.width(); ++col) {
			const TileScreen::Tile &tile = _screen.tile(col, row);
			if (tile.type == TileScreen::kBlank)
				continue;
			if (tile.type == TileScreen::kGlyph && (tile.value == 0 || tile.value == ' ' || tile.value >= 128))
				continue;
			shown.push_back(tile);
		}

		main.CLRRECT(0, kTitlePictureRow + r, main.width(), kTitlePictureRow + r + 1);
		const int start = main.innerLeft() + main.width() / 2 - (int)shown.size() / 2;
		for (uint i = 0; i < shown.size(); ++i)
			_screen.setTile(start + i, row, (TileScreen::TileType)shown[i].type, shown[i].value, shown[i].slot);
	}

	// SHOPS 2: each run of lines ends at a missing message
	main.MVCURSOR(0, 0);
	for (uint id = top; top && _messages.contains(id); ++id)
		main.printCenteredLine(_messages.get(id));

	uint lines = 0;
	while (bottom && _messages.contains(bottom + lines))
		++lines;
	main.MVCURSOR(0, main.height() - lines);
	for (uint i = 0; i < lines; ++i)
		main.printCenteredLine(_messages.get(bottom + i));
}

void TitleScreens::drawWerdnaEntering() {
	enum {
		kMsgEntering = 500
	};

	_screen.clear();
	openWindow(1, 1, 38, 22);
	TextWindow window = openWindow(0, 10, 40, 4);
	window.printCenteredLine(_messages.get(kMsgEntering));
	window.printCenteredLine(_messages.get(kMsgEntering + 1));
}

} // End of namespace Wizardry
