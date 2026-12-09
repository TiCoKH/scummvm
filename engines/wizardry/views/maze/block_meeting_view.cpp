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

#include "wizardry/views/maze/block_meeting_view.h"
#include "wizardry/data/globals.h"
#include "wizardry/game/block_battle.h"
#include "wizardry/game/maze.h"
#include "wizardry/ui/maze_screens.h"
#include "wizardry/views/maze/block_battle_view.h"
#include "wizardry/views/maze/block_ending_view.h"
#include "wizardry/views/maze/block_maze_view.h"
#include "wizardry/wizardry.h"

namespace Wizardry {
namespace InMaze {

uint BlockMeetingView::EngineDice::roll(uint count) {
	return count ? g_engine->getRandomNumber(count - 1) : 0;
}

void BlockMeetingView::run() {
	BlockMeeting::Output out;
	if (_meeting->next(out)) {
		_shown = out;
		if (out.then == BlockMeeting::Output::kWait) {
			_state = kWait;
		} else {
			_state = kShow;
			_pausesLeft = out.pauses;
			delayFrames(kTickFrames);
		}
		redraw();
		return;
	}

	switch (_meeting->outcome()) {
	case BlockMeeting::kFight: {
		const int monster = _meeting->monster();
		finish();
		close();
		BlockBattleView::start(monster, BlockBattle::kGuardedRoom);
		break;
	}
	case BlockMeeting::kLeave:
		finish();
		BlockMazeView::resume();
		break;
	case BlockMeeting::kCastle:
		finish();
		BlockEndingView::backToTown();
		break;
	default:
		_typed.clear();
		switch (_meeting->asking()) {
		case BlockMeeting::kAskTalk:
			_meeting->promptTalk();
			_state = kTalk;
			break;
		case BlockMeeting::kAskGive:
		case BlockMeeting::kAskBarter:
		case BlockMeeting::kAskTrade:
			_state = kKey;
			break;
		case BlockMeeting::kAskGold:
			_state = kGold;
			break;
		case BlockMeeting::kAskItem:
		case BlockMeeting::kAskBuy:
		case BlockMeeting::kAskSell:
			_state = kPick;
			break;
		default:
			_state = kOptions;
			break;
		}
		redraw();
		break;
	}
}

void BlockMeetingView::finish() {
	// ROLLER 4: the record written back, the picture away
	_meeting->end();
	_picture = TileImage();
}

void BlockMeetingView::drawTyped(Screens &screens, uint row) {
	MazeScreens mazeScreens(screens);

	Common::String rows[BlockMeeting::kRows];
	for (uint i = 0; i < BlockMeeting::kRows; ++i)
		rows[i] = _meeting->rows()[i];
	rows[row] += _typed;
	mazeScreens.drawMeeting(_meeting->nameLine(), _meeting->gangLine(), rows, false, nullptr);
}

void BlockMeetingView::drawBackground(Screens &screens) {
	// Everything is drawn in drawTown()
}

void BlockMeetingView::drawTown(Screens &screens) {
	MazeScreens mazeScreens(screens);

	BlockMazeView *maze = static_cast<BlockMazeView *>(g_events->findView("BlockMaze"));
	maze->drawMaze(screens);
	if (!_picture.empty())
		mazeScreens.drawBlockPicture(_picture, _G(blockMazeState).partyShown);

	if (_state == kApproach) {
		mazeScreens.drawMeetingApproach();
		return;
	}

	switch (_state) {
	case kTalk:
		drawTyped(screens, BlockMeeting::kRows - 1);
		return;
	case kKey:
		drawTyped(screens, 0);
		if (_meeting->asking() == BlockMeeting::kAskTrade)
			mazeScreens.drawMeetingList(_meeting->listLines(), _meeting->listQuestion(), true);
		return;
	case kGold:
		drawTyped(screens, 2);
		return;
	case kPick:
		drawTyped(screens, 0);
		mazeScreens.drawMeetingList(_meeting->listLines(), _meeting->listQuestion(), false);
		return;
	default:
		break;
	}

	const bool options = _state == kOptions || _state == kWho;
	mazeScreens.drawMeeting(_meeting->nameLine(), _meeting->gangLine(), _shown.rows,
		_state == kWait, options ? &_menu : nullptr);
	if (_state == kWho)
		mazeScreens.drawMeetingWho(_option);
}

void BlockMeetingView::choose(int result, uint16 ascii) {
	switch (_state) {
	case kWait:
		if (ascii == kKeyReturn)
			run();
		break;

	case kOptions:
		if (result < BlockMeeting::kOptionFight || result > BlockMeeting::kOptionLeave)
			break;
		_option = result;
		if (BlockMeeting::needsMember(result)) {
			_state = kWho;
			redraw();
			break;
		}
		_meeting->choose(result, 0);
		run();
		break;

	case kWho: {
		// ROLLER 45: RETURN, or one who may not act, goes back to the options
		const int member = ascii - '1';
		if (ascii != kKeyReturn && (member < 0 || member >= (int)_G(party).size()))
			break;
		if (ascii == kKeyReturn || !_meeting->mayAct(member)) {
			_state = kOptions;
			redraw();
			break;
		}
		_meeting->choose(_option, member);
		run();
		break;
	}

	case kTalk:
	case kGold: {
		// CXP 1,30: a line of input
		const uint most = _state == kTalk ? _meeting->talkLength() : kGoldDigits;
		if (ascii == kKeyReturn) {
			if (_state == kTalk)
				_meeting->talk(_typed);
			else
				_meeting->giveGold(_typed);
			run();
		} else if (ascii == kKeyBackspace) {
			if (!_typed.empty())
				_typed.deleteLastChar();
			redraw();
		} else if (ascii >= ' ' && ascii < 127 && _typed.size() < most) {
			_typed += (char)toupper(ascii);
			redraw();
		}
		break;
	}

	case kKey: {
		const BlockMeeting::Ask before = _meeting->asking();
		_meeting->key(ascii);
		if (_meeting->asking() != before)
			run();
		break;
	}

	case kPick: {
		// CXP 1,33: RETURN, or a number of the list
		const uint number = ascii - '0';
		if (ascii == kKeyReturn) {
			_meeting->pick(0);
			run();
		} else if (number >= 1 && number <= _meeting->listCount()) {
			_meeting->pick(number);
			run();
		}
		break;
	}

	default:
		break;
	}
}

void BlockMeetingView::timeout() {
	switch (_state) {
	case kApproach:
		_meeting->greet();
		run();
		break;
	case kShow:
		if (_pausesLeft > 1) {
			--_pausesLeft;
			delayFrames(kTickFrames);
		} else {
			run();
		}
		break;
	default:
		TownView::timeout();
		break;
	}
}

bool BlockMeetingView::start(uint person) {
	BlockMeetingView *view = static_cast<BlockMeetingView *>(g_events->findView("BlockMeeting"));

	view->_meeting.reset(new BlockMeeting(_G(party), _G(messages), _G(rewards), _G(items), view->_dice));
	if (!view->_meeting->begin(_G(scenario), _G(blockLevels), _G(blockMazeState), person))
		return false;

	view->_picture = TileImage();
	if (view->_meeting->picture() > 0)
		_G(pictures).load(view->_meeting->picture(), view->_picture);
	view->_shown = BlockMeeting::Output();
	view->_state = kApproach;
	view->addView();
	view->delayFrames(kTickFrames);
	return true;
}

} // End of namespace InMaze
} // End of namespace Wizardry
