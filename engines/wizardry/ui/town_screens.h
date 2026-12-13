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
#ifndef WIZARDRY_UI_TOWN_SCREENS_H
#define WIZARDRY_UI_TOWN_SCREENS_H

#include "wizardry/game/shop.h"
#include "wizardry/ui/screens.h"

namespace Wizardry {

/**
 * The castle and its places, the training grounds and the recovery of a party
 */
class TownScreens : public Screens {
public:
	using Screens::Screens;
	explicit TownScreens(const Screens &screens) : Screens(screens) {}

	void drawEdgeMenu(Menu &menu);
	void drawEnteringMaze();
	void drawTrainingMenu(Menu &menu, const Common::String &options);

	/**
	 * Japanese Wizardry I: the grounds start with the name of a character
	 * to look after or to create
	 */
	void drawTrainingName(const Common::String &typed);
	void drawRoster(bool press = true);

	/**
	 * The line at the top with what is known of the character so far
	 */
	void drawCharacterHeader(const Character &c, int y = 0);
	void drawTrainingPrompt(const Common::String &text);
	void drawTrainingInput(const Common::String &text);

	/**
	 * A lettered list of names taken from consecutive messages
	 */
	void drawTrainingChoices(uint firstMessage, uint count);

	/**
	 * Sharing out the bonus points
	 * @param cursor    The attribute the pointer is at
	 * @param eligible  For each of the eight classes, whether it is open
	 * @param help      Whether to show the two lines on the keys to use
	 */
	void drawTrainingPoints(const int16 *attributes, int bonus, int cursor, const bool *eligible, bool help);

	void drawCastleMenu(Menu &menu);

	void drawTavernMenu(Menu &menu);
	/**
	 * @param available  Roster numbers behind the letters A, B, ...;
	 *                   kNobody leaves a gap
	 */
	void drawTavernAdd(const Common::Array<uint> &available);
	void drawTavernRemove();

	/**
	 * The tavern asking for the password of the character behind a letter
	 * @param typed  Number of marks to show for what was typed
	 */
	void drawTavernPassword(const Common::Array<uint> &available, uint letter, uint typed);

	void drawInnWho();
	void drawInnRooms(uint member);
	void drawInnResting(uint member);
	void drawInnNapping(uint member);
	void drawInnResult(const Common::Array<Common::String> &lines);

	void drawEditMenu(Menu &menu);

	/**
	 * A line in the main window
	 */
	void drawMainLine(int row, const Common::String &text, bool centered, int x = 0);

	/**
	 * The classes a character could change to, lettered by class
	 */
	void drawClassChoices(const bool *open);
	void drawNoClassOpen();

	void drawUtilities(Menu &menu);

	/**
	 * Change name: the characters lettered to choose from; then, with one
	 * chosen, the old name and the new one being typed; or what came of it
	 */
	void drawRename(const Common::Array<uint> &listed, const Character *chosen, const Common::String &typed,
		const Common::String &said);

	/**
	 * The characters a party left in the maze can be restarted with
	 * @param marks  Wizardry V: a mark for each, in place of its ')'
	 */
	void drawRestart(const Common::Array<uint> &out, const Common::String &marks = Common::String());

	/**
	 * Move characters: lines of explanation, and a list lettered from A,
	 * in one column, or in two of ten when the entries are short. A
	 * marked entry shows a '*' after its letter.
	 */
	void drawMoveCharacters(const Common::Array<Common::String> &prompt,
		const Common::Array<Common::String> &listed, const Common::Array<bool> &marked);
	/** Wizardry V (GAMEUTIL 2): the warning before characters are moved */
	void drawMoveWarning();

	/**
	 * The window of the temple, as it is, to print into
	 */
	TextWindow templeWindow();
	/** @param menu  Wizardry V: its H)ELP/N)EXT PAGE/L)EAVE line in place of the question */
	void drawTempleChoose(const Common::Array<Common::String> &patients, bool menu = false);
	void drawTempleDonation(int64 amount);

	/**
	 * @param steps  How far the ritual has got: 1 "murmur" to 4 "invoke"
	 */
	void drawTempleRitual(uint steps);

	/**
	 * A line between asterisks in the temple, with a name put into it
	 */
	void drawTempleSay(uint message, const Common::String &name);

	/**
	 * The window of the trading post, as it is, to print into
	 */
	TextWindow shopWindow();
	void drawShopWho();
	void drawShopMenu(uint member, Menu &menu);

	/**
	 * The six catalogue lines for a member, with the gold left below
	 * @param menu  Receives the menu under the catalogue, unless it is nullptr
	 */
	void drawShopCatalog(uint member, const Shop &shop, Menu *menu);

	/** Wizardry V's price and kind after a catalogue name */
	void drawShopLineWizardry5(TextWindow &window, const Character &c, const Item &item, int line);

	/**
	 * The member's pack with the price of a service for each item
	 * @param prompt  Whether to ask which item
	 */
	void drawShopPack(uint member, const Shop &shop, Shop::Service service, bool prompt);

	/**
	 * A line in the trading post
	 * @param stars  Whether to put it between asterisks, as its notices are
	 */
	void drawShopLine(int row, const Common::String &text, bool centered, bool stars);
};

} // End of namespace Wizardry

#endif
