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
#ifndef WIZARDRY_UI_SHEET_SCREENS_H
#define WIZARDRY_UI_SHEET_SCREENS_H

#include "wizardry/game/werdna_save.h"
#include "wizardry/ui/screens.h"

namespace Wizardry {

/**
 * The character sheet, the spell books and equipping
 */
class SheetScreens : public Screens {
private:
	void drawSheetAttributesWizardry5(TextWindow &window, const Character &c);

public:
	using Screens::Screens;
	explicit SheetScreens(const Screens &screens) : Screens(screens) {}

	void drawSheet(const Character &c);
	void drawSheetMenu(uint message, Menu &menu);

	/**
	 * The small window over the sheet that asks for something
	 * @param lines  Centred lines from the top
	 * @param input  Printed after them, at the left; nullptr for none
	 */
	void drawSheetPopup(const Common::Array<Common::String> &lines, const Common::String *input);

	/**
	 * What the sheet says in that window, between asterisks
	 */
	void drawSheetNotice(const Common::String &text);

	/**
	 * Wizardry IV, CAMP 61: Werdna's eight item places at the left, the
	 * nineteen of the black box at the right, and how to use it
	 */
	void drawBlackBox(const Character &werdna, const WerdnaSaveGame &game);

	/**
	 * Wizardry IV, CAMP 60 and 25: the lines of a text from its first to
	 * the first missing message, in a window across the screen
	 */
	void drawTextPages(uint firstMessage, int y = 3, int height = 20);

	/** MALOR in camp: the steps chosen so far, and the menu of steps */
	void drawMalor(int east, int north, int up, Menu &menu);

	/**
	 * Lines centred in a window in the middle, with the prompt to go on
	 * below them; for what KANDI and DUMAPIC tell
	 */
	void drawReport(const Common::Array<Common::String> &lines);

	/**
	 * KANDI asking for a name
	 */
	void drawKandiName(const Common::String &typed);

	/**
	 * The items of one kind to choose from
	 * @param kindIndex  Which of the six kinds, in the order asked
	 * @param slots      Their places in the pack
	 * @param prompt     Whether to ask which one
	 */
	void drawEquipChoices(const Character &c, int kindIndex, const Common::Array<uint> &slots, bool prompt);

	/**
	 * The notice that a cursed item has put itself on
	 */
	void drawEquipCursed();
	void drawInvokePower(const Character &c, uint slot);

	/** In the same window, what an invoked power has to say */
	void drawPowerText(const Common::Array<Common::String> &lines);

	void drawSpellBooks(const Character &c, Menu &menu);

	/**
	 * The spells the character knows, one column for each spell level
	 */
	void drawSpellList(const Character &c, bool mage);
};

} // End of namespace Wizardry

#endif
