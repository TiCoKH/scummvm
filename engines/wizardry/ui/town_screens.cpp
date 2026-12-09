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

#include "wizardry/game/inn.h"
#include "wizardry/game/monsters.h"
#include "wizardry/game/training.h"
#include "wizardry/ui/block_view_drawer.h"
#include "wizardry/ui/maze_view.h"
#include "wizardry/ui/town_screens.h"

namespace Wizardry {

// Message numbers of Wizardry I
enum {
	kMsgInvoke1 = 251,
	kMsgInvoke2 = 252,
	kMsgInvokeYesNo = 253,
	kMsgEquipWhich = 256,
	kMsgEquipNone = 257,
	kMsgSelectKind = 258,
	kMsgKindNames = 259,         // weapon, armor, shield, helm, gauntlets, misc. item
	kMsgCursed = 265,
	kMsgReordering = 266,
	kMsgEventPress = 101,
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
	kMsgTrainingMenu = 334,
	kMsgArmorClassLow = 400,     // "LO"
	kMsgEntering = 500,
	kMsgSheetMage = 603,
	kMsgSheetPriest = 604,
	kMsgSheetStrength = 605,     // the labels of the sheet follow, to 618
	kMsgEnteringName = 501,
	kMsgEdgeMenu = 502,
	kMsgCamp = 652,
	kMsgCampMenu = 653,
	kMsgButtonsHere = 710,
	kMsgMarkedThrough = 711,
	kMsgPressOne = 712,
	kMsgMazeCommands = 717,
	kMsgWhoWill = 800,
	kMsgChestReturn = 801,
	kMsgChest = 825,
	kMsgChestMenu = 826,
	kMsgPressReturn = 900,
	kMsgOptionsOf = 1027,
	kMsgSpellsEquals = 901,
	kMsgBookMage = 902,
	kMsgBookPriest = 903,
	kMsgBookMenu = 904,
	kMsgMageSpells = 905,
	kMsgPriestSpells = 906,
	kMsgSpellNames = 5000,       // + spell; a '*' in front starts a spell level
	kMsgRaceNames = 9999,        // + race
	kMsgAttributeNames = 10020,  // + attribute
	kMsgPoison = 401,
	kMsgPartyHeader = 402,
	kMsgCastle = 403,
	kMsgCastleMenu1 = 404,
	kMsgCastleMenu2 = 405,
	kMsgLetterSelects = 406,
	kMsgEnterPassword = 410,
	kMsgInn = 417,
	kMsgWhoWillStay = 418,
	kMsgInnReturnToLeave = 419,
	kMsgWelcome = 420,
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
	kMsgReturnToLeave = 414,
	kMsgTavern = 415,
	kMsgTavernMenu = 416,
	kMsgAlignmentNames = 10009,  // + alignment
	kMsgClassNames = 10030,      // + class
	kMsgStatusNames = 10040,     // + status
	kMsgPentagramGlows = 120,
	kMsgGateOpens = 121,
	kMsgMaySummon = 122,
	kMsgSelectGroups = 123,
	kMsgNextPage = 124,
	kMsgCallForth = 126          // + groups chosen
};

TextWindow TownScreens::openWindow(int x, int y, int width, int height) {
	TextWindow window(_screen, Common::Rect(x, y, x + width, y + height), true);
	window.clear();
	return window;
}

void TownScreens::drawCampBackground(bool withParty) {
	_screen.clear();
	openWindow(1, 1, 38, 22);
	drawCampHeading();

	if (withParty)
		drawParty();
}

void TownScreens::drawCampHeading() {
	const Common::String &title = _messages.get(kMsgCamp);
	TextWindow heading(_screen, TextWindow::centeredBounds(_screen.textWidth(title) - 1, 0, 3), true);
	heading.clear();
	heading.PRINTSTR(title);
}

void TownScreens::drawCampMenu(Menu &menu) {
	const Common::String &options = _messages.get(kMsgCampMenu);

	TextWindow window(_screen, TextWindow::centeredBounds(Menu::textWidth(options), 4, 6), true);
	window.clear();
	menu.print(window, options);
}

void TownScreens::drawReorder(const Common::Array<uint> &chosen, bool asking) {
	TextWindow window = openWindow(8, 4, 24, 10);
	window.printCenteredLine(_messages.get(kMsgReordering));

	for (uint i = 0; i < _party.size(); ++i) {
		window.MVCURSOR(0, i + 2);
		window.printInt(i + 1, 1);
		window.PRINTCHR(')');

		if (i < chosen.size()) {
			window.PRINTCHR(' ');
			window.PRINTSTR(_party.member(chosen[i]).name);
		} else if (i == chosen.size() && asking) {
			window.PRINTCHR('>');
		}
	}
}

void TownScreens::drawBackground(bool withParty) {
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

void TownScreens::drawParty() {
	// RUNNER 1
	TextWindow window = openWindow(0, row24(16), 40, 9);
	window.PRINTSTR(0, 0, _messages.get(kMsgPartyHeader));

	for (uint i = 0; i < _party.size(); ++i)
		printPartyLine(window, i);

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
}

void TownScreens::printPartyLine(TextWindow &window, uint index) {
	const Character &c = _party.member(index);

	window.MVCURSOR(0, index + 1);
	window.printInt(index + 1, 1);
	window.PRINTCHR(' ');
	window.PRINTSTR(c.name);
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
	window.PRINTCHR(' ');

	if (c.status != kStatusOk)
		window.PRINTSTR(_messages.get(kMsgStatusNames + c.status).substr(0, 6));
	else if (c.poison)
		window.PRINTSTR(_messages.get(kMsgPoison));
	else
		window.printInt(c.hpMax, 4);
}

void TownScreens::drawNotice(const Common::String &text) {
	TextWindow window(_screen, TextWindow::centeredBounds(_screen.textWidth(text), 9, 3), true);
	window.clear();
	window.printCenteredLine(text);
}

void TownScreens::drawCastleMenu(Menu &menu) {
	const Common::String options = _messages.get(kMsgCastleMenu1) + _messages.get(kMsgCastleMenu2);

	TextWindow window(_screen, TextWindow::centeredBounds(Menu::textWidth(options), 4, 7), true);
	window.clear();
	menu.print(window, options);
}

void TownScreens::drawTavernMenu(Menu &menu) {
	const Common::String &title = _messages.get(kMsgTavern);
	const Common::String &options = _messages.get(kMsgTavernMenu);
	const int width = MAX<int>(_screen.textWidth(title) + 1, Menu::textWidth(options));

	TextWindow window(_screen, TextWindow::centeredBounds(width, 4, 9), true);
	window.clear();
	window.printCenteredLine(title);
	window.newLine();
	menu.print(window, options);
}

void TownScreens::drawLettered(const Common::Array<uint> &rosterNumbers) {
	Common::Array<Common::String> names;
	for (uint i = 0; i < rosterNumbers.size(); ++i)
		names.push_back(rosterNumbers[i] == kNobody ? "" : _party.rosterEntry(rosterNumbers[i]).name);
	drawLettered(names);
}

void TownScreens::drawLettered(const Common::Array<Common::String> &names) {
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

void TownScreens::printLong(TextWindow &window, int64 value) {
	// Right-justified in twelve columns
	window.PRINTSTR(Common::String::format("%12lld", (long long)value));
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

void TownScreens::drawPopup(const Common::String &text, int y) {
	TextWindow window(_screen, TextWindow::centeredBounds(_screen.textWidth(text), y, 3), true);
	window.clear();
	window.printCenteredLine(text);
}

void TownScreens::drawEdgeMenu(Menu &menu) {
	const Common::String &options = _messages.get(kMsgEdgeMenu);

	TextWindow window(_screen, TextWindow::centeredBounds(Menu::textWidth(options), 4, 7), true);
	window.clear();
	menu.print(window, options);
}

void TownScreens::drawEnteringMaze() {
	TextWindow window = openWindow(0, 10, 40, 4);
	window.printCenteredLine(_messages.get(kMsgEntering));
	window.printCenteredLine(_messages.get(kMsgEnteringName));
}

void TownScreens::drawTrainingBackground() {
	_screen.clear();
	openWindow(1, 1, 38, 22);
}

void TownScreens::drawTrainingMenu(Menu &menu, const Common::String &options) {
	const Common::String &title = _messages.get(kMsgTrainingGrounds);
	TextWindow heading(_screen, TextWindow::centeredBounds(_screen.textWidth(title) - 1, 0, 3), true);
	heading.clear();
	heading.PRINTSTR(title);

	TextWindow window(_screen, TextWindow::centeredBounds(Menu::textWidth(options), 8, 6), true);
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
		stats.PRINTSTR(MAX<int>(8 - (int)name.size(), 0), row, name);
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

	TextWindow window(_screen, TextWindow::centeredBounds(Menu::textWidth(options), 8, 7), true);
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

void TownScreens::drawSheetAttributesWizardry5(TextWindow &window, const Character &c) {
	// CAMP 9: one run of text, as in Wizardry I, with SWIM in place of
	// the level, MARKS and RIP after piety, and agility with the hit points
	enum {
		kMsgSwim = 607,
		kMsgMarks = 660,
		kMsgRip = 661
	};

	window.MVCURSOR(0, 2);
	window.PRINTSTR(_messages.get(kMsgSheetStrength));
	window.printInt(c.attributes[kStrength], 3);
	window.PRINTSTR(_messages.get(kMsgSheetStrength + 1));    // gold
	printLong(window, c.gold);
	window.PRINTSTR(_messages.get(kMsgSwim));
	window.printInt((c.swimSkill + c.attributes[kAgility]) / 10, 3);

	window.MVCURSOR(0, 3);
	window.PRINTSTR(_messages.get(kMsgSheetStrength + 3));    // I.Q.
	window.printInt(c.attributes[kIQ], 3);
	window.PRINTSTR(_messages.get(kMsgSheetStrength + 4));    // E.P.
	printLong(window, c.experience);
	window.PRINTSTR(_messages.get(kMsgSheetStrength + 5));    // age
	window.printInt(c.age / 52, 3);

	window.MVCURSOR(0, 4);
	window.PRINTSTR(_messages.get(kMsgSheetStrength + 6));    // piety
	window.printInt(c.attributes[kPiety], 3);
	window.PRINTSTR(_messages.get(kMsgMarks));
	printLong(window, c.marks);
	window.PRINTSTR(_messages.get(kMsgRip));
	window.printInt(c.deaths, 3);

	window.MVCURSOR(0, 5);
	window.PRINTSTR(_messages.get(kMsgSheetStrength + 7));    // vitality
	window.printInt(c.attributes[kVitality], 3);

	// The armour class less global 47, which is 0 in town
	window.MVCURSOR(0, 6);
	window.PRINTSTR(_messages.get(kMsgSheetStrength + 10));   // agility
	window.printInt(c.attributes[kAgility], 3);
	window.PRINTSTR(_messages.get(kMsgSheetStrength + 8));    // H.P.
	window.printInt(c.hp, 5);
	window.PRINTCHR('/');
	window.printInt(c.hpMax, 4);
	window.PRINTSTR(_messages.get(kMsgSheetStrength + 9));    // A.C.
	window.printInt(c.armorClass, 3);

	window.MVCURSOR(0, 7);
	window.PRINTSTR(_messages.get(kMsgSheetStrength + 11));   // luck
	window.printInt(c.attributes[kLuck], 3);
	window.PRINTSTR(_messages.get(kMsgSheetStrength + 12));   // status
	window.PRINTSTR(_messages.get(kMsgStatusNames + c.status));
	if (c.poison > 0)
		window.PRINTSTR(_messages.get(kMsgSheetStrength + 13));
}

void TownScreens::drawSheet(const Character &c) {
	// CAMP 31
	TextWindow window = openWindow(0, row24(4), 40, 17);

	window.PRINTSTR(c.name);
	window.PRINTSTR(" L");
	window.printInt(c.level, 3);
	window.PRINTCHR(' ');
	window.PRINTSTR(_messages.get(kMsgAlignmentNames + c.alignment).substr(0, 1));
	window.PRINTCHR('-');
	window.PRINTSTR(_messages.get(kMsgClassNames + c.classType).substr(0, 3));
	window.PRINTCHR(' ');
	window.PRINTSTR(_messages.get(kMsgRaceNames + c.race));
	window.PRINTCHR(' ');
	for (int bit = 0; bit < 16; ++bit) {
		if (c.honors & (1 << bit))
			window.PRINTCHR(kHonorMarks[bit]);
	}

	if (_wizardry5) {
		drawSheetAttributesWizardry5(window, c);
	} else {
		// Three columns: an attribute, then gold, experience, hit points and
		// status, then level, age and armour class. The original prints this
		// as one run of text that wraps at the edge of the window.
		uint label = kMsgSheetStrength;

		window.MVCURSOR(0, 2);
		window.PRINTSTR(_messages.get(label++));           // strength
		window.printInt(c.attributes[kStrength], 3);
		window.PRINTSTR(_messages.get(label++));           // gold
		printLong(window, c.gold);
		window.PRINTSTR(_messages.get(label++));           // level
		window.printInt(c.level, 4);

		window.MVCURSOR(0, 3);
		window.PRINTSTR(_messages.get(label++));           // IQ
		window.printInt(c.attributes[kIQ], 3);
		window.PRINTSTR(_messages.get(label++));           // experience
		printLong(window, c.experience);
		window.PRINTSTR(_messages.get(label++));           // age, in years
		window.printInt(c.age / 52, 4);

		window.MVCURSOR(0, 4);
		window.PRINTSTR(_messages.get(label++));           // piety
		window.printInt(c.attributes[kPiety], 3);

		window.MVCURSOR(0, 5);
		window.PRINTSTR(_messages.get(label++));           // vitality
		window.printInt(c.attributes[kVitality], 3);
		window.PRINTSTR(_messages.get(label++));           // hit points
		window.printInt(c.hp, 5);
		window.PRINTCHR('/');
		window.printInt(c.hpMax, 4);
		window.PRINTSTR(_messages.get(label++));           // armour class
		window.printInt(c.armorClass, 3);

		window.MVCURSOR(0, 6);
		window.PRINTSTR(_messages.get(label++));           // agility
		window.printInt(c.attributes[kAgility], 3);

		window.MVCURSOR(0, 7);
		window.PRINTSTR(_messages.get(label++));           // luck
		window.printInt(c.attributes[kLuck], 3);
		window.PRINTSTR(_messages.get(label++));           // status
		window.PRINTSTR(_messages.get(kMsgStatusNames + c.status));
		if (c.poison > 0)
			window.PRINTSTR(_messages.get(label));
	}

	// Spells that can still be cast, by spell level
	window.MVCURSOR(0, 9);
	window.PRINTSTR(_messages.get(kMsgSheetMage));
	for (int i = 0; i < 7; ++i) {
		window.printInt(c.mageSlots[i], 1);
		if (i < 6)
			window.PRINTCHR('/');
	}
	window.PRINTSTR(_messages.get(kMsgSheetPriest));
	for (int i = 0; i < 7; ++i) {
		window.printInt(c.priestSlots[i], 1);
		if (i < 6)
			window.PRINTCHR('/');
	}

	// The pack in two columns.
	// * equipped, - equipped and cursed, ? not identified, # of no use to this class
	for (int i = 0; i < c.itemCount; ++i) {
		const ItemSlot &slot = c.items[i];
		if (slot.id < 0 || slot.id >= (int)_items.size())
			continue;

		window.MVCURSOR((i % 2) * 19, i / 2 + 11);
		window.printInt(i + 1, 1);
		window.PRINTCHR(')');
		if (slot.equipped)
			window.PRINTCHR(_items[slot.id].cursed ? '-' : '*');
		else if (!slot.identified)
			window.PRINTCHR('?');
		else
			window.PRINTCHR(_items[slot.id].usableBy(c) ? ' ' : '#');
		window.PRINTSTR(_messages.get(ItemList::nameMessage(slot.id, slot.identified)));
	}
}

void TownScreens::drawSheetMenu(uint message, Menu &menu) {
	// CAMP 73
	TextWindow window = openWindow(0, row24(21), 40, 4);
	menu.print(window, _messages.get(message));
}

void TownScreens::drawSheetPopup(const Common::Array<Common::String> &lines, const Common::String *input) {
	TextWindow window = openWindow(13, row24(8), 26, 5);

	for (uint i = 0; i < lines.size(); ++i)
		window.printCenteredLine(lines[i]);
	if (input)
		window.PRINTSTR(*input);
}

void TownScreens::drawSheetNotice(const Common::String &text) {
	TextWindow window = openWindow(13, row24(8), 26, 5);
	window.MVCURSOR(0, 1);
	window.printCenteredLine("* " + text + " *");
}

void TownScreens::drawBlackBox(const Character &werdna, const WerdnaSaveGame &game) {
	enum {
		kMsgPutIn = 280,
		kMsgTakeOut = 283,
		kMsgClose = 286,
		kHelpRow = 9,
		kPlacesColumn = 19
	};
	const Common::String blank(' ', 16);

	TextWindow window = openWindow(0, row24(4), 40, 21);
	for (int slot = 0; slot < Werdna::kBoxSlots; ++slot) {
		const ItemSlot &s = werdna.items[slot];
		window.MVCURSOR(0, slot);
		window.PRINTSTR(Common::String::format("%d)", slot + 1));
		if (s.id == 0) {
			window.PRINTSTR(blank);
			continue;
		}
		window.PRINTSTR(s.cursed ? "-" : (s.equipped ? "*" : " "));
		window.PRINTSTR(_messages.get(ItemList::nameMessage(s.id, true)));
	}

	static const uint HELP[][2] = {
		{ kMsgPutIn, kMsgPutIn + 2 }, { kMsgTakeOut, kMsgTakeOut + 2 }, { kMsgClose, kMsgClose + 1 }
	};
	window.MVCURSOR(0, kHelpRow);
	for (uint i = 0; i < ARRAYSIZE(HELP); ++i) {
		for (uint msg = HELP[i][0]; msg <= HELP[i][1]; ++msg) {
			window.PRINTSTR(_messages.get(msg));
			window.newLine();
		}
	}

	for (uint place = 1; place <= WerdnaSaveGame::kBoxPlaces; ++place) {
		window.MVCURSOR(kPlacesColumn, place - 1);
		window.PRINTSTR(Common::String::format("%c) ", 'A' + place - 1));
		const int id = game.boxItem(place);
		window.PRINTSTR(id == 0 ? blank : _messages.get(ItemList::nameMessage(id, true)));
	}
}

void TownScreens::drawTextPages(uint firstMessage, int y, int height) {
	TextWindow window = openWindow(0, y, 40, height);
	for (uint msg = firstMessage; _messages.contains(msg); ++msg) {
		window.PRINTSTR(_messages.get(msg));
		window.newLine();
	}
}

void TownScreens::drawMaze(const MazeLevel &level, const MazeState &state, bool windows, bool party,
		uint16 arrow, int markX, int markY, bool *markSeen) {
	_screen.clear();

	TextWindow view = openWindow(1, 1, 38, 22);
	MazeViewDrawer drawer(view, level, state, state.lightDuration > 0, _japanese, _dice);
	drawer.setMark(markX, markY);
	drawer.draw();
	if (markSeen)
		*markSeen = drawer.markSeen();

	// Two by two glyphs in the middle, as the original shows a move
	if (arrow) {
		for (int row = 9; row <= 10; ++row) {
			view.MVCURSOR(17, row);
			view.PRINTCHR(arrow);
			view.PRINTCHR(arrow);
		}
	}

	if (windows) {
		TextWindow title = openWindow(0, 0, 40, 3);
		title.PRINTSTR(_messages.get(kMsgMazeCommands));

		if (state.rules.scenario == 4)
			drawWerdnaSpells(state);
	}

	if (party)
		drawParty();
}

void TownScreens::drawWerdnaSpells(const MazeState &state) {
	enum {
		kMsgOff = 718,
		kMsgLight = 719    // then PROTECT and IDENTIFY
	};

	// RUNNER 60: only while one of them works
	const int16 left[] = { state.lightDuration, state.acBonus, state.monstersIdentified };
	if (!left[0] && !left[1] && !left[2])
		return;

	TextWindow window = openWindow(14, 2, 12, 5);
	for (uint i = 0; i < ARRAYSIZE(left); ++i)
		window.PRINTSTR(0, i, _messages.get(left[i] > 0 ? kMsgLight + i : kMsgOff));
}

void TownScreens::drawBlockMaze(const BlockMaze &level, const BlockAreas &areas, const BlockMazeState &state,
		bool party, uint16 arrow) {
	enum {
		kMsgLight = 718    // then PROTECT, IDENTIFY and LEVITATE
	};

	_screen.clear();

	TextWindow view = openWindow(1, 1, 38, 22);
	BlockViewDrawer drawer(level, areas, state);
	drawer.draw(view);

	// RUNNER 85: two by two glyphs in the middle, over the view left
	if (arrow) {
		for (int row = 9; row <= 10; ++row) {
			view.MVCURSOR(17, row);
			view.PRINTCHR(arrow);
			view.PRINTCHR(arrow);
		}
	}

	if (!state.windowsOff) {
		TextWindow title = openWindow(0, 0, 40, 3);
		title.PRINTSTR(_messages.get(kMsgMazeCommands));

		// RUNNER 92: only while one of them works
		if (state.light + state.protectTime + state.identify + state.levitate > 0) {
			TextWindow window = openWindow(10, 2, 20, 4);
			const int16 left[] = { state.light, state.protect, state.identify, state.levitate };
			for (uint i = 0; i < ARRAYSIZE(left); ++i) {
				if (left[i] > 0)
					window.PRINTSTR(1 + (i / 2) * 8, i % 2, _messages.get(kMsgLight + i));
			}
		}
	}

	if (party)
		drawParty();
}

void TownScreens::drawBlockPassage(const Common::String &first, const Common::String &second) {
	TextWindow window = openWindow(8, 10, 24, 4);
	const int x = (22 - MAX(_screen.textWidth(first), _screen.textWidth(second))) / 2;
	window.PRINTSTR(x, 0, first);
	window.PRINTSTR(x, 1, second);
}

void TownScreens::drawBlockMenu(const Common::String &title, const Common::String &options, Menu &menu) {
	int rows = 1;
	for (uint i = 0; i < options.size(); ++i)
		rows += options[i] == '/';

	const int half = (Menu::textWidth(options) + 1) / 2;
	TextWindow box = openWindow(18 - half, 3, 4 + half * 2, rows + 4);
	box.MVCURSOR(1, 2);
	menu.print(box, options);

	const int titleHalf = (_screen.textWidth(title) + 1) / 2;
	TextWindow heading = openWindow(19 - titleHalf, 2, 2 + titleHalf * 2, 3);
	heading.PRINTSTR(title);
}

void TownScreens::drawBlockSearch(const Common::String &text, uint dots) {
	enum {
		kWidth = 20
	};

	TextWindow window = openWindow(9, 2, 22, 16);
	window.PRINTSTR(text);
	for (uint i = 0; i < dots; ++i) {
		const uint at = text.size() + i;
		window.MVCURSOR(at % kWidth, at / kWidth);
		window.PRINTCHR('.');
	}
}

void TownScreens::drawBlockText(int rows, const Common::Array<BlockText::Line> &lines, bool prompt) {
	enum {
		kMsgPressReturn = 2101
	};

	TextWindow window = openWindow(0, 0, 40, rows + 2);
	for (uint i = 0; i < lines.size(); ++i)
		window.PRINTSTR(lines[i].x, lines[i].row, lines[i].text);

	if (prompt) {
		const Common::String &text = _messages.get(kMsgPressReturn);
		const int width = _screen.textWidth(text) + 2;
		TextWindow box = openWindow((40 - width) / 2, rows + 1, width, 3);
		box.PRINTSTR(text);
	}
}

void TownScreens::drawBlockPicture(const TileImage &picture, bool party) {
	_screen.addImage(picture, 2 + 15, 2 + 9);
	if (party)
		drawParty();
}

void TownScreens::drawMeetingApproach() {
	enum {
		kMsgApproaches = 11112
	};

	TextWindow window = openWindow(9, 9, 22, 3);
	window.PRINTSTR(_messages.get(kMsgApproaches));
}

void TownScreens::drawMeeting(const Common::String &name, const Common::String &gang, const Common::String *rows,
		bool prompt, Menu *options) {
	enum {
		kMsgPressReturn = 2101,
		kMsgOptionsTitle = 11111,
		kMsgOptions = 11050,
		kRows = 4
	};

	// The window of what is said lies over the one of who is met
	TextWindow who = openWindow(0, 0, 40, 6);
	who.PRINTSTR(0, 0, name);
	if (!gang.empty())
		who.PRINTSTR(0, 1, gang);

	const int top = gang.empty() ? 2 : 3;
	TextWindow said = openWindow(0, top, 40, kRows + 2);
	if (options) {
		said.PRINTSTR(0, 0, _messages.get(kMsgOptionsTitle));
		said.MVCURSOR(0, 1);
		options->print(said, _messages.get(kMsgOptions));
		return;
	}
	for (uint i = 0; i < kRows; ++i)
		said.PRINTSTR(0, i, rows[i]);

	// ROLLER 9, WIZARDRY 56: over the window's lower edge
	if (prompt) {
		const Common::String &text = _messages.get(kMsgPressReturn);
		const int half = (_screen.textWidth(text) + 2) / 2;
		TextWindow box = openWindow(19 - half, top + kRows + 1, 2 * half + 2, 3);
		box.PRINTSTR(text);
	}
}

void TownScreens::drawMeetingWho(int option) {
	enum {
		kMsgWhoWill = 800,     // '^' stands for what is done
		kMsgToLeave = 801,
		kMsgDeeds = 11129
	};

	const Common::String &format = _messages.get(kMsgWhoWill);
	const Common::String &deed = _messages.get(kMsgDeeds + option);
	Common::String text;
	for (uint i = 0; i < format.size(); ++i) {
		if (format[i] == '^')
			text += deed;
		else
			text += format[i];
	}

	const int half = (_screen.textWidth(text) + 1) / 2;
	TextWindow window = openWindow(18 - half, 13, 4 + 2 * half, 4);
	window.PRINTSTR(0, 0, text);
	window.PRINTSTR(0, 1, _messages.get(kMsgToLeave));
}

void TownScreens::drawMeetingList(const Common::Array<Common::String> &lines, const Common::String &question,
		bool yesNo) {
	enum {
		kMsgToLeave = 801
	};

	// Without LINES.24 (global 2580)
	TextWindow list = openWindow(3, 13, 34, 12);
	for (uint i = 0; i < lines.size(); ++i)
		list.PRINTSTR(0, i + 1, lines[i]);

	const int half = (_screen.textWidth(question) + 1) / 2;
	if (yesNo) {
		TextWindow ask = openWindow(18 - half, 10, 4 + 2 * half, 5);
		ask.PRINTSTR(0, 1, question);
	} else {
		TextWindow ask = openWindow(18 - half, 10, 4 + 2 * half, 4);
		ask.PRINTSTR(0, 0, question);
		ask.PRINTSTR(0, 1, _messages.get(kMsgToLeave));
	}
}

void TownScreens::drawBlockAsk(const Common::Array<Common::String> &lines, const Common::String *typed, int top) {
	enum {
		kTypedX = 5
	};

	const int rows = lines.size() + (typed ? 1 : 0);
	TextWindow window = openWindow(0, top, 40, rows + 2);
	for (uint i = 0; i < lines.size(); ++i)
		window.PRINTSTR(0, i, lines[i]);
	if (typed)
		window.PRINTSTR(kTypedX, lines.size(), *typed);
}

void TownScreens::drawBlockChoice(const Common::Array<Common::String> &lines,
		const Common::Array<Common::String> &options, uint32 chosen) {
	enum {
		kMsgOption = 953,   // '^' stands for the letter, '$' for the option
		kOptionsX = 2,
		kOptionsY = 4,
		kStarX = 1
	};

	TextWindow window = openWindow(0, 0, 40, lines.size() + 2);
	for (uint i = 0; i < lines.size(); ++i)
		window.PRINTSTR(0, i, lines[i]);

	int width = 0;
	for (uint i = 0; i < options.size(); ++i)
		width = MAX<int>(width, options[i].size());
	TextWindow list = openWindow(kOptionsX, kOptionsY, width + 6, options.size() + 2);
	const Common::String &format = _messages.get(kMsgOption);
	for (uint i = 0; i < options.size(); ++i) {
		Common::String line;
		for (uint j = 0; j < format.size(); ++j) {
			if (format[j] == '^')
				line += (char)('A' + i);
			else if (format[j] == '$')
				line += options[i];
			else
				line += format[j];
		}
		if ((chosen >> i) & 1)
			line.setChar('*', kStarX);
		list.PRINTSTR(0, i, line);
	}
}

void TownScreens::drawBlockEnding(const Common::Array<Common::String> &lines,
		const Common::String &prompt, const Common::Array<Common::String> &ask) {
	enum {
		kPromptRow = 19
	};

	_screen.clear();
	TextWindow window = openWindow(1, 1, 38, 22);
	for (uint i = 0; i < lines.size(); ++i)
		window.printCenteredLine(lines[i]);
	window.MVCURSOR(0, kPromptRow);
	window.printCenteredLine(prompt);

	if (ask.empty())
		return;
	TextWindow question = openWindow(3, 14, 34, 6);
	for (uint i = 0; i < ask.size(); ++i)
		question.printCenteredLine(ask[i]);
}

void TownScreens::drawBlockWho(const Common::String &action) {
	enum {
		kMsgWho = 800,
		kMsgReturnToLeave = 801
	};

	Common::String text;
	const Common::String &who = _messages.get(kMsgWho);
	for (uint i = 0; i < who.size(); ++i) {
		if (who[i] == '^')
			text += action;
		else
			text += who[i];
	}

	const int half = (_screen.textWidth(text) + 1) / 2;
	TextWindow window = openWindow(18 - half, 8, 4 + half * 2, 5);
	window.PRINTSTR(text);
	window.newLine();
	window.printCenteredLine(_messages.get(kMsgReturnToLeave));
}

void TownScreens::drawMazePopup(const Common::String &text, const Common::String &second) {
	const int width = MAX(_screen.textWidth(text), _screen.textWidth(second));
	const int half = (width + 1) / 2;
	const int rows = second.empty() ? 1 : 2;

	TextWindow window = openWindow(19 - half, 10, half * 2 + 2, rows + 2);
	window.PRINTSTR(text);
	if (!second.empty())
		window.PRINTSTR(0, 1, second);
}

TextWindow TownScreens::battleWindow() {
	return TextWindow(_screen, Common::Rect(0, 5, 40, 11), true);
}

void TownScreens::drawUsableItems(const Character &c, const Common::Array<uint> &slots) {
	if (slots.empty())
		return;

	TextWindow window = openWindow(9, 13, 22, 10);
	for (uint i = 0; i < slots.size(); ++i) {
		const ItemSlot &slot = c.items[slots[i]];
		window.printInt(slots[i] + 1, 1);
		window.PRINTSTR(") ");
		window.PRINTSTR(_messages.get(ItemList::nameMessage(slot.id, slot.identified)));
		window.newLine();
	}
}

void TownScreens::drawDelay(const Common::String &typed) {
	enum {
		kMsgDelay = 716
	};

	TextWindow window = openWindow(0, 10, 40, 3);
	window.PRINTSTR(_messages.get(kMsgDelay));
	window.PRINTSTR(typed);
}

void TownScreens::drawMalor(int east, int north, int up, Menu &menu) {
	enum {
		kMsgTitle = 207,
		kMsgSteps = 208,
		kMsgMenu = 209
	};

	TextWindow window = openWindow(0, 7, 40, 6);
	// Wizardry V has them 2000 on
	const uint base = equipMessageBase();
	window.printCenteredLine(_messages.get(base + kMsgTitle));
	window.newLine();
	window.PRINTSTR(_messages.get(base + kMsgSteps));
	window.PRINTSTR(8, 2, Common::String::format("%4d", east));
	window.PRINTSTR(22, 2, Common::String::format("%4d", north));
	window.PRINTSTR(33, 2, Common::String::format("%4d", up));

	TextWindow steps = openWindow(5, 12, 12, 10);
	menu.print(steps, _messages.get(base + kMsgMenu));
}

void TownScreens::drawBoons(const Common::Array<int> &boons) {
	enum {
		kMsgWhichBoon = 1064,
		kMsgFirstBoon = 1065
	};

	TextWindow window = openWindow(0, 9, 40, 8);
	window.printCenteredLine(_messages.get(kMsgWhichBoon));
	window.newLine();
	for (uint i = 0; i < boons.size(); ++i) {
		window.printInt(i + 1, 1);
		window.PRINTSTR(") ");
		window.PRINTSTR(_messages.get(kMsgFirstBoon + boons[i]));
		window.newLine();
	}
}

void TownScreens::drawSpellPick(const Character &c, const Common::Array<int> &spells,
		uint title, uint leave) {
	enum {
		kCountColumn = 21
	};

	const int n = spells.size();
	TextWindow window = openWindow(7, 9 - (n + 1) / 2, 26, n + 6);
	window.printCenteredLine(_messages.get(title));

	for (int i = 0; i < n; ++i) {
		const int spell = spells[i];
		const int level = Spells::level(spell);
		const int left = Spells::isMage(spell) ? c.mageSlots[level - 1] : c.priestSlots[level - 1];

		Common::String line = Common::String::format("%c) ", 'A' + i) + Spells::name(_messages, spell);
		while (line.size() < kCountColumn)
			line += ' ';
		line += Common::String::format("(%d)", left);
		window.PRINTSTR(0, i + 2, line);
	}

	window.PRINTSTR(0, n + 3, "");
	window.printCenteredLine(_messages.get(leave));
}

void TownScreens::drawBattle(const Battle &battle, const TileImage *picture) {
	_screen.clear();
	openWindow(1, 1, 38, 22);

	// The picture sits in the middle of the main window, below the text
	if (picture && !picture->empty())
		_screen.addImage(*picture, 2 + 15, 2 + 9);

	TextWindow enemies = openWindow(2, 0, 36, 6);
	for (int g = 1; g < Battle::kGroupCount; ++g) {
		if (battle.group(g).aliveCount <= 0)
			continue;

		int able = 0;
		const Common::String line = battle.groupLine(g, able);
		enemies.printInt(g, 1);
		enemies.PRINTSTR(") ");
		enemies.PRINTSTR(line);
		enemies.MVCURSOR(enemies.width() - 6, enemies.cursorY());
		enemies.PRINTSTR(" (");
		enemies.printInt(able, 1);
		enemies.PRINTCHR(')');
		enemies.newLine();
	}

	battleWindow().clear();
	drawParty();
}

void TownScreens::drawBlockBattle(const BlockBattle &battle, const TileImage *picture) {
	_screen.clear();
	openWindow(1, 1, 38, 22);
	if (picture && !picture->empty())
		_screen.addImage(*picture, 2 + 15, 2 + 9);

	// CUTIL 43
	TextWindow groups = openWindow(0, 0, 40, 6);
	for (int g = 1; g < BlockBattle::kGroups; ++g) {
		if (battle.group(g).alive <= 0)
			continue;

		int able = 0;
		const Common::String line = battle.groupLine(g, able);
		groups.printInt(g, 1);
		groups.PRINTSTR(") ");
		groups.PRINTSTR(line);
		groups.MVCURSOR(groups.width() - 6, groups.cursorY());
		groups.PRINTSTR(" (");
		groups.printInt(able, 1);
		groups.PRINTCHR(')');
		groups.newLine();
	}

	// CUTIL 47: the summoned, in a window of their own
	const Common::String allies = battle.alliesLine();
	if (!allies.empty()) {
		TextWindow window = openWindow(9, 14, 22, 3);
		window.PRINTSTR(allies);
	}

	battleWindow().clear();
	drawParty();
}

void TownScreens::drawWerdnaBattle(const WerdnaBattle &battle, const Common::Array<TileImage> &pictures,
		bool ordersChosen) {
	enum {
		kMsgArmorClass = 1039,
		kMsgWerdnaName = 1041,
		kMsgWerdnaArmorClassLow = 1006,
		kMsgPoison = 1005,
		kMsgHawkwindArmorClass = 25154,
		kOrderColumn = 32
	};

	_screen.clear();
	openWindow(1, 1, 38, 22);
	// CINIT 21: the same places as the title's creatures
	const int count = MIN<int>(pictures.size(), 4);
	for (int i = 0; i < count; ++i) {
		if (!pictures[i].empty())
			_screen.addImage(pictures[i], 2 + titlePictureColumn(count, i), 2 + 9);
	}

	TextWindow enemies = openWindow(2, 0, 36, 6);
	for (int g = 1; g < WerdnaBattle::kGroupCount; ++g) {
		const WerdnaBattle::Group &group = battle.group(g);
		if (group.aliveCount <= 0)
			continue;

		enemies.printInt(g, 1);
		enemies.PRINTSTR(") ");

		if (group.monsterId >= 0) {
			int able = 0;
			enemies.PRINTSTR(battle.groupLine(g, able));
			enemies.MVCURSOR(enemies.width() - 6, enemies.cursorY());
			enemies.PRINTSTR(" (");
			enemies.printInt(able, 1);
			enemies.PRINTCHR(')');
			enemies.newLine();
			continue;
		}

		// Werdna himself, with his armour class and hit points
		const Character &w = _party.member(0);
		const WerdnaBattle::Fighter &f = battle.werdnaFighter();
		enemies.PRINTSTR(_messages.get(kMsgWerdnaName));
		while (enemies.cursorX() < enemies.width() - 17)
			enemies.PRINTCHR('.');
		enemies.PRINTSTR(_messages.get(kMsgArmorClass));
		const int ac = w.armorClass - f.acModifier;
		if (ac > -10)
			enemies.printInt(ac, 2);
		else
			enemies.PRINTSTR(_messages.get(kMsgWerdnaArmorClassLow));
		enemies.PRINTSTR("  ");
		if (f.status == kStatusOk) {
			enemies.printInt(MAX<int>(f.hp, 0), 3);
			enemies.PRINTCHR(w.poison > 0 ? '-' : (w.poison < 0 ? '+' : '/'));
			enemies.printInt(w.hpMax, 3);
		} else {
			enemies.PRINTSTR(_messages.get(kMsgStatusNames + f.status).substr(0, 6));
		}
		enemies.newLine();
	}

	battleWindow().clear();

	// The adventurers, with the armour class they fight with
	TextWindow window = openWindow(0, 16, 40, 9);
	window.PRINTSTR(0, 0, _messages.get(kMsgPartyHeader));
	for (uint i = 0; i < battle.adventurerCount(); ++i) {
		const WerdnaBattle::Adventurer &a = battle.adventurer(i);
		const Character &c = a.c;
		const WerdnaBattle::Fighter &f = battle.adventurerFighter(i);
		// Those who got away leave an empty line
		if (f.status == kStatusLost)
			continue;

		window.MVCURSOR(0, i + 1);
		window.printInt(i + 1, 1);
		window.PRINTCHR(' ');
		window.PRINTSTR(c.name);
		while (window.cursorX() < 18)
			window.PRINTCHR(' ');
		window.PRINTSTR(_messages.get(kMsgAlignmentNames + c.alignment).substr(0, 1));
		window.PRINTCHR('-');
		window.PRINTSTR(_messages.get(kMsgClassNames + c.classType).substr(0, 3));
		window.PRINTCHR(' ');

		const int ac = c.age - f.acModifier;
		if (a.number == WerdnaBattle::kCharHawkwind)
			window.PRINTSTR(_messages.get(kMsgHawkwindArmorClass));
		else if (ac < -9)
			window.PRINTSTR(_messages.get(kMsgArmorClassLow));
		else
			window.printInt(ac, 2);

		// CUTIL 51: a minus when poison outweighs healing
		window.printInt(MAX<int>(f.hp, 0), 5);
		window.PRINTCHR(c.healPoints - c.poison < 0 && f.status < kStatusDead ? '-' : ' ');
		if (f.status != kStatusOk)
			window.PRINTSTR(_messages.get(kMsgStatusNames + f.status).substr(0, 6));
		else if (c.poison != 0)
			window.PRINTSTR(_messages.get(kMsgPoison));
		else
			window.printInt(c.hpMax, 4);

		// CUTIL 4, 39: over the last column, for the round
		Common::String order;
		if (ordersChosen)
			order = battle.orderText(i);
		else if (f.status == kStatusOk)
			order = "??????";
		if (!order.empty()) {
			while (order.size() < 6)
				order += ' ';
			window.PRINTSTR(kOrderColumn, i + 1, order.substr(0, window.width() - kOrderColumn));
		}
	}
}

void TownScreens::drawBattleOptions(const Character &c, const Common::String &options, Menu &menu) {
	int rows = 1;
	for (uint i = 0; i < options.size(); ++i)
		rows += options[i] == '/';

	const Common::String title = c.name + _messages.get(kMsgOptionsOf);
	const int width = MAX<int>(_screen.textWidth(title), Menu::textWidth(options));

	TextWindow window(_screen, TextWindow::centeredBounds(width, 8, rows + 4), true);
	window.clear();
	window.printCenteredLine(title);
	window.newLine();
	menu.print(window, options);
}

TextWindow TownScreens::chestWindow() {
	return TextWindow(_screen, Common::Rect(0, 2, 40, 8), true);
}

void TownScreens::drawChest(Menu &menu) {
	TextWindow window = chestWindow();
	window.clear();
	window.printCenteredLine(_messages.get(kMsgChest));
	window.MVCURSOR(0, 2);
	menu.print(window, _messages.get(kMsgChestMenu));
}

void TownScreens::drawChestWho(uint deed) {
	TextWindow window = chestWindow();
	window.clear();
	window.printCenteredLine(_messages.get(kMsgChest));
	window.MVCURSOR(0, 2);
	window.printCenteredLine(substCaret(_messages.get(kMsgWhoWill), _messages.get(deed)));
	window.printCenteredLine(_messages.get(kMsgChestReturn));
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
	const uint base = _wizardry5 ? 5 : kMsgTitle;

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

	const Common::String &title = _messages.get(_wizardry5 ? kMsgTitle5 : kMsgTitle);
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
		list.PRINTSTR(Common::String(listed[i].c_str(), MIN<uint>(listed[i].size(), width)));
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

	const Common::String &title = _messages.get(_wizardry5 ? kMsgTitle5 : kMsgTitle);
	TextWindow heading(_screen, TextWindow::centeredBounds(_screen.textWidth(title) - 1, 0, 3), true);
	heading.clear();
	heading.PRINTSTR(title);

	const uint menuMessage = _wizardry5 ? kMsgMenu5 : kMsgMenu;
	const Common::String options = _messages.get(menuMessage) + _messages.get(menuMessage + 1);
	TextWindow window(_screen, TextWindow::centeredBounds(Menu::textWidth(options), 8, 6), true);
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

	const uint base = _wizardry5 ? kMsgTitle5 : kMsgTitle;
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

void TownScreens::drawInspect(const Common::Array<uint> &found, Menu *menu) {
	enum {
		kMsgFound = 6,
		kMsgNoOne = 7,
		kMsgGetWho = 8,
		kMsgReturnToLeave = 9,
		kMsgMenu = 11
	};

	// Wizardry V letters those found and has the texts 2000 on
	const uint base = equipMessageBase();
	TextWindow window = openWindow(9, 2, 22, 16);
	window.PRINTSTR(_messages.get(base + kMsgFound));

	for (uint i = 0; i < found.size(); ++i) {
		if (found[i] == kNobody)
			continue;
		window.MVCURSOR(0, i + 2);
		if (_wizardry5)
			window.PRINTCHR('A' + i);
		else
			window.printInt(i + 1, 1);
		window.PRINTSTR(") ");
		window.PRINTSTR(_party.rosterEntry(found[i]).name);
	}
	if (found.empty()) {
		window.PRINTSTR(0, 2, _messages.get(base + kMsgNoOne));
		if (_wizardry5)
			return;
	}

	window.MVCURSOR(0, 12);
	if (menu) {
		menu->print(window, _messages.get(base + kMsgMenu));
	} else {
		window.PRINTSTR(_messages.get(base + kMsgGetWho));
		window.PRINTSTR(0, 13, _messages.get(base + kMsgReturnToLeave));
	}
}

void TownScreens::drawReport(const Common::Array<Common::String> &lines) {
	enum {
		kMsgPressReturn = 250
	};

	TextWindow window = openWindow(1, 7, 38, lines.size() + 4);
	for (uint i = 0; i < lines.size(); ++i)
		window.printCenteredLine(lines[i]);
	window.newLine();
	window.printCenteredLine(_messages.get(kMsgPressReturn));
}

void TownScreens::drawKandiName(const Common::String &typed) {
	enum {
		kMsgTitle = 916,
		kMsgFindWhom = 917
	};

	TextWindow window = openWindow(1, 7, 38, 6);
	window.printCenteredLine(_messages.get(kMsgTitle));
	window.newLine();
	window.PRINTSTR(_messages.get(kMsgFindWhom));
	window.PRINTSTR(typed);
}

int TownScreens::titlePictureColumn(int count, int index) {
	static const int8 COLUMNS[4][4] = {
		{ 15, 0, 0, 0 }, { 11, 19, 0, 0 }, { 7, 15, 23, 0 }, { 3, 11, 19, 27 }
	};
	return COLUMNS[CLIP(count, 1, 4) - 1][CLIP(index, 0, 3)];
}

Common::String TownScreens::titleText(uint id) const {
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

void TownScreens::drawTitle(const TileImage *logo, const Common::Array<TileImage> &pictures, int slide) {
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
		if (_japanese) {
			// The PC-98 driver copies whole lines of the screen into the
			// red plane from tile row 2: the logo's place across is in its
			// data, and the frame, in another plane, shows through
			TextWindow screen(_screen, Common::Rect(TileScreen::kCols, TileScreen::kRows), false);
			screen.showImage(*logo, 0, 2, true);
		} else {
			main.showImage(*logo, 0, 0);
		}
	}

	main.MVCURSOR(0, 7);
	main.printCenteredLine(titleText(kMsgWelcome));
	drawTitlePictures(main, pictures, slide);

	TextWindow choices = openWindow(0, 18, 40, 7);
	choices.printCenteredLine(titleText(kMsgFirstLine));
	choices.printCenteredLine(titleText(kMsgFirstLine + 1));
	choices.MVCURSOR(0, 3);
	choices.printCenteredLine(titleText(kMsgChoices));
	choices.printCenteredLine(titleText(kMsgChoices + 1));
}

void TownScreens::drawWerdnaTitle(const Common::Array<TileImage> &pictures, int slide) {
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

void TownScreens::drawBlockTitle(BlockTitlePage page, const TileImage &picture) {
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

void TownScreens::drawTitlePictures(TextWindow &main, const Common::Array<TileImage> &pictures, int slide) {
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

void TownScreens::drawWerdnaWelcome(Menu &menu) {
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
	TextWindow window(_screen, TextWindow::centeredBounds(Menu::textWidth(options), 0, 5), true);
	window.clear();
	menu.print(window, options);
}

void TownScreens::drawWerdnaQuestion(int row, uint firstMessage, uint lines) {
	TextWindow window = openWindow(0, row, 40, 2 + lines);
	for (uint i = 0; i < lines; ++i)
		window.printCenteredLine(_messages.get(firstMessage + i));
}

void TownScreens::drawWerdnaBlank() {
	_screen.clear();
	openWindow(1, 1, 38, 22);
}

void TownScreens::drawWerdnaStory(const Common::Array<TileImage> &pictures, uint top, uint bottom) {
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

void TownScreens::drawWerdnaCaught() {
	enum {
		kMsgGhost = 2506,   // "THE GHOST OF TREBOR APPEARS"
		kLines = 3
	};

	TextWindow window = openWindow(0, 9, 40, 5);
	for (int i = 0; i < kLines; ++i)
		window.PRINTSTR(0, i, _messages.get(kMsgGhost + i));
}

void TownScreens::drawWerdnaCodes(const int64 codes[3]) {
	enum {
		kMsgCodes = 1950,    // "YOUR THREE CODE NUMBERS ARE:", then "PRESS ~ ..."
		kNumberX = 13,
		kNumberWidth = 12
	};

	// SPECIALS 5 with 7: the window from row 9
	TextWindow window = openWindow(0, 9, 40, 9);
	window.PRINTSTR(0, 0, _messages.get(kMsgCodes));
	for (int i = 0; i < 3; ++i) {
		// WIZARDRY 11: right-aligned in 12 places
		Common::String digits;
		int64 value = codes[i];
		do {
			digits.insertChar('0' + (char)(value % 10), 0);
			value /= 10;
		} while (value > 0);
		while (digits.size() < kNumberWidth)
			digits.insertChar(' ', 0);
		window.PRINTSTR(kNumberX, 2 + i, digits);
	}
	window.PRINTSTR(0, 6, _messages.get(kMsgCodes + 1));
}

void TownScreens::drawWerdnaLoading(uint message, int row) {
	_screen.clear();
	openWindow(1, 1, 38, 22);

	const Common::String &text = _messages.get(message);
	const int width = _screen.textWidth(text) + 4;
	TextWindow window = openWindow((40 - width) / 2, row, width, 3);
	window.printCentered(0, text);
}

void TownScreens::drawWerdnaEntering() {
	enum {
		kMsgEntering = 500
	};

	_screen.clear();
	openWindow(1, 1, 38, 22);
	TextWindow window = openWindow(0, 10, 40, 4);
	window.printCenteredLine(_messages.get(kMsgEntering));
	window.printCenteredLine(_messages.get(kMsgEntering + 1));
}

uint TownScreens::drawEventText(const Common::Array<Common::String> &lines, uint first,
		const TileImage *picture, bool press, int pressRow) {
	// Where a fight shows the monsters
	if (picture)
		_screen.addImage(*picture, 2 + 15, 2 + 9);

	// The page ends before a line that starts with '@' or '#', or after
	// 13 lines
	uint end = first;
	while (end < lines.size() && end - first < 13 &&
			!(end > first && (lines[end].hasPrefix("@") || lines[end].hasPrefix("#"))))
		++end;

	// The window is as high as the longest page of the text
	uint longest = 1, run = 0;
	for (uint i = 0; i < lines.size(); ++i) {
		run = (lines[i].hasPrefix("@") || lines[i].hasPrefix("#")) ? 1 : run + 1;
		longest = MAX(longest, run);
	}
	longest = MIN<uint>(longest, 13);

	// SPECIALS 11: a line after '#' is a page of its own, half way down
	int row = 0;
	if (lines.size() > first && lines[first].hasPrefix("#"))
		row = longest / 2;

	TextWindow window = openWindow(0, 0, 40, longest + 2);
	int width = 0;
	for (uint i = first; i < end; ++i, ++row) {
		Common::String line = lines[i];
		if (line.hasPrefix("@") || line.hasPrefix("#"))
			line.deleteChar(0);

		int x;
		if (line.hasPrefix("$")) {
			// At the left; a line under it lines up with a full line
			line.deleteChar(0);
			x = 0;
			width = window.width();
		} else if (line.hasPrefix("^")) {
			// Under the line before
			line.deleteChar(0);
			x = window.width() / 2 - (width + 1) / 2;
		} else {
			width = _screen.textWidth(line);
			x = window.width() / 2 - (width + 1) / 2;
		}
		window.PRINTSTR(x, row, line);
	}

	if (press)
		drawPopup(_messages.get(kMsgEventPress), pressRow < 0 ? (int)longest + 3 : row24(pressRow));
	return end;
}

void TownScreens::drawEventLine(const Common::String &line, const Common::String &second) {
	TextWindow window = openWindow(0, 0, 40, second.empty() ? 3 : 4);
	window.printCenteredLine(line);
	if (!second.empty())
		window.printCenteredLine(second);
}

void TownScreens::drawEventPrompt(const Common::Array<Common::String> &lines, int y, int inputX,
		const Common::String &input) {
	const int rows = lines.size() + (inputX >= 0 ? 1 : 0);
	TextWindow window = openWindow(0, y, 40, rows + 2);
	for (uint i = 0; i < lines.size(); ++i)
		window.printCenteredLine(lines[i]);
	if (inputX >= 0)
		window.PRINTSTR(inputX, lines.size(), input);
}

void TownScreens::drawElevator(int floors) {
	TextWindow window = openWindow(0, 0, 40, 5);
	window.printCenteredLine(_messages.get(kMsgButtonsHere));
	window.printCenteredLine(substCaret(_messages.get(kMsgMarkedThrough), Common::String((char)('A' + floors - 1))));
	window.printCenteredLine(_messages.get(kMsgPressOne));
}

void TownScreens::drawWerdnaElevator(char first, char second) {
	// 711 has ^ and # for the two buttons
	Common::String marked = _messages.get(kMsgMarkedThrough);
	for (uint i = 0; i < marked.size(); ++i) {
		if (marked[i] == '^')
			marked.setChar(first, i);
		else if (marked[i] == '#')
			marked.setChar(second, i);
	}

	TextWindow window = openWindow(0, 10, 40, 6);
	window.printCenteredLine(_messages.get(kMsgButtonsHere));
	window.printCenteredLine(marked);
	window.newLine();
	window.printCenteredLine(_messages.get(kMsgPressOne));
}

void TownScreens::drawSummon(const Common::Array<uint> &chosen, uint page, uint pages, uint monsterCount) {
	// SPECIALS 27 and 29
	enum {
		kListRow = 5,
		kPromptRow = 12,
		kGroups = 3,
		kPerPage = 12
	};

	TextWindow window = openWindow(0, 0, 40, kPromptRow + 4);
	window.printCenteredLine(_messages.get(kMsgPentagramGlows));
	window.printCenteredLine(_messages.get(kMsgGateOpens));
	window.MVCURSOR(0, 3);
	window.printCenteredLine(_messages.get(kMsgCallForth + MIN<uint>(chosen.size(), kGroups)));

	for (uint i = 0; i < kPerPage; ++i) {
		const uint id = page * kPerPage + i;
		if (id >= monsterCount)
			break;
		window.MVCURSOR(19 * (i / 6), kListRow + i % 6);
		window.PRINTCHR('A' + i);
		bool isChosen = false;
		for (uint c = 0; c < chosen.size(); ++c)
			isChosen |= chosen[c] == id;
		window.PRINTSTR(isChosen ? "+ " : ") ");
		window.PRINTSTR(_messages.get(MonsterList::nameMessage(id, true, true)));
	}

	window.MVCURSOR(0, kPromptRow);
	window.printCenteredLine(_messages.get(kMsgSelectGroups));
	if (chosen.size() >= kGroups)
		window.printCenteredLine(_messages.get(kMsgMaySummon));
	else if (pages > 1)
		window.printCenteredLine(_messages.get(kMsgNextPage));
}

void TownScreens::drawMainText(const Common::Array<Common::String> &lines) {
	_screen.clear();
	TextWindow window = openWindow(1, 1, 38, 22);
	window.MVCURSOR(0, MAX<int>((window.height() - (int)lines.size()) / 2, 0));
	for (uint i = 0; i < lines.size(); ++i)
		window.printCenteredLine(lines[i]);
}

void TownScreens::drawWerdnaLines(const Common::Array<Common::String> &lines, int height, bool press) {
	TextWindow window = openWindow(0, 0, 40, height);
	for (uint i = 0; i < lines.size(); ++i)
		window.printCenteredLine(lines[i]);
	if (press)
		drawPopup(_messages.get(kMsgEventPress), height + 1);
}

void TownScreens::drawItemChoices(const Character &werdna, const Common::Array<uint> &slots,
		uint firstMessage) {
	TextWindow window = openWindow(4, 11, 32, 13);
	window.printCenteredLine(_messages.get(firstMessage));
	window.printCenteredLine(_messages.get(firstMessage + 1));
	window.newLine();
	for (uint i = 0; i < slots.size(); ++i) {
		window.printInt(i + 1, 1);
		window.PRINTSTR(") ");
		window.PRINTSTR(_messages.get(ItemList::nameMessage(werdna.items[slots[i]].id, true)));
		window.newLine();
	}
}

void TownScreens::drawEquipChoices(const Character &c, int kindIndex, const Common::Array<uint> &slots, bool prompt) {
	TextWindow window = openWindow(8, 8, 24, 15);
	const uint base = equipMessageBase();

	window.printCenteredLine(substCaret(_messages.get(base + kMsgSelectKind),
		_messages.get(base + kMsgKindNames + kindIndex)));
	window.newLine();

	for (uint i = 0; i < slots.size(); ++i) {
		const ItemSlot &slot = c.items[slots[i]];
		window.printInt(i + 1, 1);
		window.PRINTCHR(')');
		// - cursed, ? not identified
		window.PRINTCHR(slot.cursed ? '-' : (slot.identified ? ' ' : '?'));
		window.PRINTSTR(_messages.get(ItemList::nameMessage(slot.id, slot.identified)));
		window.newLine();
	}

	if (prompt) {
		window.MVCURSOR(0, window.cursorY() + 1);
		window.printCenteredLine(_messages.get(base + kMsgEquipWhich));
		window.printCenteredLine(_messages.get(base + kMsgEquipNone));
	}
}

void TownScreens::drawEquipCursed() {
	TextWindow window = openWindow(8, 8, 24, 15);
	window.MVCURSOR(0, 4);
	window.printCenteredLine(_messages.get(equipMessageBase() + kMsgCursed));
}

void TownScreens::drawInvokePower(const Character &c, uint slot) {
	const ItemSlot &item = c.items[slot];

	if (_wizardry5) {
		// UTILITIE 18: the name goes in the third line
		TextWindow window = openWindow(4, 12, 32, 7);
		window.MVCURSOR(0, 1);
		window.printCenteredLine(_messages.get(equipMessageBase() + kMsgInvoke1));
		window.printCenteredLine(_messages.get(equipMessageBase() + kMsgInvoke2));
		window.printCenteredLine(substCaret(_messages.get(equipMessageBase() + kMsgInvokeYesNo),
			_messages.get(ItemList::nameMessage(item.id, item.identified))));
		return;
	}

	TextWindow window = openWindow(4, 12, 32, 8);

	window.printCenteredLine(_messages.get(kMsgInvoke1));
	window.printCenteredLine(substCaret(_messages.get(kMsgInvoke2),
		_messages.get(ItemList::nameMessage(item.id, item.identified))));
	window.newLine();
	window.printCenteredLine(_messages.get(kMsgInvokeYesNo));
}

void TownScreens::drawPowerText(const Common::Array<Common::String> &lines) {
	enum {
		kMsgPress = 250
	};

	TextWindow window = openWindow(4, 12, 32, 8);
	for (uint i = 0; i < lines.size(); ++i)
		window.printCenteredLine(lines[i]);
	window.printCenteredLine(_messages.get(kMsgPress));
}

void TownScreens::drawSpellBooks(const Character &c, Menu &menu) {
	TextWindow window = openWindow(0, 7, 40, 17);

	for (int book = 0; book < 2; ++book) {
		const int16 *slots = book ? c.priestSlots : c.mageSlots;
		window.PRINTSTR(_messages.get(book ? kMsgBookPriest : kMsgBookMage));
		window.PRINTSTR(_messages.get(kMsgSpellsEquals));
		for (int i = 0; i < 7; ++i) {
			if (i)
				window.PRINTCHR('/');
			window.printInt(slots[i], 1);
		}
		window.newLine();
	}

	window.MVCURSOR(8, 4);
	menu.print(window, _messages.get(kMsgBookMenu));
}

void TownScreens::drawSpellList(const Character &c, bool mage) {
	TextWindow window = openWindow(0, 7, 40, 17);
	uint first = mage ? 1 : 22, last = mage ? 21 : 50;
	if (_wizardry5) {
		first = mage ? 1 : 32;
		last = mage ? 31 : 63;
	}

	// Four spell levels side by side, the others below them
	int level = 0, x = 0, y = 0;
	for (uint spell = first; spell <= last; ++spell) {
		Common::String name = _messages.get(kMsgSpellNames + spell);

		if (!name.empty() && name[0] == '*') {
			x = (level % 4) * 9;
			y = (level / 4) * 7;
			++level;
			if (!_wizardry5 && level == 4) {
				++x;   // as the original has it
			} else if (_wizardry5) {
				// CAMP 46 makes room for the longer names
				if (level == 3 || level == 7)
					++x;
				else if (level == 4)
					x += 2;
			}
			name.deleteChar(0);
		}

		if (_wizardry5 ? c.knowsSpellWizardry5(spell) : c.knowsSpell(spell))
			window.PRINTSTR(x, y++, name);
	}

	// The heading sits at the lower right
	const Common::String &title = _messages.get(mage ? kMsgMageSpells : kMsgPriestSpells);
	const Common::String &press = _messages.get(kMsgPressReturn);
	window.PRINTSTR(window.width() - _screen.textWidth(title), 13, title);
	window.PRINTSTR(window.width() - _screen.textWidth(press), 14, press);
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
		if (shop.isWizardry5()) {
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
	window.MVCURSOR(kPriceEnd - price.size(), line);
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
		if (_japanese) {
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
