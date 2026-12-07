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

#ifndef WIZARDRY_VIEWS_MAZE_BLOCK_ENDING_VIEW_H
#define WIZARDRY_VIEWS_MAZE_BLOCK_ENDING_VIEW_H

#include "wizardry/views/town/town_view.h"

namespace Wizardry {
namespace InMaze {

/**
 * Wizardry V (SHOPS 46, 47): the way back to the castle, and the ending
 * when the Sorn's item 131 is brought along
 */
class BlockEndingView : public Town::TownView {
private:
	enum State {
		kText,   ///< the ending, until RETURN
		kAsk     ///< ABRIEL into a spellbook, Y or N
	};

	Common::Array<Common::String> _lines;
	Common::String _prompt;
	Common::Array<uint> _members;   ///< roster numbers of the party as it came back
	uint _next = 0;                 ///< who of _members is asked next
	uint _asked = 0;                ///< roster number of who is asked
	State _state = kText;

	/** The next mage or bishop without ABRIEL is asked, or it is the castle */
	void askNext();

protected:
	void drawBackground(TownScreens &screens) override;
	void drawTown(TownScreens &screens) override;
	void choose(int result, uint16 ascii) override;

public:
	BlockEndingView() : TownView("BlockEnding") {}

	/** SHOPS 46: the party comes back to the castle */
	static void backToTown();
};

} // End of namespace InMaze
} // End of namespace Wizardry

#endif
