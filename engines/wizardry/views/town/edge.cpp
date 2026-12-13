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

#include "wizardry/views/town/edge.h"
#include "wizardry/ui/town_screens.h"
#include "wizardry/views/maze/block_maze_view.h"
#include "wizardry/views/maze/maze_view.h"
#include "wizardry/views/views.h"
#include "wizardry/wizardry.h"

namespace Wizardry {
namespace Town {

// Results of "T)RAINING/M)AZE/C)ASTLE/U)TILITIES/L)EAVE GAME"
enum EdgeChoice {
	kTraining,
	kMaze,
	kCastle,
	kUtilities,
	kLeaveGame
};

bool Edge::msgFocus(const FocusMessage &msg) {
	_entering = false;
	return TownView::msgFocus(msg);
}

void Edge::drawTown(Screens &screens) {
	TownScreens townScreens(screens);

	if (_entering)
		townScreens.drawEnteringMaze();
	else
		townScreens.drawEdgeMenu(_menu);
}

void Edge::choose(int result, uint16 ascii) {
	Party &party = _G(party);

	// On the way into the maze
	if (_entering)
		return;

	switch (result) {
	case kTraining:
		party.disband();
		replaceView(&views()._townTraining);
		break;

	case kMaze:
		// Nobody to send in: the menu just stays, as in the original
		if (!party.size())
			break;

		// "ENTERING", shown while the original saved the party
		_entering = true;
		delayFrames(kEnteringFrames);
		redraw();
		break;

	case kCastle:
		close();
		break;

	case kUtilities:
		party.disband();
		replaceView(&views()._townUtilities);
		break;

	case kLeaveGame:
		party.disband();
		g_engine->quitGame();
		break;

	default:
		rejectKey();
		break;
	}
}

void Edge::noticeDone() {
	_entering = false;
}

void Edge::timeout() {
	if (!_entering) {
		TownView::timeout();
		return;
	}

	// The party goes down into camp, as in the original
	_entering = false;
	if (_G(rules).isBlockMaze())
		InMaze::BlockMazeView::enter();
	else
		InMaze::MazeView::enter(nullptr, true);
}

} // End of namespace Town
} // End of namespace Wizardry
