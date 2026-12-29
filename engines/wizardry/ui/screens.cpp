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

#include "wizardry/ui/screens.h"
#include "wizardry/game/inn.h"

namespace Wizardry {

// Message numbers of Wizardry I
enum {
	kMsgCamp = 652,
	kMsgCastle = 403
};

TextWindow Screens::openWindow(int x, int y, int width, int height) {
	TextWindow window(_screen, Common::Rect(x, y, x + width, y + height), true);
	window.clear();
	return window;
}

void Screens::drawCampBackground(bool withParty) {
	_screen.clear();
	openWindow(1, 1, 38, 22);
	drawCampHeading();

	if (withParty)
		drawParty();
}

void Screens::drawCampHeading() {
	const Common::String &title = _messages.get(kMsgCamp);
	TextWindow heading(_screen, TextWindow::centeredBounds(_screen.textWidth(title) - 1, 0, 3), true);
	heading.clear();
	heading.PRINTSTR(title);
}

void Screens::drawBackground(bool withParty) {
	_screen.clear();

	// The main window is empty in town
	openWindow(1, 1, 38, 22);

	const Common::String &title = _messages.get(kMsgCastle);
	TextWindow heading(_screen, TextWindow::centeredBounds(_screen.textWidth(title) - 1, 0, 3), true);
	heading.clear();
	heading.PRINTSTR(title);

	if (withParty)
		drawParty();
}

TextWindow Screens::drawParty(bool sign) {
	// RUNNER 1
	TextWindow window = openWindow(0, row24(16), 40, 9);
	window.PRINTSTR(0, 0, _messages.get(kMsgPartyHeader));

	for (uint i = 0; i < _party.size(); ++i)
		printPartyLine(window, i, sign);

	// Wizardry IV: Werdna's monsters under him (RUNNER 55)
	const Common::Array<SummonedGroup> &groups = _party.summoned();
	for (uint i = 0; i < groups.size(); ++i) {
		if (groups[i].count == 0)
			continue;
		window.MVCURSOR(0, i + 3);
		window.PRINTCHR('A' + i);
		window.PRINTCHR(' ');
		window.PRINTSTR(groups[i].name);
		while (window.cursorX() < 18)
			window.PRINTCHR(' ');
		window.PRINTCHR('(');
		window.printInt(groups[i].count, 1);
		window.PRINTCHR(')');
	}

	return window;
}

void Screens::printPartyLine(TextWindow &window, uint index, bool sign) {
	const Character &c = _party.member(index);

	window.MVCURSOR(0, index + 1);
	window.printInt(index + 1, 1);
	window.PRINTCHR(' ');
	printName(window, c);
	while (window.cursorX() < 18)
		window.PRINTCHR(' ');

	window.PRINTSTR(_messages.get(kMsgAlignmentNames + c.alignment).substr(0, 1));
	window.PRINTCHR('-');
	window.PRINTSTR(_messages.get(kMsgClassNames + c.classType).substr(0, 3));
	window.PRINTCHR(' ');

	if (c.armorClass < -9)
		window.PRINTSTR(_messages.get(kMsgArmorClassLow));
	else
		window.printInt(c.armorClass, 2);

	window.printInt(c.hp, 5);
	const int change = sign ? c.healPoints - c.poison : 0;
	window.PRINTCHR(change < 0 ? '-' : (change > 0 ? '+' : ' '));

	if (c.status != kStatusOk)
		window.PRINTSTR(_messages.get(kMsgStatusNames + c.status).substr(0, 6));
	else if (c.poison)
		window.PRINTSTR(_messages.get(kMsgPoison));
	else
		window.printInt(c.hpMax, 4);
}

void Screens::printName(TextWindow &window, const Character &c) {
	window.PRINTSTR(c.name);
	if (_levelTable && Inn::canGainLevel(*_levelTable, c))
		window.PRINTCHR('+');
}

void Screens::drawNotice(const Common::String &text) {
	TextWindow window(_screen, TextWindow::centeredBounds(_screen.textWidth(text), 9, 3), true);
	window.clear();
	window.printCenteredLine(text);
}

void Screens::drawLettered(const Common::Array<uint> &rosterNumbers) {
	Common::Array<Common::String> names;
	for (uint i = 0; i < rosterNumbers.size(); ++i)
		names.push_back(rosterNumbers[i] == kNobody ? "" : _party.rosterEntry(rosterNumbers[i]).name);
	drawLettered(names);
}

void Screens::drawLettered(const Common::Array<Common::String> &names) {
	TextWindow list = openWindow(0, 9, 40, 12);
	for (uint i = 0; i < names.size(); ++i) {
		if (names[i].empty())
			continue;
		list.MVCURSOR((i / 10) * 19, i % 10);
		list.PRINTCHR('A' + i);
		list.PRINTSTR(") ");
		list.PRINTSTR(names[i]);
	}
}

void Screens::printLong(TextWindow &window, int64 value) {
	// Right-justified in twelve columns
	window.PRINTSTR(Common::String::format("%12lld", (long long)value));
}

void Screens::drawPopup(const Common::String &text, int y) {
	TextWindow window(_screen, TextWindow::centeredBounds(_screen.textWidth(text), y, 3), true);
	window.clear();
	window.printCenteredLine(text);
}

void Screens::drawBlockPictures(const Common::Array<TileImage> &pictures) {
	// The driver's columns and row, inside the main window
	static const int kColumns[] = { 4, 20 };
	const int kMiddle = 12, kRow = 6;

	for (uint i = 0; i < MIN<uint>(pictures.size(), ARRAYSIZE(kColumns)); ++i) {
		const int col = (pictures.size() == 1) ? kMiddle : kColumns[i];
		if (!pictures[i].empty())
			_screen.addImage(pictures[i], 2 + col, 2 + kRow);
	}
}

Common::String Screens::withCursor(const Common::String &typed) const {
	return _rules.japaneseScreens ? typed + '_' : typed;
}

void Screens::drawTrainingBackground() {
	_screen.clear();
	openWindow(1, 1, 38, 22);
}

} // End of namespace Wizardry
