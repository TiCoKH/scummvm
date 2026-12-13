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

#include "wizardry/views/town/utilities.h"
#include "wizardry/game/block_walk.h"
#include "wizardry/game/training.h"
#include "wizardry/ui/town_screens.h"
#include "wizardry/views/maze/block_maze_view.h"
#include "wizardry/views/maze/maze_view.h"
#include "wizardry/views/views.h"
#include "wizardry/wizardry.h"

namespace Wizardry {
namespace Town {

enum {
	kMsgNameUsed = 1205,
	kMsgNameChanged = 1206,
	kMsgNameUsed5 = 10,         // Wizardry V (GAMEUTIL 30)
	kMsgNameChanged5 = 11,
	kMsgNotMoved = 1214,        // '^' stands for the name
	kMsgSameName = 1215,
	kMsgNoRoom = 1216,
	kMsgHasBeenMoved = 1217,
	kMsgSelectChars = 1228,     // and the two after it
	kMsgWriteError = 1231,
	kMsgNotMoved5 = 24,         // Wizardry V (GAMEUTIL 17): the same from 24
	kMsgSelectChars5 = 38,
	kMsgWriteError5 = 47,
	kMaxName = 15,
	kMaxRestartOthers = 5       // GAMEUTIL 29: besides the first
};

// Results of "C)HANGE NAME/M)OVE CHARACTERS/R)ESTART AN "OUT" PARTY/l)EAVE UTILITIES"
enum {
	kChangeName, kMoveCharacters, kRestartParty, kLeaveUtilities
};

class EngineDice : public Dice {
public:
	uint roll(uint count) override {
		return count ? g_engine->getRandomNumber(count - 1) : 0;
	}
};

/** Wizardry V's texts for moving characters */
static uint moveMessage(uint message) {
	if (!_G(rules).isBlockMaze())
		return message;
	switch (message) {
	case kMsgSelectChars:
		return kMsgSelectChars5;
	case kMsgWriteError:
		return kMsgWriteError5;
	default:
		return message - kMsgNotMoved + kMsgNotMoved5;
	}
}

/** Wizardry V moved characters to and from the first three scenarios only */
static bool mayReceive(uint8 from) {
	if (_G(rules).isBlockMaze())
		return from == kWizardry5 || (from >= kWizardry1 && from <= kWizardry3);
	return from != kWizardry4;
}

bool Utilities::msgFocus(const FocusMessage &msg) {
	_state = kMenu;
	return TownView::msgFocus(msg);
}

void Utilities::drawBackground(Screens &screens) {
	// Each screen draws all of itself
}

void Utilities::drawTown(Screens &screens) {
	TownScreens townScreens(screens);

	switch (_state) {
	case kRestart:
		townScreens.drawRestart(_out);
		break;
	case kRestartMark: {
		Common::String marks;
		for (uint i = 0; i < _out.size(); ++i)
			marks += _out[i] == _restartFirst ? '*' : (_restartOrder[_out[i]] ? '+' : ')');
		townScreens.drawRestart(_out, marks);
		break;
	}
	case kRenameWho:
		townScreens.drawRename(_named, nullptr, "", "");
		break;
	case kRenameTyping:
		townScreens.drawRename(_named, &_G(party).rosterEntry(_renamed), townScreens.withCursor(_typed), "");
		break;
	case kRenameSaid:
		townScreens.drawRename(_named, nullptr, "", _said);
		break;
	case kMoveWarning:
		townScreens.drawMoveWarning();
		break;
	case kMoveMenu: {
		// The characters waiting in the transfer file are listed below
		Common::Array<Common::String> prompt, listed;
		prompt.push_back("S)END CHARACTERS AWAY");
		if (!_transferRead)
			prompt.push_back("THE TRANSFER FILE CANNOT BE READ");
		else
			prompt.push_back(Common::String::format("R)ECEIVE CHARACTERS (%u WAITING)", _transfer._entries.size()));
		prompt.push_back("~ TO LEAVE");
		for (const TransferFile::Entry &e : _transfer._entries)
			listed.push_back(e.character.name);
		townScreens.drawMoveCharacters(prompt, listed, Common::Array<bool>());
		break;
	}
	case kMoveSend:
	case kMoveReceive: {
		Common::Array<Common::String> prompt, listed;
		for (uint i = 0; i < 3; ++i)
			prompt.push_back(_G(messages).get(moveMessage(kMsgSelectChars) + i));
		for (uint index : _movable)
			listed.push_back(_state == kMoveSend ? _G(party).rosterEntry(index).name :
				_transfer._entries[index].character.name);
		townScreens.drawMoveCharacters(prompt, listed, _marked);
		break;
	}
	case kMoveSaid: {
		Common::Array<Common::String> prompt;
		prompt.push_back("");
		prompt.push_back(_moveSaid.empty() ? Common::String() : _moveSaid[0]);
		if (_moveSaid.size() > 1)
			prompt.push_back(_moveSaid[1]);
		townScreens.drawMoveCharacters(prompt, Common::Array<Common::String>(), Common::Array<bool>());
		break;
	}
	default:
		townScreens.drawUtilities(_menu);
		break;
	}
}

void Utilities::timeout() {
	if (_state == kRenameSaid) {
		_state = kMenu;
		redraw();
	} else if (_state == kMoveSaid) {
		nextMoveSaid();
	} else {
		TownView::timeout();
	}
}

void Utilities::choose(int result, uint16 ascii) {
	Party &party = _G(party);

	if (_G(rules).isBlockMaze() && (_state == kRestart || _state == kRestartMark)) {
		chooseRestart5(ascii);
		return;
	}

	if (_state == kRestart) {
		if (ascii == kKeyReturn) {
			_state = kMenu;
			redraw();
			return;
		}
		if (ascii < 'A' || ascii >= 'A' + (int)_out.size())
			return;

		MazeState start;
		Maze::restartParty(party, _out[ascii - 'A'], start);
		InMaze::MazeView::enter(&start, true);
		return;
	}

	if (_state == kRenameWho) {
		if (ascii == kKeyReturn) {
			_state = kMenu;
			redraw();
			return;
		}
		if (ascii < 'A' || ascii >= 'A' + (int)_named.size())
			return;
		_renamed = _named[ascii - 'A'];
		_typed.clear();
		_state = kRenameTyping;
		redraw();
		return;
	}

	if (_state == kRenameTyping) {
		if (ascii == kKeyBackspace) {
			if (!_typed.empty())
				_typed.deleteLastChar();
			else
				rejectKey();
		} else if (ascii == kKeyEscape) {
			_typed.clear();
		} else if (ascii != kKeyReturn) {
			if (ascii >= ' ' && ascii < 127 && _typed.size() < kMaxName)
				_typed += (char)ascii;
			else
				rejectKey();
		} else if (_typed.empty()) {
			// Nothing typed: the name stays
			_state = kMenu;
		} else {
			const bool wizardry5 = _G(rules).isBlockMaze();
			if (wizardry5)
				Training::cleanNameWizardry5(_typed);
			const bool renamed = party.rename(_renamed, _typed);
			if (wizardry5)
				_said = _G(messages).get(renamed ? kMsgNameChanged5 : kMsgNameUsed5);
			else
				_said = _G(messages).get(renamed ? kMsgNameChanged : kMsgNameUsed);
			_state = kRenameSaid;
			delayFrames(kPauseFrames);
		}
		redraw();
		return;
	}

	if (_state == kRenameSaid)
		return;

	if (_state == kMoveWarning || _state == kMoveMenu || _state == kMoveSend ||
			_state == kMoveReceive || _state == kMoveSaid) {
		chooseMove(ascii);
		return;
	}

	switch (result) {
	case kChangeName:
		_named = party.namedCharacters();
		_state = kRenameWho;
		break;

	case kMoveCharacters:
		// The original wrote characters straight onto another scenario
		// disk. Here they wait in a file the other game reads
		_transferRead = _transfer.load();
		_state = _G(rules).isBlockMaze() ? kMoveWarning : kMoveMenu;
		break;

	case kRestartParty:
		_out = _G(rules).isBlockMaze() ? BlockWalk::outCharacters(party) :
			Maze::outCharacters(party);
		_state = kRestart;
		break;

	case kLeaveUtilities:
		replaceView(&views()._townCastle);
		// The transfer file is written at once, as the original wrote the
		// disks; an autosave keeps the roster in step with it
		if (_moved) {
			_moved = false;
			g_engine->saveAutosaveIfEnabled();
		}
		return;

	default:
		rejectKey();
		return;
	}

	redraw();
}

void Utilities::chooseRestart5(uint16 ascii) {
	Party &party = _G(party);
	if (ascii == kKeyEscape || (_state == kRestart && ascii == kKeyReturn)) {
		_state = kMenu;
		redraw();
		return;
	}

	if (ascii == kKeyReturn) {
		startRestart5();
		return;
	}

	if (ascii < 'A' || ascii >= 'A' + (int)_out.size())
		return;
	const uint chosen = _out[ascii - 'A'];

	if (_state == kRestart) {
		_restartFirst = chosen;
		_restartOrder.clear();
		_restartOrder.resize(party.rosterSize());
		_out = BlockWalk::samePlace(party, chosen);
		_state = kRestartMark;
		redraw();
		return;
	}

	// GAMEUTIL 29: marked in order, or unmarked and the later ones moved up
	if (chosen == _restartFirst)
		return;
	uint marked = 0;
	for (uint i = 0; i < _restartOrder.size(); ++i)
		marked += _restartOrder[i] ? 1 : 0;
	if (!_restartOrder[chosen]) {
		_restartOrder[chosen] = ++marked;
	} else {
		for (uint i = 0; i < _restartOrder.size(); ++i) {
			if (_restartOrder[i] > _restartOrder[chosen])
				--_restartOrder[i];
		}
		_restartOrder[chosen] = 0;
	}

	// Five more make a full party, which sets out at once
	if (marked == kMaxRestartOthers && _restartOrder[chosen])
		startRestart5();
	else
		redraw();
}

void Utilities::startRestart5() {
	Party &party = _G(party);
	Common::Array<uint> others;
	for (uint n = 1; n <= kMaxRestartOthers; ++n) {
		for (uint i = 0; i < _restartOrder.size(); ++i) {
			if (_restartOrder[i] == n)
				others.push_back(i);
		}
	}

	BlockMaze level;
	if (!level.load(_G(scenario), party.rosterEntry(_restartFirst).lostLevel))
		return;
	BlockWalk::restart(party, _restartFirst, others, level, _G(blockMazeState));
	InMaze::BlockMazeView::resume();
}

void Utilities::chooseMove(uint16 ascii) {
	if (_state == kMoveSaid) {
		nextMoveSaid();
		return;
	}

	if (_state == kMoveWarning) {
		if (ascii != kKeyReturn)
			return;
		_state = kMoveMenu;
		redraw();
		return;
	}

	if (_state == kMoveMenu) {
		if (ascii == kKeyReturn || ascii == kKeyEscape)
			_state = kMenu;
		else if (ascii == 'S')
			startMarking(kMoveSend);
		else if (ascii == 'R' && _transferRead)
			startMarking(kMoveReceive);
		else
			return;
		redraw();
		return;
	}

	// Marking: a letter marks or unmarks, RETURN moves, ESC leaves
	if (ascii == kKeyEscape) {
		_state = kMoveMenu;
	} else if (ascii == kKeyReturn) {
		_moveSaid.clear();
		if (_state == kMoveSend)
			sendMarked();
		else
			receiveMarked();

		if (_moveSaid.empty()) {
			_state = kMoveMenu;
		} else {
			_state = kMoveSaid;
			delayFrames(kPauseFrames);
		}
	} else if (ascii >= 'A' && ascii < 'A' + (int)_movable.size()) {
		_marked[ascii - 'A'] = !_marked[ascii - 'A'];
	} else {
		return;
	}
	redraw();
}

void Utilities::startMarking(State state) {
	const Party &party = _G(party);
	_movable.clear();

	if (state == kMoveSend) {
		// Those the original listed: not lost, not out in the maze
		for (uint i = 0; i < party.rosterSize() && _movable.size() < Party::kMaxListed; ++i) {
			if (Party::canMove(party.rosterEntry(i)))
				_movable.push_back(i);
		}
	} else {
		for (uint i = 0; i < _transfer._entries.size(); ++i) {
			if (mayReceive(_transfer._entries[i].game))
				_movable.push_back(i);
		}
	}

	_marked.resize(_movable.size());
	for (uint i = 0; i < _marked.size(); ++i)
		_marked[i] = false;
	_state = state;
}

void Utilities::sendMarked() {
	Party &party = _G(party);
	TransferFile updated = _transfer;
	Common::Array<uint> sent;

	for (uint i = 0; i < _movable.size(); ++i) {
		if (!_marked[i])
			continue;

		const Character &c = party.rosterEntry(_movable[i]);
		if (updated.isFull()) {
			sayNotMoved(c.name, "THE TRANSFER FILE IS FULL");
			continue;
		}

		TransferFile::Entry e;
		e.game = (uint8)g_engine->getGameType();
		e.character = c;
		updated._entries.push_back(e);
		sent.push_back(_movable[i]);
	}

	if (sent.empty())
		return;

	// Nobody leaves the roster unless the file holds them
	if (!updated.save()) {
		_moveSaid.push_back(_G(messages).get(moveMessage(kMsgWriteError)));
		_moveSaid.push_back("");
		return;
	}

	_transfer = updated;
	_moved = true;
	for (uint index : sent) {
		sayMoved(party.rosterEntry(index).name);
		party.deleteCharacter(index);
	}
}

void Utilities::receiveMarked() {
	Party &party = _G(party);
	const Party before = party;
	TransferFile updated = _transfer;
	const uint8 game = (uint8)g_engine->getGameType();
	Common::Array<int> answers;
	answers.resize(_movable.size());
	bool any = false;

	for (uint i = 0; i < _movable.size(); ++i) {
		answers[i] = -1;
		if (!_marked[i])
			continue;

		const TransferFile::Entry &e = _transfer._entries[_movable[i]];
		if (_G(rules).isBlockMaze() && e.game != kWizardry5) {
			EngineDice dice;
			answers[i] = party.receive(TransferFile::toWizardry5(e.character, dice), false);
		} else if (!_G(rules).isBlockMaze() && e.game == kWizardry5) {
			answers[i] = party.receive(TransferFile::fromWizardry5(e.character), false);
		} else {
			answers[i] = party.receive(e.character, e.game != game);
		}
		any |= answers[i] == Party::kReceived;
	}

	// From the end, so that taking entries out does not move the others
	for (int i = (int)_movable.size() - 1; i >= 0; --i) {
		if (answers[i] == Party::kReceived)
			updated._entries.remove_at(_movable[i]);
	}

	if (any && !updated.save()) {
		party = before;
		_moveSaid.push_back(_G(messages).get(moveMessage(kMsgWriteError)));
		_moveSaid.push_back("");
		return;
	}

	for (uint i = 0; i < _movable.size(); ++i) {
		const Common::String &name = _transfer._entries[_movable[i]].character.name;
		if (answers[i] == Party::kReceived)
			sayMoved(name);
		else if (answers[i] >= 0)
			sayNotMoved(name, _G(messages).get(moveMessage(answers[i] == Party::kReceiveNameInUse ? kMsgSameName : kMsgNoRoom)));
	}

	if (any) {
		_transfer = updated;
		_moved = true;
	}
}

void Utilities::sayMoved(const Common::String &name) {
	_moveSaid.push_back(name + " " + _G(messages).get(moveMessage(kMsgHasBeenMoved)));
	_moveSaid.push_back("");
}

void Utilities::sayNotMoved(const Common::String &name, const Common::String &why) {
	// "^ WAS NOT MOVED", with the name for the '^'
	Common::String notMoved = _G(messages).get(moveMessage(kMsgNotMoved));
	const size_t caret = notMoved.findFirstOf('^');
	if (caret != Common::String::npos)
		notMoved = Common::String(notMoved.c_str(), caret) + name + (notMoved.c_str() + caret + 1);
	_moveSaid.push_back(notMoved);
	_moveSaid.push_back(why);
}

void Utilities::nextMoveSaid() {
	// Each answer is two lines
	if (_moveSaid.size() > 2) {
		_moveSaid.remove_at(0);
		_moveSaid.remove_at(0);
		delayFrames(kPauseFrames);
	} else {
		_moveSaid.clear();
		_state = kMoveMenu;
	}
	redraw();
}

} // End of namespace Town
} // End of namespace Wizardry
