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

#include "wizardry/ui/town_screens.h"
#include "wizardry/game/inn.h"
#include "wizardry/game/training.h"

namespace Wizardry {

// Message numbers of Wizardry I
enum {
	kMsgRosterDeadOut = 300,     // "D/O": dead, and lying in the maze
	kMsgRosterDead = 301,
	kMsgRosterOut = 302,
	kMsgRosterPress = 303,
	kMsgCannotQualify = 309,
	kMsgCannotQualifyPress = 310,
	kMsgEditMenu = 318,
	kMsgBonus = 323,
	kMsgPointsHelp1 = 324,
	kMsgPointsHelp2 = 325,
	kMsgTrainingGrounds = 333,
	kMsgEnteringName = 501,
	kMsgEdgeMenu = 502,
	kMsgAttributeNames = 10020,  // + attribute
	kMsgCastleMenu1 = 404,
	kMsgCastleMenu2 = 405,
	kMsgLetterSelects = 406,
	kMsgEnterPassword = 410,
	kMsgInn = 417,
	kMsgWhoWillStay = 418,
	kMsgInnReturnToLeave = 419,
	kMsgFirstRoom = 422,
	kMsgPoolOrLeave = 427,
	kMsgRecuperating = 436,
	kMsgHitPoints = 437,
	kMsgGold = 438,
	kMsgNapping = 439,
	kMsgInnResultLeave = 440,
	kMsgYouHaveGold = 443,
	kMsgTempleWelcome = 512,
	kMsgTempleWho = 513,
	kMsgTempleLeave = 514,
	kMsgDonation = 519,
	kMsgWhoWillTithe = 520,
	kMsgTitheLeave = 521,
	kMsgMurmur = 525,            // then chant, pray, invoke
	kMsgUseless = 550,
	kMsgGoldLeft = 561,
	kMsgCatalogMenu = 562,
	kMsgSell = 569,              // then uncurse, identify
	kMsgWhich = 572,
	kMsgShopWelcome = 573,
	kMsgShopYouHave = 574,
	kMsgShopGold = 575,
	kMsgShopMenu = 576,
	kMsgShopTitle = 577,
	kMsgShopWho = 578,
	kMsgShopLeave = 579,
	kMsgRemoveWho = 413,
	kMsgTavern = 415,
	kMsgTavernMenu = 416
};

void TownScreens::drawCastleMenu(Menu &menu) {
	const Common::String options = _messages.get(kMsgCastleMenu1) + _messages.get(kMsgCastleMenu2);

	TextWindow window(_screen, TextWindow::centeredBounds(Menu::textWidth(_screen, options), 4, 7), true);
	window.clear();
	menu.print(window, options);
}

void TownScreens::drawTavernMenu(Menu &menu) {
	const Common::String &title = _messages.get(kMsgTavern);
	const Common::String &options = _messages.get(kMsgTavernMenu);
	const int width = MAX<int>(_screen.textWidth(title) + 1, Menu::textWidth(_screen, options));

	TextWindow window(_screen, TextWindow::centeredBounds(width, 4, 9), true);
	window.clear();
	window.printCenteredLine(title);
	window.newLine();
	menu.print(window, options);
}

void TownScreens::drawTavernAdd(const Common::Array<uint> &available) {
	TextWindow prompt = openWindow(2, 6, 36, 4);
	prompt.printCenteredLine(_messages.get(kMsgLetterSelects));

	drawLettered(available);
}

void TownScreens::drawTavernRemove() {
	TextWindow window = openWindow(8, 7, 24, 4);
	window.printCenteredLine(_messages.get(kMsgRemoveWho));
	window.printCenteredLine(_messages.get(kMsgReturnToLeave));
}

void TownScreens::drawTavernPassword(const Common::Array<uint> &available, uint letter, uint typed) {
	drawTavernAdd(available);

	// An arrow marks whose password is wanted
	TextWindow list(_screen, Common::Rect(0, 9, 40, 21), true);
	list.PRINTSTR((letter / 10) * 19, letter % 10, "-->");

	TextWindow prompt = openWindow(2, 6, 36, 4);
	prompt.PRINTSTR(_messages.get(kMsgEnterPassword));
	for (uint i = 0; i < typed && prompt.cursorX() < prompt.width() - 1; ++i)
		prompt.PRINTCHR('X');
}

void TownScreens::drawInnWho() {
	TextWindow window = openWindow(0, 2, 40, 13);
	window.printCenteredLine(_messages.get(kMsgInn));
	window.newLine();
	window.printCenteredLine(_messages.get(kMsgWhoWillStay));
	window.printCenteredLine(_messages.get(kMsgInnReturnToLeave));
}

void TownScreens::drawInnRooms(uint member) {
	const Character &c = _party.member(member);
	TextWindow window = openWindow(0, 2, 40, 13);

	window.printCenteredLine(substCaret(_messages.get(kMsgWelcome), c.name));
	window.newLine();
	for (uint id = kMsgFirstRoom; id <= kMsgPoolOrLeave; ++id) {
		if (id == kMsgPoolOrLeave)
			window.newLine();
		window.PRINTSTR(_messages.get(id));
		window.newLine();
	}
	// Japanese Wizardry I does not show the gold, and has no message for it
	if (_messages.contains(kMsgYouHaveGold)) {
		window.newLine();
		window.PRINTSTR(substCaret(_messages.get(kMsgYouHaveGold),
			Common::String::format("%lld", (long long)c.gold)));
	}
}

void TownScreens::drawInnResting(uint member) {
	const Character &c = _party.member(member);
	TextWindow window = openWindow(0, 2, 40, 13);

	window.printCenteredLine(substCaret(_messages.get(kMsgRecuperating), c.name));
	window.newLine();
	window.newLine();
	window.PRINTSTR(_messages.get(kMsgHitPoints));
	window.printInt(c.hp, 5);
	window.PRINTCHR('/');
	window.printInt(c.hpMax, 5);
	window.PRINTCHR(')');
	window.newLine();
	window.PRINTSTR(_messages.get(kMsgGold));
	window.PRINTSTR(Common::String::format("%lld", (long long)c.gold));
}

void TownScreens::drawInnNapping(uint member) {
	TextWindow window = openWindow(0, 2, 40, 13);
	window.printCenteredLine(substCaret(_messages.get(kMsgNapping), _party.member(member).name));
}

void TownScreens::drawInnResult(const Common::Array<Common::String> &lines) {
	TextWindow window = openWindow(0, 2, 40, 13);

	for (uint i = 0; i < lines.size(); ++i) {
		window.PRINTSTR(lines[i]);
		window.newLine();
	}

	window.MVCURSOR(0, 9);
	window.printCenteredLine(_messages.get(kMsgInnResultLeave));
}

void TownScreens::drawEdgeMenu(Menu &menu) {
	const Common::String &options = _messages.get(kMsgEdgeMenu);

	TextWindow window(_screen, TextWindow::centeredBounds(Menu::textWidth(_screen, options), 4, 7), true);
	window.clear();
	menu.print(window, options);
}

void TownScreens::drawEnteringMaze() {
	TextWindow window = openWindow(0, 10, 40, 4);
	window.printCenteredLine(_messages.get(kMsgEntering));
	window.printCenteredLine(_messages.get(kMsgEnteringName));
}

void TownScreens::drawTrainingMenu(Menu &menu, const Common::String &options) {
	const Common::String &title = _messages.get(kMsgTrainingGrounds);
	TextWindow heading(_screen, TextWindow::centeredBounds(_screen.textWidth(title) - 1, 0, 3), true);
	heading.clear();
	heading.PRINTSTR(title);

	TextWindow window(_screen, TextWindow::centeredBounds(Menu::textWidth(_screen, options), 8, 6), true);
	window.clear();
	menu.print(window, options);
}

void TownScreens::drawTrainingName(const Common::String &typed) {
	enum {
		kMsgFirstLine = 334,   // to 337
		kMsgName = 338
	};

	const Common::String &title = _messages.get(kMsgTrainingGrounds);
	TextWindow heading(_screen, TextWindow::centeredBounds(_screen.textWidth(title) - 1, 0, 3), true);
	heading.clear();
	heading.PRINTSTR(title);

	// Lines 1, 2, 4 and 5 of the window
	TextWindow window = openWindow(0, 4, 40, 7);
	window.PRINTSTR(_messages.get(kMsgFirstLine));
	window.newLine();
	window.PRINTSTR(_messages.get(kMsgFirstLine + 1));
	window.newLine();
	window.newLine();
	window.PRINTSTR(_messages.get(kMsgFirstLine + 2));
	window.newLine();
	window.PRINTSTR(_messages.get(kMsgFirstLine + 3));

	drawMainLine(13, _messages.get(kMsgName) + typed, false, 13);
}

void TownScreens::drawRoster() {
	TextWindow window = openWindow(1, 1, 38, 22);
	int row = 0;

	for (uint i = 0; i < _party.rosterSize(); ++i) {
		const Character &c = _party.rosterEntry(i);
		if (c.isFree())
			continue;

		window.PRINTSTR(0, row++, c.name);
		while (window.cursorX() < 16)
			window.PRINTCHR(' ');
		window.PRINTCHR('L');
		window.printInt(c.level, 3);
		window.PRINTCHR(' ');
		window.PRINTSTR(_messages.get(kMsgAlignmentNames + c.alignment).substr(0, 1));
		window.PRINTCHR('-');
		window.PRINTSTR(_messages.get(kMsgClassNames + c.classType).substr(0, 3));
		window.PRINTCHR(' ');
		window.PRINTSTR(_messages.get(kMsgRaceNames + c.race).substr(0, 3));
		window.PRINTCHR(' ');

		// Out: with a party, or lying in the maze
		const bool out = c.lostLevel != 0 || c.inMaze;
		if (c.status < kStatusDead) {
			if (out)
				window.PRINTSTR(_messages.get(kMsgRosterOut));
		} else {
			window.PRINTSTR(_messages.get(out ? kMsgRosterDeadOut : kMsgRosterDead));
		}
	}

	drawPopup(_messages.get(kMsgRosterPress), 21);
}

void TownScreens::drawCharacterHeader(const Character &c, int y) {
	TextWindow window = openWindow(0, y, 40, 3);

	window.PRINTSTR(c.name);
	while (window.cursorX() < 16)
		window.PRINTCHR(' ');
	window.PRINTCHR('L');
	window.printInt(c.level, 3);
	window.PRINTCHR(' ');

	if (c.alignment == kAlignNone)
		window.PRINTCHR('?');
	else
		window.PRINTSTR(_messages.get(kMsgAlignmentNames + c.alignment).substr(0, 1));
	window.PRINTCHR('-');

	if (c.classType == kClassNone)
		window.PRINTSTR("???");
	else
		window.PRINTSTR(_messages.get(kMsgClassNames + c.classType).substr(0, 3));
	window.PRINTCHR(' ');

	if (c.race == kRaceNone)
		window.PRINTSTR("???");
	else
		window.PRINTSTR(_messages.get(kMsgRaceNames + c.race));
}

void TownScreens::drawTrainingPrompt(const Common::String &text) {
	TextWindow window = openWindow(0, 21, 40, 3);
	window.printCenteredLine(text);
}

void TownScreens::drawTrainingInput(const Common::String &text) {
	TextWindow window = openWindow(0, 10, 40, 3);
	window.PRINTCHR('>');
	window.PRINTSTR(text);
}

void TownScreens::drawTrainingChoices(uint firstMessage, uint count) {
	TextWindow window = openWindow(13, 8, 14, count + 2);

	for (uint i = 0; i < count; ++i) {
		window.MVCURSOR(0, i);
		window.PRINTCHR('A' + i);
		window.PRINTSTR(") ");
		window.PRINTSTR(_messages.get(firstMessage + i));
	}
}

void TownScreens::drawTrainingPoints(const int16 *attributes, int bonus, int cursor, const bool *eligible, bool help) {
	if (help) {
		TextWindow window = openWindow(0, 20, 40, 4);
		window.printCenteredLine(_messages.get(kMsgPointsHelp1));
		window.printCenteredLine(_messages.get(kMsgPointsHelp2));
	}

	// Names right-justified in eight columns, the number after them
	TextWindow stats = openWindow(7, 6, 13, 10);
	for (int row = 0; row <= 7; ++row) {
		if (row == 6)
			continue;

		const Common::String &name = _messages.get(row == 7 ? (uint)kMsgBonus : kMsgAttributeNames + row);
		stats.PRINTSTR(MAX<int>(8 - _screen.textWidth(name), 0), row, name);
		stats.MVCURSOR(9, row);
		stats.printInt(row == 7 ? bonus : attributes[row], 2);
	}
	stats.MVCURSOR(8, cursor);
	stats.PRINTCHR('_');

	TextWindow classes = openWindow(20, 6, 13, 10);
	for (int i = 0; i < kClassCount; ++i) {
		if (!eligible[i])
			continue;
		classes.MVCURSOR(0, i);
		classes.PRINTCHR('A' + i);
		classes.PRINTSTR(") ");
		classes.PRINTSTR(_messages.get(kMsgClassNames + i));
	}
}

void TownScreens::drawEditMenu(Menu &menu) {
	const Common::String &options = _messages.get(kMsgEditMenu);

	TextWindow window(_screen, TextWindow::centeredBounds(Menu::textWidth(_screen, options), 8, 7), true);
	window.clear();
	menu.print(window, options);
}

void TownScreens::drawMainLine(int row, const Common::String &text, bool centered, int x) {
	TextWindow window(_screen, Common::Rect(1, 1, 39, 23), true);
	window.MVCURSOR(x, row);
	if (centered)
		window.printCenteredLine(text);
	else
		window.PRINTSTR(text);
}

void TownScreens::drawClassChoices(const bool *open) {
	TextWindow window = openWindow(13, 11, 14, 10);

	for (int i = 0; i < kClassCount; ++i) {
		if (!open[i])
			continue;
		window.PRINTCHR('A' + i);
		window.PRINTSTR(") ");
		window.PRINTSTR(_messages.get(kMsgClassNames + i));
		window.newLine();
	}
}

void TownScreens::drawNoClassOpen() {
	TextWindow window = openWindow(0, 10, 40, 4);
	window.printCenteredLine(_messages.get(kMsgCannotQualify));
	window.printCenteredLine(_messages.get(kMsgCannotQualifyPress));
}

void TownScreens::drawRename(const Common::Array<uint> &listed, const Character *chosen,
		const Common::String &typed, const Common::String &said) {
	enum {
		kMsgTitle = 1200,
		kMsgChoose = 1201,
		kMsgOldName = 1202,
		kMsgNewName = 1203
	};
	// Wizardry V (GAMEUTIL 30) has them from 5
	const uint base = _rules.isBlockMaze() ? 5 : kMsgTitle;

	drawTrainingBackground();

	const Common::String &title = _messages.get(base);
	TextWindow heading(_screen, TextWindow::centeredBounds(_screen.textWidth(title) - 1, 0, 3), true);
	heading.clear();
	heading.PRINTSTR(title);

	TextWindow prompt = openWindow(2, 5, 36, 5);
	if (!said.empty()) {
		prompt.newLine();
		prompt.printCenteredLine("** " + said + " **");
	} else if (!chosen) {
		prompt.PRINTSTR(0, 1, "");
		prompt.printCenteredLine(_messages.get(base + kMsgChoose - kMsgTitle));
		drawLettered(listed);
	} else {
		prompt.PRINTSTR(_messages.get(base + kMsgOldName - kMsgTitle));
		prompt.PRINTSTR(chosen->name);
		prompt.newLine();
		prompt.PRINTSTR(_messages.get(base + kMsgNewName - kMsgTitle));
		prompt.PRINTSTR(typed);
	}
}

void TownScreens::drawMoveCharacters(const Common::Array<Common::String> &prompt,
		const Common::Array<Common::String> &listed, const Common::Array<bool> &marked) {
	enum {
		kMsgTitle = 1227,
		kMsgTitle5 = 37     // Wizardry V (GAMEUTIL 2)
	};

	drawTrainingBackground();

	const Common::String &title = _messages.get(_rules.isBlockMaze() ? kMsgTitle5 : kMsgTitle);
	TextWindow heading(_screen, TextWindow::centeredBounds(_screen.textWidth(title) - 1, 0, 3), true);
	heading.clear();
	heading.PRINTSTR(title);

	TextWindow lines = openWindow(2, 5, 36, 5);
	for (uint i = 0; i < prompt.size() && i < 4; ++i)
		lines.printCenteredLine(prompt[i]);

	// Names fit two columns of ten; longer entries get the whole width
	bool wide = false;
	for (const Common::String &entry : listed)
		wide |= entry.size() > 15;
	const uint perColumn = wide ? 12 : 10;
	const uint width = wide ? 36 : 15;

	TextWindow list = openWindow(0, 9, 40, 12);
	for (uint i = 0; i < listed.size() && i < perColumn * (wide ? 1 : 2); ++i) {
		list.MVCURSOR((i / perColumn) * 19, i % perColumn);
		list.PRINTCHR('A' + i);
		list.PRINTSTR(i < marked.size() && marked[i] ? ")*" : ") ");
		list.PRINTSTR(_screen.fitText(listed[i], width));
	}
}

void TownScreens::drawMoveWarning() {
	enum {
		kMsgWarning = 50,   // to 55, PRESS ~ TO CONTINUE
		kWarningLines = 6
	};

	drawTrainingBackground();
	TextWindow window = openWindow(0, 5, 40, 11);
	window.MVCURSOR(0, 1);
	for (uint i = 0; i < kWarningLines; ++i)
		window.printCenteredLine(_messages.get(kMsgWarning + i));
}

void TownScreens::drawUtilities(Menu &menu) {
	enum {
		kMsgTitle = 1250,
		kMsgMenu = 1251,      // and the next
		kMsgTitle5 = 70,      // Wizardry V (GAMEUTIL 1)
		kMsgMenu5 = 71
	};

	drawTrainingBackground();

	const Common::String &title = _messages.get(_rules.isBlockMaze() ? kMsgTitle5 : kMsgTitle);
	TextWindow heading(_screen, TextWindow::centeredBounds(_screen.textWidth(title) - 1, 0, 3), true);
	heading.clear();
	heading.PRINTSTR(title);

	const uint menuMessage = _rules.isBlockMaze() ? kMsgMenu5 : kMsgMenu;
	const Common::String options = _messages.get(menuMessage) + _messages.get(menuMessage + 1);
	TextWindow window(_screen, TextWindow::centeredBounds(Menu::textWidth(_screen, options), 8, 6), true);
	window.clear();
	menu.print(window, options);
}

void TownScreens::drawRestart(const Common::Array<uint> &out, const Common::String &marks) {
	enum {
		kMsgTitle = 1240,
		kMsgSelect = 1241,    // and the two after it
		kMsgNoneOut = 1244,   // and the one after it
		kMsgTitle5 = 60       // Wizardry V (GAMEUTIL 25): the same, from 60
	};

	drawTrainingBackground();

	const uint base = _rules.isBlockMaze() ? kMsgTitle5 : kMsgTitle;
	const Common::String &title = _messages.get(base);
	TextWindow heading(_screen, TextWindow::centeredBounds(_screen.textWidth(title) - 1, 0, 3), true);
	heading.clear();
	heading.PRINTSTR(title);

	TextWindow prompt = openWindow(2, 5, 36, 5);
	if (out.empty()) {
		prompt.printCenteredLine(_messages.get(base + kMsgNoneOut - kMsgTitle));
		prompt.printCenteredLine(_messages.get(base + kMsgNoneOut - kMsgTitle + 1));
	} else {
		for (uint i = 0; i < 3; ++i)
			prompt.printCenteredLine(_messages.get(base + kMsgSelect - kMsgTitle + i));
	}

	drawLettered(out);

	// GAMEUTIL 29: the first is marked *, those chosen + in place of ')'
	TextWindow list(_screen, Common::Rect(0, 9, 40, 21), true);
	for (uint i = 0; i < marks.size() && i < out.size(); ++i) {
		if (marks[i] == ')')
			continue;
		list.MVCURSOR((i / 10) * 19 + 1, i % 10);
		list.PRINTCHR(marks[i]);
	}
}

TextWindow TownScreens::templeWindow() {
	return TextWindow(_screen, Common::Rect(2, 4, 38, 12), true);
}

void TownScreens::drawTempleChoose(const Common::Array<Common::String> &patients, bool menu) {
	enum {
		kMsgTempleMenu = 515
	};

	TextWindow window = templeWindow();
	window.clear();
	window.printCenteredLine(_messages.get(kMsgTempleWelcome));
	if (menu) {
		window.printCenteredLine(_messages.get(kMsgTempleMenu));
	} else {
		window.printCenteredLine(_messages.get(kMsgTempleWho));
		window.printCenteredLine(_messages.get(kMsgTempleLeave));
	}

	// The list lies over the lower part of the temple's window
	drawLettered(patients);
}

void TownScreens::drawTempleDonation(int64 amount) {
	TextWindow window = templeWindow();
	window.clear();
	window.PRINTSTR(_messages.get(kMsgDonation));
	window.PRINTSTR(Common::String::format("%lld", (long long)amount));
	window.newLine();
	window.newLine();
	window.printCenteredLine(_messages.get(kMsgWhoWillTithe));
	window.printCenteredLine(_messages.get(kMsgTitheLeave));
}

void TownScreens::drawTempleRitual(uint steps) {
	TextWindow window = templeWindow();
	window.clear();
	for (uint i = 0; i < steps && i < 4; ++i)
		window.PRINTSTR(_messages.get(kMsgMurmur + i));
}

void TownScreens::drawTempleSay(uint message, const Common::String &name) {
	TextWindow window = templeWindow();
	window.MVCURSOR(0, 5);
	window.printCenteredLine("* " + substCaret(_messages.get(message), name) + " *");
}

TextWindow TownScreens::shopWindow() {
	return TextWindow(_screen, Common::Rect(0, 2, 40, 16), true);
}

void TownScreens::drawShopWho() {
	TextWindow window = shopWindow();
	window.clear();
	window.printCenteredLine(_messages.get(kMsgShopTitle));
	window.newLine();
	window.printCenteredLine(_messages.get(kMsgShopWho));
	window.printCenteredLine(_messages.get(kMsgShopLeave));
}

void TownScreens::drawShopMenu(uint member, Menu &menu) {
	const Character &c = _party.member(member);
	TextWindow window = shopWindow();
	window.clear();

	window.PRINTSTR(substCaret(_messages.get(kMsgShopWelcome), c.name));
	window.newLine();
	window.PRINTSTR(_messages.get(kMsgShopYouHave));
	window.PRINTSTR(Common::String::format("%lld", (long long)c.gold));
	window.PRINTSTR(_messages.get(kMsgShopGold));
	window.newLine();
	window.newLine();
	menu.print(window, _messages.get(kMsgShopMenu));
}

void TownScreens::drawShopCatalog(uint member, const Shop &shop, Menu *menu) {
	const Character &c = _party.member(member);
	TextWindow window = shopWindow();
	window.clear();

	for (int line = 0; line < Shop::kCatalogLines; ++line) {
		const int id = shop._lines[line];
		window.MVCURSOR(0, line);
		window.printInt(line + 1, 1);
		window.PRINTCHR(')');
		window.PRINTSTR(_messages.get(ItemList::nameMessage(id, true)));
		if (_rules.isBlockMaze()) {
			drawShopLineWizardry5(window, c, _items[id], line);
			continue;
		}
		window.MVCURSOR(18, line);
		printLong(window, _items[id].price);
		if (!_items[id].usableBy(c))
			window.PRINTSTR(_messages.get(kMsgUseless));
	}

	window.MVCURSOR(0, 7);
	window.PRINTSTR(Common::String::format("%lld", (long long)c.gold));
	window.PRINTSTR(_messages.get(kMsgGoldLeft));

	if (menu) {
		window.MVCURSOR(0, 10);
		menu->print(window, _messages.get(kMsgCatalogMenu));
	}
}

void TownScreens::drawShopLineWizardry5(TextWindow &window, const Character &c, const Item &item, int line) {
	enum {
		kPriceEnd = 27,
		kMsgFirstKind = 2259,   // WEAPON ... MISC. ITEM, with no name for kind 5
		kMsgFirstRange = 585,   // (C), (S), (M), (L)
		kKindWeapon = 0,
		kKindSpecial = 5,
		kKindMisc = 6
	};

	// SHOPS 19: the price ends at column 27, then whether it is of use,
	// and the kind, and for a weapon its range
	const Common::String price = Common::String::format("%lld", (long long)item.price);
	window.MVCURSOR(kPriceEnd - _screen.textWidth(price), line);
	window.PRINTSTR(price);
	if (!item.usableBy(c)) {
		window.PRINTSTR(_messages.get(kMsgUseless));
		return;
	}
	if (item.kind == kKindSpecial)
		return;
	window.PRINTSTR(" " + _messages.get(kMsgFirstKind + item.kind - (item.kind == kKindMisc ? 1 : 0)));
	if (item.kind == kKindWeapon) {
		window.PRINTCHR(' ');
		window.PRINTSTR(_messages.get(kMsgFirstRange + item.range));
	}
}

void TownScreens::drawShopPack(uint member, const Shop &shop, Shop::Service service, bool prompt) {
	const Character &c = _party.member(member);
	TextWindow window = shopWindow();
	window.clear();

	for (int i = 0; i < c.itemCount; ++i) {
		const ItemSlot &slot = c.items[i];
		window.MVCURSOR(0, i);
		window.printInt(i + 1, 1);

		// * equipped, - equipped and cursed, ? not identified, # of no use to
		// this class. Japanese Wizardry I shows no marks here.
		if (_rules.japaneseScreens) {
			window.PRINTSTR(") ");
		} else {
			window.PRINTCHR(')');
			if (slot.equipped)
				window.PRINTCHR(slot.cursed ? '-' : '*');
			else if (!slot.identified)
				window.PRINTCHR('?');
			else
				window.PRINTCHR(_items[slot.id].usableBy(c) ? ' ' : '#');
		}

		window.PRINTSTR(_messages.get(ItemList::nameMessage(slot.id, slot.identified)));
		window.MVCURSOR(19, i);
		printLong(window, shop.servicePrice(service, slot));
	}

	if (prompt) {
		window.MVCURSOR(0, 9);
		window.PRINTSTR(_messages.get(kMsgSell + service));
		window.PRINTSTR(_messages.get(kMsgWhich));
	}
}

void TownScreens::drawShopLine(int row, const Common::String &text, bool centered, bool stars) {
	TextWindow window = shopWindow();
	window.CLRRECT(0, row, window.width(), row + 1);
	window.MVCURSOR(0, row);

	const Common::String line = stars ? "* " + text + " *" : text;
	if (centered)
		window.printCenteredLine(line);
	else
		window.PRINTSTR(line);
}

} // End of namespace Wizardry
