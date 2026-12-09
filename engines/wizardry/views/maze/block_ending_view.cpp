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

#include "wizardry/views/maze/block_ending_view.h"
#include "wizardry/data/globals.h"
#include "wizardry/game/block_spells.h"
#include "wizardry/game/inn.h"
#include "wizardry/game/maze.h"
#include "wizardry/ui/maze_screens.h"
#include "wizardry/views/views.h"
#include "wizardry/wizardry.h"

namespace Wizardry {
namespace InMaze {

enum {
	kMsgEnding = 80,       // up to "!END!", then PRESS ~ TO RECEIVE THY REWARD!
	kMsgHaveAbriel = 100,  // two lines
	kMsgScribe = 102,      // '^' the name
	kMsgYesNo = 103
};

void BlockEndingView::askNext() {
	// SHOPS 47: only the first who says yes gets it
	Party &party = _G(party);
	while (_next < _members.size()) {
		const uint r = _members[_next++];
		const Character &c = party.rosterEntry(r);
		if ((c.classType == kClassMage || c.classType == kClassBishop) &&
				!c.knowsSpellWizardry5(BlockSpells::kAbriel)) {
			_asked = r;
			_state = kAsk;
			redraw();
			return;
		}
	}
	g_events->replaceView(&views()._townCastle, true);
}

void BlockEndingView::drawBackground(Screens &screens) {
	// Everything is drawn in drawTown()
}

void BlockEndingView::drawTown(Screens &screens) {
	MazeScreens mazeScreens(screens);

	const MessageData &messages = _G(messages);
	Common::Array<Common::String> ask;
	if (_state == kAsk) {
		ask.push_back(messages.get(kMsgHaveAbriel));
		ask.push_back(messages.get(kMsgHaveAbriel + 1));
		ask.push_back(substCaret(messages.get(kMsgScribe), _G(party).rosterEntry(_asked).name));
	}
	mazeScreens.drawBlockEnding(_lines, _prompt, ask);
}

void BlockEndingView::choose(int result, uint16 ascii) {
	if (_state == kText) {
		if (ascii == kKeyReturn)
			askNext();
		return;
	}

	const Common::String &keys = _G(messages).get(kMsgYesNo);
	if (keys.size() < 2)
		return;
	if (ascii == (byte)keys[0]) {
		_G(party).rosterEntry(_asked).learnSpellWizardry5(BlockSpells::kAbriel);
		g_events->replaceView(&views()._townCastle, true);
	} else if (ascii == (byte)keys[1]) {
		askNext();
	}
}

void BlockEndingView::backToTown() {
	Party &party = _G(party);

	// Everyone who came back, in the party's order
	Common::Array<uint> members;
	members.resize(party.size());
	for (uint r = 0; r < party.rosterSize(); ++r) {
		const int m = party.memberIndexOf(r);
		if (m >= 0)
			members[m] = r;
	}

	if (!Maze::returnToTown(party, Maze::kGoalSorn)) {
		g_events->replaceView(&views()._townCastle, true);
		return;
	}

	BlockEndingView *view = &views()._blockEnding;
	const MessageData &messages = _G(messages);
	view->_lines.clear();
	uint id = kMsgEnding;
	for (; messages.contains(id) && messages.get(id) != "!END!"; ++id)
		view->_lines.push_back(messages.get(id));
	view->_prompt = messages.get(id + 1);
	view->_members = members;
	view->_next = 0;
	view->_state = kText;
	g_events->replaceView(view, true);
}

} // End of namespace InMaze
} // End of namespace Wizardry
