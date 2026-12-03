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

#include "common/config-manager.h"
#include "common/savefile.h"
#include "common/serializer.h"
#include "engines/metaengine.h"
#include "wizardry/views/town/utilities.h"
#include "wizardry/views/maze/maze_view.h"
#include "wizardry/wizardry.h"

namespace Wizardry {
namespace Town {

enum {
	kMsgNameUsed = 1205,
	kMsgNameChanged = 1206,
	kMsgNotMoved = 1214,        // '^' stands for the name
	kMsgSameName = 1215,
	kMsgNoRoom = 1216,
	kMsgHasBeenMoved = 1217,
	kMsgSelectChars = 1228,     // and the two after it
	kMaxName = 15,
	kMaxSources = 12,
	kSaveVersion = 3            // the newest the engine writes
};

// Results of "C)HANGE NAME/M)OVE CHARACTERS/R)ESTART AN "OUT" PARTY/l)EAVE UTILITIES"
enum {
	kChangeName, kMoveCharacters, kRestartParty, kLeaveUtilities
};

bool Utilities::msgFocus(const FocusMessage &msg) {
	_state = kMenu;
	return TownView::msgFocus(msg);
}

void Utilities::drawBackground(TownScreens &screens) {
	// Each screen draws all of itself
}

void Utilities::drawTown(TownScreens &screens) {
	switch (_state) {
	case kRestart:
		screens.drawRestart(_out);
		break;
	case kRenameWho:
		screens.drawRename(_named, nullptr, "", "");
		break;
	case kRenameTyping:
		screens.drawRename(_named, &_G(party).rosterEntry(_renamed), _typed, "");
		break;
	case kRenameSaid:
		screens.drawRename(_named, nullptr, "", _said);
		break;
	case kMoveSource: {
		Common::Array<Common::String> prompt, listed;
		if (_sources.empty()) {
			prompt.push_back("NO SAVED GAME HAS CHARACTERS");
			prompt.push_back("TO MOVE. PRESS ~");
		} else {
			prompt.push_back("SELECT THE SAVED GAME");
			prompt.push_back("TO MOVE CHARACTERS FROM");
			prompt.push_back("BY (LETTER), OR ~ TO LEAVE");
		}
		for (const MoveSource &source : _sources)
			listed.push_back(source.label);
		screens.drawMoveCharacters(prompt, listed, Common::Array<bool>());
		break;
	}
	case kMoveChoose: {
		Common::Array<Common::String> prompt, listed;
		for (uint i = 0; i < 3; ++i)
			prompt.push_back(_G(messages).get(kMsgSelectChars + i));
		for (uint index : _movable)
			listed.push_back(_sourceRoster.rosterEntry(index).name);
		screens.drawMoveCharacters(prompt, listed, _marked);
		break;
	}
	case kMoveSaid: {
		Common::Array<Common::String> prompt;
		prompt.push_back("");
		prompt.push_back(_moveSaid.empty() ? Common::String() : _moveSaid[0]);
		if (_moveSaid.size() > 1)
			prompt.push_back(_moveSaid[1]);
		screens.drawMoveCharacters(prompt, Common::Array<Common::String>(), Common::Array<bool>());
		break;
	}
	default:
		screens.drawUtilities(_menu);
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
		InMaze::MazeView::enter(&start);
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
		} else if (ascii == kKeyEscape) {
			_typed.clear();
		} else if (ascii != kKeyReturn) {
			if (ascii >= ' ' && ascii < 127 && _typed.size() < kMaxName)
				_typed += (char)ascii;
		} else if (_typed.empty()) {
			// Nothing typed: the name stays
			_state = kMenu;
		} else {
			_said = _G(messages).get(party.rename(_renamed, _typed) ? kMsgNameChanged : kMsgNameUsed);
			_state = kRenameSaid;
			delayFrames(kPauseFrames);
		}
		redraw();
		return;
	}

	if (_state == kRenameSaid)
		return;

	if (_state == kMoveSource || _state == kMoveChoose || _state == kMoveSaid) {
		chooseMove(ascii);
		return;
	}

	switch (result) {
	case kChangeName:
		_named = party.namedCharacters();
		_state = kRenameWho;
		break;

	case kMoveCharacters:
		// The original moved characters between scenario disks. Here they
		// come from a saved game, of this scenario or another
		_sources = findSources();
		_state = kMoveSource;
		break;

	case kRestartParty:
		_out = Maze::outCharacters(party);
		_state = kRestart;
		break;

	case kLeaveUtilities:
		replaceView("Town.Castle");
		return;

	default:
		return;
	}

