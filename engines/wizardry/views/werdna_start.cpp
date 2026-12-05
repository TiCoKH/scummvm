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

#include "wizardry/views/werdna_start.h"
#include "wizardry/data/globals.h"
#include "wizardry/game/werdna.h"
#include "wizardry/ui/town_screens.h"
#include "wizardry/views/maze/maze_view.h"
#include "wizardry/views/town/town_view.h"

namespace Wizardry {

enum {
	kChoicePlay = 0,
	kChoiceLeave = 1,
	kChoiceMove = 2,

	// The story shows pictures 41 to 44 side by side
	kStoryPicture = 41,
	kStoryPictures = 4,

	// ENTERING shows while the level loads; a second here
	kEnteringFrames = FRAME_RATE,

	kKeyReturn = 13,
	kKeyEscape = 27
};

bool WerdnaStart::msgFocus(const FocusMessage &msg) {
	_state = kMenu;
	_pictures.clear();
	cancelDelay();
	return TileView::msgFocus(msg);
}

void WerdnaStart::choose(int result) {
	switch (result) {
	case kChoicePlay:
		_state = kWhichGame;
		redraw();
		break;

	case kChoiceLeave:
		replaceView("Title");
		break;

	default:
		break;
	}
}

void WerdnaStart::newGame() {
	_pictures.clear();
	for (int i = 0; i < kStoryPictures; ++i) {
		TileImage image;
		_G(pictures).load(kStoryPicture + i, image);
		_pictures.push_back(image);
	}
	_state = kStory;
	redraw();
}

void WerdnaStart::enterMaze() {
	// SHOPS 7: Werdna wakes in his tomb
	Common::Array<Character> roster;
	roster.push_back(Werdna::create());
	_G(party).setRoster(roster);
	_G(party).add(0);
	_G(mazeLevels).clear();
	_G(explored).clear();
	const MazeState start = Werdna::startPosition();
	InMaze::MazeView::enter(&start);
}

void WerdnaStart::drawTiles(TextWindow &window) {
	TownScreens screens(_G(tiles), _G(messages), _G(party), _G(items));
	_menu = Menu();

	switch (_state) {
	case kMenu:
		screens.drawWerdnaWelcome(_menu);
		break;

	case kWhichGame: {
		// The question covers the menu, which takes no keys meanwhile
		Menu covered;
		screens.drawWerdnaWelcome(covered);
		screens.drawWerdnaWhichGame();
		break;
	}

	case kStory:
		screens.drawWerdnaStory(_pictures);
		break;

	case kEntering:
		screens.drawWerdnaEntering();
		break;
	}
}

void WerdnaStart::timeout() {
	if (_state == kEntering)
		enterMaze();
	else
		TileView::timeout();
}

bool WerdnaStart::msgKeypress(const KeypressMessage &msg) {
	const uint16 ascii = Town::TownView::keyToAscii(msg);

	switch (_state) {
	case kMenu:
		choose(_menu.choose(ascii, 0));
		break;

	case kWhichGame:
		// SHOPS 11: RETURN is a new game, ESC goes back to the menu
		if (ascii == kKeyReturn) {
			newGame();
		} else if (ascii == kKeyEscape) {
			_state = kMenu;
			redraw();
		}
		break;

	case kStory:
		if (ascii == kKeyReturn) {
			_state = kEntering;
			delayFrames(kEnteringFrames);
			redraw();
		}
		break;

	default:
		break;
	}

	return true;
}

bool WerdnaStart::msgMouseDown(const MouseDownMessage &msg) {
	if (msg._button != MouseMessage::MB_LEFT)
		return true;

	if (_state == kMenu) {
		const int col = msg._pos.x / _G(renderer).tileWidth();
		const int row = msg._pos.y / _G(renderer).tileHeight();
		choose(_menu.chooseAt(col, row));
	} else if (_state == kStory) {
		_state = kEntering;
		delayFrames(kEnteringFrames);
		redraw();
	}

	return true;
}

} // End of namespace Wizardry
