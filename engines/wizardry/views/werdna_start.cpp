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
#include "wizardry/ui/title_screens.h"
#include "wizardry/views/maze/werdna_maze_view.h"
#include "wizardry/views/town/town_view.h"
#include "wizardry/views/views.h"

namespace Wizardry {

enum {
	kChoicePlay = 0,
	kChoiceLeave = 1,
	kChoiceMove = 2,

	// The story shows pictures 41 to 44 side by side; the ghost of
	// Trebor 45 to 48
	kStoryPicture = 41,
	kGhostPicture = 45,
	kStoryPictures = 4,

	kMsgAwaken = 520,       // the story, from the top
	kMsgRegain = 530,       // up to the bottom
	kMsgNightmares = 510,   // "OH NO!!!  THE NIGHTMARES AND THE"

	// The ghost shows for four pauses of 40 timer ticks
	kGhostFrames = kFrameRate * 4 * 40 / 18,

	// ENTERING shows while the level loads: 2.4 seconds on the PC-98
	kEnteringFrames = kFrameRate * 24 / 10,

	kKeyReturn = 13,
	kKeyEscape = 27,

	kMsgMoveFrom = 7,
	kMsgMoveTo = 8,
	kMsgPlayWhich = 503,
	kMsgSaveWhich = 505
};

void WerdnaStart::quitExpedition() {
	WerdnaStart *view = &views()._werdnaStart;
	view->_arrival = kArriveSaving;
	g_events->replaceView(&views()._werdnaStart, true);
}

void WerdnaStart::nightmares(bool caught) {
	WerdnaStart *view = &views()._werdnaStart;
	view->_arrival = caught ? kArriveCaught : kArriveDead;
	g_events->replaceView(&views()._werdnaStart, true);
}

WerdnaSaveGame WerdnaStart::currentGame() {
	// SHOPS 7: what the engine models goes over the save game played
	Party &party = _G(party);
	WerdnaSaveGame game = _G(werdnaGame);
	if (party.size())
		game.setWerdna(party.member(0));
	game.setPlace(_G(mazeState));
	game.setGroups(party.summoned());
	game.setLevelState(InMaze::WerdnaMazeView::levelState());
	const InMaze::MazeView *maze = &views()._werdnaMaze;
	game.setWindows(maze->windowsShown(), maze->partyShown());
	return game;
}

void WerdnaStart::resume(const WerdnaSaveGame &game, const Werdna::Visit &visit) {
	WerdnaStart *view = &views()._werdnaStart;
	view->_game = game;
	view->_visit = visit;
	view->_keepExplored = true;
	view->_arrival = kArriveResume;
	if (g_events->focusedView())
		g_events->replaceView(&views()._werdnaStart, true);
}

bool WerdnaStart::msgFocus(const FocusMessage &msg) {
	const Arrival arrival = _arrival;
	_arrival = kArriveMenu;
	_pictures.clear();
	cancelDelay();

	switch (arrival) {
	case kArriveSaving:
		_state = kSaveWhich;
		break;
	case kArriveCaught:
		// SHOPS 2: the ghost stands where Werdna is
		loadPictures(kGhostPicture);
		_state = kGhostPictures;
		delayFrames(kGhostFrames);
		break;
	case kArriveDead:
		showNightmares();
		break;
	case kArriveResume:
		_state = kEntering;
		delayFrames(kEnteringFrames);
		break;
	default:
		_state = kMenu;
		break;
	}

	return TileView::msgFocus(msg);
}

void WerdnaStart::loadPictures(int first) {
	_pictures.clear();
	for (int i = 0; i < kStoryPictures; ++i) {
		TileImage image;
		_G(pictures).load(first + i, image);
		_pictures.push_back(image);
	}
}

void WerdnaStart::showNightmares() {
	loadPictures(kStoryPicture);
	_state = kNightmares;
	redraw();
}

int WerdnaStart::slotKey(uint16 ascii) {
	return (ascii >= '1' && ascii < '1' + WerdnaSaveFile::kSlots) ? ascii - '0' : 0;
}

void WerdnaStart::showMenu() {
	_state = kMenu;
	redraw();
}

void WerdnaStart::choose(int result) {
	switch (result) {
	case kChoicePlay:
		_state = kWhichGame;
		redraw();
		break;

	case kChoiceLeave:
		replaceView(&views()._title);
		break;

	case kChoiceMove:
		_state = kMoveFrom;
		redraw();
		break;

	default:
		break;
	}
}

void WerdnaStart::play(int slot) {
	WerdnaSaveFile file;
	file.open();
	if (!file.read(slot, _game) || _game.isNewGame()) {
		newGame();
		return;
	}

	_state = kEntering;
	delayFrames(kEnteringFrames);
	redraw();
}

void WerdnaStart::save(int slot) {
	const WerdnaSaveGame game = currentGame();
	WerdnaSaveFile file;
	file.open();
	if (!file.write(slot, game))
		warning("Could not write the Wizardry IV save games");
	_G(werdnaGame) = game;
}

void WerdnaStart::newGame() {
	_game = WerdnaSaveGame::newGame();
	loadPictures(kStoryPicture);
	_state = kStory;
	redraw();
}

void WerdnaStart::enterMaze() {
	// SHOPS 7: Werdna as saved, or waking in his tomb. The levels come
	// fresh from the scenario.
	Common::Array<Character> roster;
	roster.push_back(_game.werdna());
	_G(party).setRoster(roster);
	_G(party).add(0);
	_G(party).setSummoned(_game.groups());
	_G(mazeLevels).clear();
	if (!_keepExplored)
		_G(explored).clear();
	_keepExplored = false;
	_G(werdnaGame) = _game;
	// Global 30: the T)IME delay, 1 in a new game
	_G(messageDelay) = _game.global(30);

	const Werdna::Visit visit = _visit;
	_visit = Werdna::Visit();
	if (visit.known)
		InMaze::WerdnaMazeView::enterWerdna(_game.place(), _game.windowsShown(), _game.partyShown(), visit);
	else
		InMaze::WerdnaMazeView::enterWerdna(_game.place(), _game.windowsShown(), _game.partyShown());
}

void WerdnaStart::drawTiles(TextWindow &window) {
	TitleScreens screens(_G(tiles), _G(messages), _G(party), _G(items), _G(rules));
	_menu = Menu();

	switch (_state) {
	case kMenu:
		screens.drawWerdnaWelcome(_menu);
		break;

	case kWhichGame:
	case kMoveFrom:
	case kMoveTo: {
		// The question covers the menu, which takes no keys meanwhile
		Menu covered;
		screens.drawWerdnaWelcome(covered);
		if (_state == kWhichGame)
			screens.drawWerdnaQuestion(2, kMsgPlayWhich, 2);
		else
			screens.drawWerdnaQuestion(10, _state == kMoveFrom ? kMsgMoveFrom : kMsgMoveTo, 1);
		break;
	}

	case kSaveWhich:
		screens.drawWerdnaBlank();
		screens.drawWerdnaQuestion(2, kMsgSaveWhich, 2);
		break;

	case kStory:
		screens.drawWerdnaStory(_pictures, kMsgAwaken, kMsgRegain);
		break;

	case kGhostPictures:
		screens.drawWerdnaStory(_pictures, 0, 0);
		break;

	case kNightmares:
		screens.drawWerdnaStory(_pictures, 0, kMsgNightmares);
		break;

	case kEntering:
		screens.drawWerdnaEntering();
		break;
	}
}

void WerdnaStart::timeout() {
	if (_state == kEntering)
		enterMaze();
	else if (_state == kGhostPictures)
		showNightmares();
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
		if (ascii == kKeyReturn)
			newGame();
		else if (slotKey(ascii))
			play(slotKey(ascii));
		else if (ascii == kKeyEscape)
			showMenu();
		break;

	case kSaveWhich:
		// SHOPS 19: RETURN does not save; ESC goes back to the maze
		if (slotKey(ascii)) {
			save(slotKey(ascii));
			showMenu();
		} else if (ascii == kKeyReturn) {
			showMenu();
		} else if (ascii == kKeyEscape) {
			// 19 = 5: RUNNER starts again, as it was left
			const InMaze::MazeView *maze = &views()._werdnaMaze;
			InMaze::WerdnaMazeView::enterWerdna(_G(mazeState), maze->windowsShown(), maze->partyShown());
		}
		break;

	case kMoveFrom:
		// SHOPS 14 without its changes of diskette
		if (slotKey(ascii)) {
			_moveFrom = slotKey(ascii);
			_state = kMoveTo;
			redraw();
		} else if (ascii == kKeyReturn || ascii == kKeyEscape) {
			showMenu();
		}
		break;

	case kMoveTo:
		if (slotKey(ascii)) {
			WerdnaSaveFile file;
			file.open();
			if (!file.move(_moveFrom, slotKey(ascii)))
				warning("Could not write the Wizardry IV save games");
			showMenu();
		} else if (ascii == kKeyReturn || ascii == kKeyEscape) {
			showMenu();
		}
		break;

	case kStory:
		if (ascii == kKeyReturn) {
			_state = kEntering;
			delayFrames(kEnteringFrames);
			redraw();
		}
		break;

	case kNightmares:
		// PRESS ~ TO BEGIN ANEW
		if (ascii == kKeyReturn)
			showMenu();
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
