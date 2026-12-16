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

#include "wizardry/views/maze/rewards_view.h"
#include "common/config-manager.h"
#include "wizardry/ui/battle_screens.h"
#include "wizardry/ui/maze_screens.h"
#include "wizardry/views/views.h"
#include "wizardry/wizardry.h"

namespace Wizardry {
namespace InMaze {

enum {
	kMsgOops = 814,
	kMsgNotTrapped = 815,
	kMsgInspect = 816,
	kMsgAlreadyLooked = 817,
	kMsgCastCalfo = 818,
	kMsgDisarmed = 819,
	kMsgCouldNotDisarm = 820,
	kMsgTriggered = 821,
	kMsgDisarm = 822,
	kMsgTrapPrompt = 823,
	kMsgOpen = 824,
	kMsgEachSurvivorGets = 827,     // gold; the next message ends the sentence
	kMsgEachSurvivorGetsXp = 926    // experience; the same
};

void RewardsView::start(int64 experience, int monsterId, int kind, const Common::Array<Common::String> &drained) {
	RewardsView *view = &views()._rewards;
	const MessageData &messages = _G(messages);
	const Monster &monster = _G(monsters)[monsterId];
	MazeState &maze = _G(mazeState);

	view->_lines.clear();
	view->_line = 0;
	view->_noTreasure = false;
	view->_chestLines = false;
	view->_chest = Chest();
	view->_notes.clear();
	view->_notes.resize(_G(party).size());
	view->_notesShown = false;
	view->_goldFactor = (kind == kEncounterRoom) ? 2 : 1;
	view->showPicture(0);

	const int table = (kind == kEncounterGuardians) ? monster.rewardLair : monster.rewardWandering;
	view->_reward = (table >= 0 && table < (int)_G(rewards).size()) ? &_G(rewards)[table] : nullptr;

	// First who was drained
	view->_lines = drained;
	view->_lines.push_back(messages.get(kMsgEachSurvivorGetsXp) +
		Common::String::format("%lld", (long long)experience) + messages.get(kMsgEachSurvivorGetsXp + 1));

	// The fight an alarm brought has no chest
	view->_chestDone = !view->_reward || !view->_reward->hasChest || maze.alarm;
	maze.alarm = false;
	if (!view->_chestDone)
		view->_chest.pickTrap(*view->_reward, maze.level);

	view->_state = kTelling;
	g_events->replaceView(view);
	view->delayFrames(kPauseFrames);
}

void RewardsView::drawBackground(Screens &screens) {
	MazeScreens mazeScreens(screens);

	mazeScreens.drawMaze(_G(mazeLevel), _G(mazeState), false, true);
}

void RewardsView::drawTown(Screens &screens) {
	BattleScreens battleScreens(screens);

	const MessageData &messages = _G(messages);
	static const uint16 kDeeds[] = { kMsgOpen, kMsgInspect, kMsgCastCalfo, kMsgDisarm };

	battleScreens.drawPicture(_picture);

	switch (_state) {
	case kChest:
		battleScreens.drawChest(_menu);
		drawNotes(battleScreens);
		break;

	case kWho:
		battleScreens.drawChestWho(kDeeds[_deed]);
		drawNotes(battleScreens);
		break;

	case kTrapName: {
		TextWindow window = battleScreens.chestWindow();
		window.clear();
		window.PRINTSTR(0, 1, messages.get(kMsgDisarm));
		window.PRINTCHR(' ');
		window.PRINTSTR(messages.get(kMsgTrapPrompt));
		window.PRINTSTR(_typed);
		if (ConfMan.getBool("trap_picker"))
			battleScreens.drawTrapPicker(trapNames(),
				ConfMan.getBool("chest_notes") ? &_notes : nullptr);
		else
			drawNotes(battleScreens);
		break;
	}

	case kTelling:
		if (_line >= _lines.size())
			break;
		if (_chestLines)
			battleScreens.drawChestSaid(_lines[_line]);
		else
			battleScreens.drawRewardLine(_lines[_line]);
		break;
	}
}

void RewardsView::tell(const Common::String &line) {
	if (_state != kTelling || _line >= _lines.size()) {
		_lines.clear();
		_line = 0;
	}
	_lines.push_back(line);
	_state = kTelling;
}

void RewardsView::startTelling() {
	delayFrames(kPauseFrames);
	redraw();
}

void RewardsView::handOut() {
	const MessageData &messages = _G(messages);
	_chestDone = true;

	if (!_reward || _noTreasure)
		return;

	// REWARDS 6: the gold's picture while the treasure is shared out
	showPicture(kGoldPicture);
	_chestLines = false;
	Common::Array<Common::String> found;
	const int64 share = Treasure::collect(_G(party), *_reward, _G(items), _goldFactor, _G(mazeState),
		messages, found);
	for (uint i = 0; i < found.size(); ++i)
		tell(found[i]);
	tell(messages.get(kMsgEachSurvivorGets) + Common::String::format("%lld", (long long)share) +
		messages.get(kMsgEachSurvivorGets + 1));
	_noTreasure = true;   // only once
}

void RewardsView::showPicture(int id) {
	if (id == _pictureId)
		return;
	_pictureId = id;
	_picture = TileImage();
	if (id > 0)
		_G(pictures).load(id, _picture);
}

void RewardsView::afterTelling() {
	if (!_chestDone) {
		// REWARDS 8: the chest's picture while it is dealt with
		showPicture(kChestPicture);
		_state = kChest;
		redraw();
		return;
	}

	if (!_noTreasure && _reward) {
		_lines.clear();
		_line = 0;
		handOut();
		startTelling();
		return;
	}

	// Done: back to the maze below, which may have a fight waiting
	close();
}

void RewardsView::doDeed() {
	const MessageData &messages = _G(messages);
	Party &party = _G(party);
	MazeState &maze = _G(mazeState);
	Common::Array<Common::String> harm;
	bool sprung = false;

	_lines.clear();
	_line = 0;
	_chestLines = true;

	switch (_deed) {
	case kOpen:
		if (_chest.trap() == Chest::kNoTrap) {
			_chestDone = true;
		} else {
			sprung = _chest.open(party, _member, maze, messages, harm);
			_chestDone = true;
		}
		break;

	case kInspect: {
		const uint name = _chest.inspect(party, _member, maze, messages, sprung, harm);
		if (name && _member < _notes.size())
			_notes[_member] = messages.get(name);
		if (!name)
			tell(messages.get(kMsgAlreadyLooked));
		else if (!sprung)
			tell(messages.get(name));
		if (sprung)
			_chestDone = true;
		break;
	}

	case kCalfo: {
		const uint name = _chest.calfo(party.member(_member));
		// Nothing is said to one who cannot cast it
		if (name) {
			tell(messages.get(name));
			if (_member < _notes.size())
				_notes[_member] = messages.get(name);
		}
		break;
	}

	default:
		break;
	}

	if (sprung) {
		tell(messages.get(kMsgOops));
		tell(messages.get(_chest.trapNameMessage()));
		for (uint i = 0; i < harm.size(); ++i)
			tell(harm[i]);

		// The alarm brings a fight and leaves no treasure
		if (_chest.alarmRang()) {
			maze.alarm = true;
			_noTreasure = true;
		}
	}

	if (_lines.empty())
		afterTelling();
	else
		startTelling();
}

void RewardsView::choose(int result, uint16 ascii) {
	Party &party = _G(party);

	if (ascii == ' ' && (_state == kChest || _state == kWho) && ConfMan.getBool("chest_notes")) {
		_notesShown = !_notesShown;
		redraw();
		return;
	}

	switch (_state) {
	case kTelling:
		// A key hurries the telling along
		cancelDelay();
		timeout();
		return;

	case kChest:
		if (result < kOpen || result > kLeaveAlone) {
			rejectKey();
			return;
		}
		if (result == kLeaveAlone) {
			// No treasure at all
			_chestDone = true;
			_noTreasure = true;
			afterTelling();
			return;
		}
		_deed = result;
		_state = kWho;
		redraw();
		return;

	case kWho:
		if (ascii == kKeyReturn || ascii == '0') {
			_state = kChest;
			redraw();
			return;
		}
		if (ascii < '1' || ascii > '0' + (int)party.size()) {
			rejectKey();
			return;
		}
		// It takes someone in good health
		if (party.member(ascii - '1').status != kStatusOk)
			return;

		_member = ascii - '1';
		if (_deed == kDisarm) {
			_typed.clear();
			_state = kTrapName;
			redraw();
		} else {
			doDeed();
		}
		return;

	case kTrapName: {
		if (ConfMan.getBool("trap_picker")) {
			const Common::Array<Common::String> names = trapNames();
			const int which = toupper(ascii) - 'A';
			if (ascii == kKeyReturn || ascii == kKeyEscape) {
				_state = kChest;
				redraw();
			} else if (which >= 0 && which < (int)names.size()) {
				disarm(names[which]);
			} else {
				rejectKey();
			}
			return;
		}
		if (ascii == kKeyBackspace) {
			if (!_typed.empty())
				_typed.deleteLastChar();
			else
				rejectKey();
			redraw();
			return;
		}
		if (ascii != kKeyReturn) {
			if (ascii >= ' ' && ascii < 127 && _typed.size() < 20) {
				_typed += (char)ascii;
				redraw();
			} else {
				rejectKey();
			}
			return;
		}
		if (_typed.empty()) {
			_state = kChest;
			redraw();
			return;
		}
		disarm(_typed);
		return;
	}

	default:
		return;
	}
}

void RewardsView::disarm(const Common::String &name) {
	const MessageData &messages = _G(messages);
	Party &party = _G(party);
	MazeState &maze = _G(mazeState);

	Common::Array<Common::String> harm;
	_lines.clear();
	_line = 0;
	_chestLines = true;

	switch (_chest.disarm(party, _member, name, maze, messages, harm)) {
	case Chest::kDisarmed:
		_chestDone = true;
		tell(messages.get(kMsgDisarmed));
		break;
	case Chest::kTryAgain:
		tell(messages.get(kMsgCouldNotDisarm));
		break;
	default:
		_chestDone = true;
		tell(messages.get(kMsgTriggered));
		tell(messages.get(_chest.trapNameMessage()));
		for (uint i = 0; i < harm.size(); ++i)
			tell(harm[i]);
		if (_chest.alarmRang()) {
			maze.alarm = true;
			_noTreasure = true;
		}
		break;
	}
	startTelling();
}

void RewardsView::timeout() {
	if (_state != kTelling) {
		TownView::timeout();
		return;
	}
	if (++_line < _lines.size()) {
		delayFrames(kPauseFrames);
		redraw();
	} else {
		afterTelling();
	}
}

void RewardsView::drawNotes(BattleScreens &battleScreens) {
	if (_notesShown && ConfMan.getBool("chest_notes"))
		battleScreens.drawChestNotes(10, _notes);
}

Common::Array<Common::String> RewardsView::trapNames() {
	Common::Array<Common::String> names;
	for (int trap = Chest::kNoTrap; trap <= Chest::kAlarm; ++trap) {
		if (trap == Chest::kMechanical) {
			for (int variant = Chest::kCrossbowBolt; variant <= Chest::kStunner; ++variant)
				names.push_back(_G(messages).get(Chest::trapNameMessage(trap, variant)));
		} else {
			names.push_back(_G(messages).get(Chest::trapNameMessage(trap, 0)));
		}
	}
	return names;
}

} // End of namespace InMaze
} // End of namespace Wizardry
