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

#include "wizardry/ui/sheet_screens.h"
#include "wizardry/game/inn.h"
#include "wizardry/game/werdna.h"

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
	kMsgSheetMage = 603,
	kMsgSheetPriest = 604,
	kMsgSheetStrength = 605,     // the labels of the sheet follow, to 618
	kMsgSpellsEquals = 901,
	kMsgBookMage = 902,
	kMsgBookPriest = 903,
	kMsgBookMenu = 904,
	kMsgMageSpells = 905,
	kMsgPriestSpells = 906,
	kMsgSpellNames = 5000        // + spell; a '*' in front starts a spell level
};

void SheetScreens::drawSheetAttributesWizardry5(TextWindow &window, const Character &c) {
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

void SheetScreens::drawSheet(const Character &c) {
	// CAMP 31
	TextWindow window = openWindow(0, row24(4), 40, 17);

	printName(window, c);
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

	if (_rules.isBlockMaze()) {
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
	const int secondColumn = _rules.japaneseScreens ? 18 : 19;
	for (int i = 0; i < c.itemCount; ++i) {
		const ItemSlot &slot = c.items[i];
		if (slot.id < 0 || slot.id >= (int)_items.size())
			continue;

		window.MVCURSOR((i % 2) * secondColumn, i / 2 + 11);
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

void SheetScreens::drawSheetMenu(uint message, Menu &menu) {
	// CAMP 73
	TextWindow window = openWindow(0, row24(21), 40, 4);
	menu.print(window, _messages.get(message));
}

void SheetScreens::drawSheetPopup(const Common::Array<Common::String> &lines, const Common::String *input) {
	TextWindow window = openWindow(13, row24(8), 26, 5);

	for (uint i = 0; i < lines.size(); ++i)
		window.printCenteredLine(lines[i]);
	if (input)
		window.PRINTSTR(*input);
}

void SheetScreens::drawSheetNotice(const Common::String &text) {
	TextWindow window = openWindow(13, row24(8), 26, 5);
	window.MVCURSOR(0, 1);
	window.printCenteredLine("* " + text + " *");
}

void SheetScreens::drawBlackBox(const Character &werdna, const WerdnaSaveGame &game) {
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

	static const uint kHelp[][2] = {
		{ kMsgPutIn, kMsgPutIn + 2 }, { kMsgTakeOut, kMsgTakeOut + 2 }, { kMsgClose, kMsgClose + 1 }
	};
	window.MVCURSOR(0, kHelpRow);
	for (uint i = 0; i < ARRAYSIZE(kHelp); ++i) {
		for (uint msg = kHelp[i][0]; msg <= kHelp[i][1]; ++msg) {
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

void SheetScreens::drawTextPages(uint firstMessage, int y, int height) {
	TextWindow window = openWindow(0, y, 40, height);
	for (uint msg = firstMessage; _messages.contains(msg); ++msg) {
		window.PRINTSTR(_messages.get(msg));
		window.newLine();
	}
}

void SheetScreens::drawMalor(int east, int north, int up, Menu &menu) {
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

void SheetScreens::drawReport(const Common::Array<Common::String> &lines) {
	enum {
		kMsgPressReturn = 250
	};

	TextWindow window = openWindow(1, 7, 38, lines.size() + 4);
	for (uint i = 0; i < lines.size(); ++i)
		window.printCenteredLine(lines[i]);
	window.newLine();
	window.printCenteredLine(_messages.get(kMsgPressReturn));
}

void SheetScreens::drawKandiName(const Common::String &typed) {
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

void SheetScreens::drawEquipChoices(const Character &c, int kindIndex, const Common::Array<uint> &slots, bool prompt) {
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

void SheetScreens::drawEquipCursed() {
	TextWindow window = openWindow(8, 8, 24, 15);
	window.MVCURSOR(0, 4);
	window.printCenteredLine(_messages.get(equipMessageBase() + kMsgCursed));
}

void SheetScreens::drawInvokePower(const Character &c, uint slot) {
	const ItemSlot &item = c.items[slot];

	if (_rules.isBlockMaze()) {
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

void SheetScreens::drawPowerText(const Common::Array<Common::String> &lines) {
	enum {
		kMsgPress = 250
	};

	TextWindow window = openWindow(4, 12, 32, 8);
	for (uint i = 0; i < lines.size(); ++i)
		window.printCenteredLine(lines[i]);
	window.printCenteredLine(_messages.get(kMsgPress));
}

void SheetScreens::drawSpellBooks(const Character &c, Menu &menu) {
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

void SheetScreens::drawSpellList(const Character &c, bool mage) {
	TextWindow window = openWindow(0, 7, 40, 17);
	uint first = mage ? 1 : 22, last = mage ? 21 : 50;
	if (_rules.isBlockMaze()) {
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
			if (!_rules.isBlockMaze() && level == 4) {
				++x;   // as the original has it
			} else if (_rules.isBlockMaze()) {
				// CAMP 46 makes room for the longer names
				if (level == 3 || level == 7)
					++x;
				else if (level == 4)
					x += 2;
			}
			name.deleteChar(0);
		}

		if (_rules.isBlockMaze() ? c.knowsSpellWizardry5(spell) : c.knowsSpell(spell))
			window.PRINTSTR(x, y++, name);
	}

	// The heading sits at the lower right
	const Common::String &title = _messages.get(mage ? kMsgMageSpells : kMsgPriestSpells);
	const Common::String &press = _messages.get(kMsgPressReturn);
	window.PRINTSTR(window.width() - _screen.textWidth(title), 13, title);
	window.PRINTSTR(window.width() - _screen.textWidth(press), 14, press);
}

} // End of namespace Wizardry
