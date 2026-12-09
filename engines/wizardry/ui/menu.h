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

#ifndef WIZARDRY_UI_MENU_H
#define WIZARDRY_UI_MENU_H

#include "common/array.h"
#include "wizardry/gfx/text_window.h"
#include "wizardry/gfx/tile_screen.h"

namespace Wizardry {

/**
 * A menu in one string: "A)DD/R)EMOVE/#)INSPECT/l)EAVE".
 * A lower case letter marks the option RETURN chooses. '#' stands for the party
 * members and takes six places in the numbering of the results.
 * Options in two-byte text (the PlayStation's) get the letters from A
 */
class Menu {
public:
	enum {
		kPartySlots = 6,
		kReturnGlyph = 126
	};

private:
	struct Item {
		byte key;
		int16 col, row;   ///< screen tile where the option starts
		int16 width;
		int16 result;     ///< what choosing the option returns
		bool party;       ///< the '#' option
	};

	Common::Array<Item> _items;
	int _defaultResult = -1;

public:
	static int textWidth(const TileScreen &screen, const Common::String &options);

	void print(TextWindow &window, const Common::String &options);

	bool empty() const { return _items.empty(); }

	/** -1 if the character chooses nothing; RETURN is 13 */
	int choose(uint16 ascii, int partyCount) const;

	/** -1 if there is none, or for the '#' option */
	int chooseAt(int col, int row) const;
};

} // End of namespace Wizardry

#endif
