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

#include "wizardry/views/maze/block_maze_view.h"
#include "wizardry/data/globals.h"
#include "wizardry/game/equip.h"
#include "wizardry/game/maze.h"
#include "wizardry/views/maze/block_battle_view.h"
#include "wizardry/wizardry.h"

namespace Wizardry {
namespace InMaze {

enum {
	kMsgYes = 706,
	kMsgNo = 707,
	kMsgInRock = 709,
	kMsgOuch = 715,
	kMsgPassage = 730,   // + 4 * kind + which
	kMsgFollow = 733,    // + 4 * kind
	kMsgFall = 750,      // + kind - 4
	kMsgEncounter = 702,
	kMsgDied = 1198,     // '^' stands for the name
	kMsgFloat = 2104     // '$' stands for what is floated over
};

// RUNNER 63: the arrows of the moves
enum {
	kGlyphLeft = 0x7a,
	kGlyphForward = 0x7b,
	kGlyphRight = 0x7c,
	kGlyphAround = 0x7d
};

/** A message with @p text in place of its @p mark */
static Common::String fillIn(const Common::String &message, char mark, const Common::String &text) {
	Common::String result;
	for (uint i = 0; i < message.size(); ++i) {
		if (message[i] == mark)
			result += text;
		else
			result += message[i];
	}
	return result;
}

static bool isKey(uint16 ascii, uint message) {
	const Common::String &key = _G(messages).get(message);
	return !key.empty() && ascii == (byte)key[0];
}

uint BlockMazeView::EngineDice::roll(uint count) {
	return g_engine->getRandomNumber(count - 1);
}

void BlockMazeView::loadLevel() {
	const int level = _G(blockMazeState).level;
	if (level == _loadedLevel)
		return;
	if (!_level.load(_G(scenario), level))
		error("There is no level %d in the maze", level);

	EngineDice dice;
	_areas.build(_level, dice);
	_loadedLevel = level;
}

void BlockMazeView::say(const Common::String &text, After after) {
	_said.push_back(text);
	_after = after;
	if (_state == kSaid)
		return;
	_state = kSaid;
	delayFrames(kPauseFrames);
	redraw();
}

void BlockMazeView::saidDone() {
	if (!_said.empty())
		_said.remove_at(0);
	if (!_said.empty()) {
		delayFrames(kPauseFrames);
		redraw();
		return;
	}

	_state = kWalking;
	const After after = _after;
	_after = kAfterNone;
	switch (after) {
	case kAfterPassage:
		takePassage(_passage);
		break;
	case kAfterUpkeep:
		upkeep();
		break;
	case kAfterLost:
		BlockWalk::lostInRock(_G(party));
		_G(party).disband();
		g_events->replaceView("Town.Castle", true);
		break;
	case kAfterFight:
		BlockBattleView::start(_fightMonster, _fightKind);
		break;
	default:
		commandDone();
		break;
	}
}

void BlockMazeView::forward(bool kick) {
	BlockMazeState &state = _G(blockMazeState);

	// Only a kick goes through a door
	const uint wall = BlockWalk::wall(_level, state.x, state.y, state.facing);
	if (wall != kOpen && !(kick && wall == kDoor)) {
		say(_G(messages).get(kMsgOuch));
		return;
	}

	_kicked = kick && wall == kDoor;
	const BlockMazeState from = state;
	if (!BlockWalk::step(state, _level)) {
		say(_G(messages).get(kMsgInRock), kAfterLost);
		return;
	}
	showArrow(from, kGlyphForward, true);
}

void BlockMazeView::turn(int by, uint16 arrow) {
	BlockMazeState &state = _G(blockMazeState);
	const BlockMazeState from = state;
	BlockWalk::turn(state, by);
	showArrow(from, arrow, false);
}

void BlockMazeView::showArrow(const BlockMazeState &from, uint16 glyph, bool step) {
	// As in Wizardry I, over the view being left until the next is drawn
	_arrowFrom = from;
	_arrow = glyph;
	_arrowStep = step;
	_state = kArrow;
	delayFrames(kArrowFrames);
	redraw();
}

void BlockMazeView::arrowDone() {
	_state = kWalking;
	_arrow = 0;
	if (_arrowStep) {
		_arrowStep = false;
		afterStep();
	} else {
		commandDone();
	}
}

void BlockMazeView::afterStep() {
	BlockWalk::darkness(_G(blockMazeState), _level, _areas);
	if (!passage())
		upkeep();
}

void BlockMazeView::upkeep() {
	Party &party = _G(party);
	EngineDice dice;
	Common::Array<uint> died;
	BlockWalk::upkeep(party, dice, died);

	for (uint i = 0; i < died.size(); ++i)
		say(fillIn(_G(messages).get(kMsgDied), '^', party.member(died[i]).name));
	if (died.empty())
		commandDone();
}

bool BlockMazeView::passage() {
	const BlockMazeState &state = _G(blockMazeState);
	const MessageFile &messages = _G(messages);

	uint indices[BlockMaze::kSquares];
	const uint count = _level.squaresAt(state.x, state.y, indices, BlockMaze::kSquares);
	for (uint i = 0; i < count; ++i) {
		const BlockMaze::Square &s = _level.square(indices[i]);
		if (s.type != BlockMaze::kSpecialPassage)
			continue;

		int kind = s.a;
		if (kind >= 0 && kind <= 3) {
			// Stairs, a ladder, a rope or a tunnel: asked
			_passage = indices[i];
			_passageLines[0] = messages.get(kMsgPassage + 4 * kind + s.b);
			_passageLines[1] = messages.get(kMsgFollow + 4 * kind);
			_state = kPassage;
			redraw();
			return true;
		}

		if (kind >= 4 && kind <= 6) {
			// A chute, a shaft or a trapdoor; levitation floats over the last two
			if (kind == 6)
				kind += s.b;
			const Common::String &what = messages.get(kMsgFall + kind - 4);
			if ((kind == 5 || kind == 6) && state.levitate > 0) {
				say(fillIn(messages.get(kMsgFloat), '$', what), kAfterUpkeep);
			} else {
				_passage = indices[i];
				say(what, kAfterPassage);
			}
			return true;
		}

		if (kind == 7) {
			takePassage(indices[i]);
			return true;
		}
	}
	return false;
}

void BlockMazeView::takePassage(uint index) {
	BlockMazeState &state = _G(blockMazeState);
	const BlockMaze::Square s = _level.square(index);

	int level, x, y;
	uint block;
	BlockMaze::decodePlace(s.c, level, block, x, y);
	if (level == 0) {
		backToTown();
		return;
	}

	state.level = level;
	loadLevel();
	state.x = _level.blockX(block) + x;
	state.y = _level.blockY(block) + y;
	BlockWalk::darkness(state, _level, _areas);
	_state = kWalking;
	commandDone();
}

void BlockMazeView::backToTown() {
	Maze::returnToTown(_G(party), Maze::kGoalNone);
	g_events->replaceView("Town.Castle", true);
}

void BlockMazeView::commandDone() {
	const bool kicked = _kicked;
	_kicked = false;

	EngineDice dice;
	if (_G(party).size() && BlockWalk::encounterDue(_level, _areas, _G(blockMazeState), kicked, dice))
		encounter();
	else
		redraw();
}

void BlockMazeView::encounter() {
	const BlockMazeState &state = _G(blockMazeState);
	EngineDice dice;
	const int monster = BlockWalk::encounterMonster(_level, state, dice);
	if (monster < 0 || monster >= (int)_G(monsters).size()) {
		redraw();
		return;
	}

	_fightMonster = monster;
	_fightKind = BlockWalk::roomKind(_level, _areas, state);
	say(_G(messages).get(kMsgEncounter), kAfterFight);
}

void BlockMazeView::drawBackground(TownScreens &screens) {
	// Everything is drawn in drawTown()
}

void BlockMazeView::drawTown(TownScreens &screens) {
	const BlockMazeState &state = _G(blockMazeState);
	const BlockMazeState &shown = (_state == kArrow) ? _arrowFrom : state;
	screens.drawBlockMaze(_level, _areas, shown, state.partyShown, (_state == kArrow) ? _arrow : 0);

	switch (_state) {
	case kSaid:
		if (!_said.empty())
			screens.drawMazePopup(_said[0]);
		break;
	case kPassage:
		screens.drawBlockPassage(_passageLines[0], _passageLines[1]);
		break;
	default:
		break;
	}
}

void BlockMazeView::choose(int result, uint16 ascii) {
	BlockMazeState &state = _G(blockMazeState);

	switch (_state) {
	case kSaid:
		return;

	case kPassage:
		if (isKey(ascii, kMsgYes)) {
			_state = kWalking;
			takePassage(_passage);
		} else if (isKey(ascii, kMsgNo)) {
			_state = kWalking;
			upkeep();
		}
		return;

	case kArrow:
		// A key cuts the arrow short and is taken at once
		cancelDelay();
		arrowDone();
		if (_state != kWalking || g_events->focusedView() != this)
			return;
		break;

	default:
		break;
	}

	// RUNNER 63: the keys of table 722
	switch (ascii) {
	case 'W':
	case 'F':
	case kKeyUp:
	case '8':
		forward(false);
		break;
	case 'K':
		forward(true);
		break;
	case 'A':
	case 'L':
	case kKeyLeft:
	case '4':
		turn(3, kGlyphLeft);
		break;
	case 'D':
	case 'R':
	case kKeyRight:
	case '6':
		turn(1, kGlyphRight);
		break;
	case 'X':
	case 'B':
	case kKeyDown:
	case '2':
		turn(2, kGlyphAround);
		break;
	case 'O':
		state.windowsOff = !state.windowsOff;
		state.partyShown = !state.windowsOff;
		commandDone();
		break;
	case 'S':
		state.partyShown = !state.partyShown;
		commandDone();
		break;
	case 'C':
		BlockWalk::tickSpells(state);
		addView("Camp");
		break;
	default:
		break;
	}
}

void BlockMazeView::timeout() {
	if (_campFirst) {
		_campFirst = false;
		addView("Camp");
		return;
	}
	if (_focusCheck) {
		_focusCheck = false;
		commandDone();
		return;
	}

	switch (_state) {
	case kArrow:
		arrowDone();
		break;
	case kSaid:
		saidDone();
		break;
	default:
		TownView::timeout();
		break;
	}
}

void BlockMazeView::enter() {
	Party &party = _G(party);
	BlockWalk::enter(_G(blockMazeState), party);

	// UTILITIE 30: everyone's figures worked out afresh
	for (uint i = 0; i < party.size(); ++i)
		Equip::recalcWizardry5(party.member(i), _G(items));

	BlockMazeView *view = static_cast<BlockMazeView *>(g_events->findView("BlockMaze"));
	view->_loadedLevel = -1;
	view->_campFirst = true;
	g_events->replaceView("BlockMaze", true);
}

bool BlockMazeView::msgFocus(const FocusMessage &msg) {
	_state = kWalking;
	_said.clear();
	_after = kAfterNone;
	loadLevel();

	// The original went in by way of the camp; it opens once the view
	// has its focus. Back from camp or a fight, REWARDS 82 lays out the
	// rooms afresh and RUNNER 63 looks for a fight before the next command.
	if (_campFirst) {
		delayFrames(1);
	} else if (_G(party).size()) {
		EngineDice dice;
		_areas.build(_level, dice);
		_focusCheck = true;
		delayFrames(1);
	}
	BlockWalk::darkness(_G(blockMazeState), _level, _areas);

	return TownView::msgFocus(msg);
}

} // End of namespace InMaze
} // End of namespace Wizardry
