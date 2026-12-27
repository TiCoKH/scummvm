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

/** The character sheet, the spell books and equipping */
class SheetScreens : public Screens {
private:
	void drawSheetAttributesWizardry5(TextWindow &window, const Character &c);

public:
	using Screens::Screens;
	explicit SheetScreens(const Screens &screens) : Screens(screens) {}

	void drawSheet(const Character &c);
	void drawSheetMenu(uint message, Menu &menu);

	/** @p input is printed after the lines; nullptr for none */
	void drawSheetPopup(const Common::Array<Common::String> &lines, const Common::String *input);

	void drawSheetNotice(const Common::String &text);

	/** Wizardry IV, CAMP 61 */
	void drawBlackBox(const Character &werdna, const WerdnaSaveGame &game);

	/** Wizardry IV, CAMP 60 and 25: up to the first missing message */
	void drawTextPages(uint firstMessage, int y = 3, int height = 20);

	/** MALOR in camp: the steps chosen so far, and the menu of steps */
	void drawMalor(int east, int north, int up, Menu &menu);

	/** For what KANDI and DUMAPIC tell */
	void drawReport(const Common::Array<Common::String> &lines);

	void drawKandiName(const Common::String &typed);

	/** @p slots are the places in the pack */
	void drawEquipChoices(const Character &c, int kindIndex, const Common::Array<uint> &slots, bool prompt);

	void drawEquipCursed();
	void drawInvokePower(const Character &c, uint slot);

	/** In the same window, what an invoked power has to say */
	void drawPowerText(const Common::Array<Common::String> &lines);

	void drawSpellBooks(const Character &c, Menu &menu);

	void drawSpellList(const Character &c, bool mage);
};

} // End of namespace Wizardry

#endif