	redraw();
}

Common::Array<Utilities::MoveSource> Utilities::findSources() {
	Common::Array<MoveSource> sources;
	const MetaEngine *meta = g_engine->getMetaEngine();
	if (!meta)
		return sources;

	const Common::String &current = ConfMan.getActiveDomainName();
	const Common::String &currentGame = ConfMan.get("gameid");

	for (const auto &domain : ConfMan.getGameDomains()) {
		const Common::String &gameId = domain._value.getValOrDefault("gameid");
		if (domain._value.getValOrDefault("engineid") != "wizardry" ||
				(gameId != "wizardry1" && gameId != "wizardry2"))
			continue;

		const SaveStateList saves = meta->listSaves(domain._key.c_str());
		for (const SaveStateDescriptor &save : saves) {
			MoveSource source;
			source.target = domain._key;
			source.slot = save.getSaveSlot();
			source.otherScenario = gameId != currentGame;

			Common::String label = Common::String::format("%s %d ", source.target.c_str(), source.slot) +
				save.getDescription();
			label.toUppercase();
			source.label = (source.target == current) ? "* " + label : label;
			sources.push_back(source);
			if (sources.size() >= kMaxSources)
				return sources;
		}
	}

	return sources;
}

bool Utilities::readRoster(const MoveSource &source, Party &roster) {
	const MetaEngine *meta = g_engine->getMetaEngine();
	if (!meta)
		return false;

	Common::InSaveFile *in = g_system->getSavefileManager()->openForLoading(
		meta->getSavegameFile(source.slot, source.target.c_str()));
	if (!in)
		return false;

	// The start of the engine's save: a version, then the roster
	Common::Serializer s(in, nullptr);
	const bool ok = s.syncVersion(kSaveVersion) && s.getVersion() >= 1 && roster.synchronize(s) && !s.err();
	delete in;
	return ok;
}

void Utilities::chooseMove(uint16 ascii) {
	if (_state == kMoveSaid) {
		nextMoveSaid();
		return;
	}

	if (_state == kMoveSource) {
		if (ascii == kKeyReturn || ascii == kKeyEscape) {
			_state = kMenu;
		} else if (ascii >= 'A' && ascii < 'A' + (int)_sources.size()) {
			_source = ascii - 'A';
			_sourceRoster = Party();
			_movable.clear();
			_marked.clear();
			if (readRoster(_sources[_source], _sourceRoster)) {
				for (uint i = 0; i < _sourceRoster.rosterSize() && _movable.size() < Party::kMaxListed; ++i) {
					if (Party::canMove(_sourceRoster.rosterEntry(i)))
						_movable.push_back(i);
				}
				_marked.resize(_movable.size());
				for (uint i = 0; i < _marked.size(); ++i)
					_marked[i] = false;
				_state = kMoveChoose;
			} else {
				_moveSaid.clear();
				_moveSaid.push_back("THAT SAVED GAME CANNOT BE READ");
				_state = kMoveSaid;
				delayFrames(kPauseFrames);
			}
		} else {
			return;
		}
		redraw();
		return;
	}

	// Marking: a letter marks or unmarks, RETURN moves, ESC leaves
	if (ascii == kKeyEscape) {
		_state = kMenu;
	} else if (ascii == kKeyReturn) {
		moveMarked();
		return;
	} else if (ascii >= 'A' && ascii < 'A' + (int)_movable.size()) {
		_marked[ascii - 'A'] = !_marked[ascii - 'A'];
	} else {
		return;
	}
	redraw();
}

void Utilities::moveMarked() {
	const MessageFile &messages = _G(messages);
	const bool otherScenario = _sources[_source].otherScenario;
	_moveSaid.clear();

	// The saved game is only read: the characters are copied from it
	for (uint i = 0; i < _movable.size(); ++i) {
		if (!_marked[i])
			continue;

		const Character &c = _sourceRoster.rosterEntry(_movable[i]);
		const Party::ReceiveAnswer answer = _G(party).receive(c, otherScenario);
		if (answer == Party::kReceived) {
			_moveSaid.push_back(c.name + " " + messages.get(kMsgHasBeenMoved));
			_moveSaid.push_back("");
		} else {
			Common::String notMoved = messages.get(kMsgNotMoved);
			const size_t caret = notMoved.findFirstOf('^');
			if (caret != Common::String::npos)
				notMoved = Common::String(notMoved.c_str(), caret) + c.name + (notMoved.c_str() + caret + 1);
			_moveSaid.push_back(notMoved);
			_moveSaid.push_back(messages.get(answer == Party::kReceiveNameInUse ? kMsgSameName : kMsgNoRoom));
		}
	}

	if (_moveSaid.empty()) {
		_state = kMenu;
		redraw();
		return;
	}

	_state = kMoveSaid;
	delayFrames(kPauseFrames);
	redraw();
}

void Utilities::nextMoveSaid() {
	// Each answer is two lines
	if (_moveSaid.size() > 2) {
		_moveSaid.remove_at(0);
		_moveSaid.remove_at(0);
		delayFrames(kPauseFrames);
	} else {
		_moveSaid.clear();
		_state = kMenu;
	}
	redraw();
}

} // End of namespace Town
} // End of namespace Wizardry
