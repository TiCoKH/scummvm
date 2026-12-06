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

#include "wizardry/views/maze/block_battle_view.h"
#include "wizardry/data/globals.h"
#include "wizardry/game/block_walk.h"
#include "wizardry/game/treasure.h"
#include "wizardry/wizardry.h"

namespace Wizardry {
namespace InMaze {

enum {
	kMsgSlaughtered = 510,
	kMsgLeaveCemetery = 511,
	kMsgEachGetsExperience = 926,   // then the number and 927
	kMsgExperience = 927,
	kMsgEachGetsGold = 827,
	kMsgGold = 828,
	kMsgFriendly = 1000,
	kMsgFightOrLeave = 1001,
	kMsgFightKey = 1002,
	kMsgLeaveKey = 1003,
	kMsgPartySurprises = 1020,
	kMsgMonstersSurprise = 1021,
	kMsgOptFight = 1022,       // "f)IGHT/"
	kMsgOptDispel = 1023,
	kMsgOptSpell = 1024,
	kMsgOptRest = 1025,        // "U)SE ITEM/p)ARRY/R)UN/T)AKE BACK"
	kMsgFightWhich = 1030,     // '$' stands for the last group
	kMsgPressToFight = 1035,
	kMsgTakeBackOrders = 1036,
	kMsgTakeBackKey = 1037,
	kMsgOptHide = 1038,
	kMsgOptAmbush = 1040,
	kMsgAmbushWhich = 1042
};

enum {
	kEndingRows = 4   // the lines of the message window
};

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

uint BlockBattleView::EngineDice::roll(uint count) {
	return g_engine->getRandomNumber(count - 1);
}

BlockBattleView::~BlockBattleView() {
	delete _battle;
}

void BlockBattleView::start(int monsterId, int roomKind) {
	BlockBattleView *view = static_cast<BlockBattleView *>(g_events->findView("BlockBattle"));

	delete view->_battle;
	view->_battle = new BlockBattle(_G(party), _G(monsters), _G(messages), view->_dice);
	view->_battle->begin(monsterId, roomKind, _G(blockMazeState));

	view->_picture = TileImage();
	if (monsterId >= 0 && monsterId < (int)_G(monsters).size())
		_G(pictures).load(_G(monsters)[monsterId].pictureId & 0xff, view->_picture);

	view->addView();
	if (view->_battle->isFriendly()) {
		view->_state = kFriendly;
		view->redraw();
	} else {
		view->nextRound();
	}
}

void BlockBattleView::nextRound() {
	_battle->prepareRound();
	if (_battle->outcome() != BlockBattle::kUndecided) {
		finish();
		return;
	}

	if (_battle->surprise() != BlockBattle::kNoSurprise) {
		_state = kAnnounce;
		delayFrames(kPauseFrames);
		redraw();
		return;
	}

	_battle->startOrders();
	askMember(0);
}

void BlockBattleView::askMember(uint member) {
	const Party &party = _G(party);
	const MessageFile &messages = _G(messages);

	while (member < party.size() && !_battle->canOrder(member))
		++member;

	if (member >= party.size()) {
		// With nobody to order, as when surprised, the round just runs
		bool anyone = false;
		for (uint i = 0; i < party.size(); ++i)
			anyone |= _battle->canOrder(i);
		if (!anyone) {
			playRound();
			return;
		}
		_state = kConfirm;
		redraw();
		return;
	}

	// CUTIL 2
	_member = member;
	_options.clear();
	if (_battle->mayFight(member))
		_options += messages.get(kMsgOptFight);
	if (_battle->mayDispel(member))
		_options += messages.get(kMsgOptDispel);
	if (_battle->mayHide(member))
		_options += messages.get(_battle->isHidden(member) ? kMsgOptAmbush : kMsgOptHide);
	if (_battle->surprise() == BlockBattle::kNoSurprise)
		_options += messages.get(kMsgOptSpell);
	_options += messages.get(kMsgOptRest);

	_state = kOptions;
	redraw();
}

void BlockBattleView::fightOrder(bool ambush) {
	// CUTIL 5: with only one group in reach there is nothing to ask
	_ambush = ambush;
	_reachable = _battle->reachableGroups(_member);
	if (_reachable == 1) {
		_battle->orderFight(_member, 1);
		askMember(_member + 1);
		return;
	}
	_state = kWhichGroup;
	redraw();
}

void BlockBattleView::playRound() {
	_battle->endOrders();
	_lines.clear();
	_battle->runRound(_lines);
	_line = 0;
	tellRound();
}

void BlockBattleView::tellRound() {
	if (_lines.empty()) {
		nextRound();
		return;
	}
	_state = kTelling;
	delayFrames(lineFrames());
	redraw();
}

uint BlockBattleView::lineFrames() const {
	return MAX<uint>(1, kPauseFrames * _G(messageDelay) / 20);
}

void BlockBattleView::finish() {
	const MessageFile &messages = _G(messages);
	_ending.clear();
	_wiped = false;
	_page = 0;

	switch (_battle->outcome()) {
	case BlockBattle::kVictory:
		victory();
		break;

	case BlockBattle::kDefeat:
		_wiped = true;
		_ending.push_back(messages.get(kMsgSlaughtered));
		_ending.push_back(messages.get(kMsgLeaveCemetery));
		break;

	default:
		_battle->awardExperience();
		ranAway();
		close();
		return;
	}

	_state = kOver;
	redraw();
}

void BlockBattleView::ranAway() {
	BlockMazeState &state = _G(blockMazeState);
	state.x = state.previousX;
	state.y = state.previousY;
	state.level = state.previousLevel;
}

void BlockBattleView::victory() {
	const MessageFile &messages = _G(messages);
	Party &party = _G(party);

	// REWARDS 75 and 79: with nobody standing, it is the party's end
	bool standing = false;
	for (uint i = 0; i < party.size(); ++i)
		standing |= party.member(i).status < kStatusParalysed;
	if (!standing) {
		_wiped = true;
		_ending.push_back(messages.get(kMsgSlaughtered));
		_ending.push_back(messages.get(kMsgLeaveCemetery));
		return;
	}

	const int64 experience = _battle->awardExperience();
	_ending.push_back(messages.get(kMsgEachGetsExperience) +
		Common::String::format("%lld", (long long)experience) + messages.get(kMsgExperience));

	// REWARDS 34: the chest is not opened yet, its treasure just taken
	int goldFactor = 1;
	const int table = _battle->rewardTable(goldFactor);
	if (table >= 0 && table < (int)_G(rewards).size()) {
		MazeState unused;
		Common::Array<Common::String> found;
		const int64 gold = Treasure::collect(party, _G(rewards)[table], _G(items), goldFactor, unused,
			messages, _dice, found);
		for (uint i = 0; i < found.size(); ++i)
			_ending.push_back(found[i]);
		_ending.push_back(messages.get(kMsgEachGetsGold) +
			Common::String::format("%lld", (long long)gold) + messages.get(kMsgGold));
	}
}

void BlockBattleView::drawBackground(TownScreens &screens) {
	// Everything is drawn in drawTown()
}

void BlockBattleView::drawTown(TownScreens &screens) {
	const MessageFile &messages = _G(messages);

	screens.drawBlockBattle(*_battle, _picture.empty() ? nullptr : &_picture);
	TextWindow window = screens.battleWindow();

	switch (_state) {
	case kFriendly:
		window.printCenteredLine(messages.get(kMsgFriendly));
		window.printCenteredLine(messages.get(MonsterList::nameMessage(_battle->group(1).monsterId, true, true)));
		window.newLine();
		window.printCenteredLine(messages.get(kMsgFightOrLeave));
		break;

	case kAnnounce:
		window.printCenteredLine(messages.get(_battle->surprise() == BlockBattle::kPartySurprises ?
			kMsgPartySurprises : kMsgMonstersSurprise));
		break;

	case kOptions:
		screens.drawBattleOptions(_G(party).member(_member), _options, _menu);
		break;

	case kWhichGroup:
		window.PRINTSTR(fillIn(messages.get(_ambush ? kMsgAmbushWhich : kMsgFightWhich), '$',
			Common::String::format("%d", _reachable)));
		break;

	case kConfirm:
		window.printCenteredLine(messages.get(kMsgPressToFight));
		window.printCenteredLine(messages.get(kMsgTakeBackOrders));
		break;

	case kTelling:
		if (_line < _lines.size()) {
			// A line may be longer than the window: it goes on below
			const Common::String &line = _lines[_line];
			for (uint i = 0, row = 0; i < line.size(); i += window.width(), ++row)
				window.PRINTSTR(0, row, line.substr(i, window.width()));
		}
		break;

	case kOver:
		for (uint i = _page * kEndingRows; i < _ending.size() && i < (_page + 1) * kEndingRows; ++i)
			window.printCenteredLine(_ending[i]);
		break;
	}
}

void BlockBattleView::choose(int result, uint16 ascii) {
	switch (_state) {
	case kFriendly:
		if (isKey(ascii, kMsgFightKey)) {
			_battle->answerFriendly(true);
			nextRound();
		} else if (isKey(ascii, kMsgLeaveKey)) {
			_battle->answerFriendly(false);
			close();
		}
		return;

	case kOptions: {
		// RETURN is the option written in small letters
		uint16 key = ascii;
		if (ascii == kKeyReturn) {
			if (_battle->mayFight(_member))
				key = 'F';
			else if (_battle->isHidden(_member))
				key = 'A';
			else
				key = 'P';
		}

		switch (key) {
		case 'F':
			if (_battle->mayFight(_member))
				fightOrder(false);
			return;
		case 'A':
			if (_battle->mayHide(_member) && _battle->isHidden(_member))
				fightOrder(true);
			return;
		case 'H':
			if (_battle->mayHide(_member) && !_battle->isHidden(_member)) {
				_battle->orderHide(_member);
				askMember(_member + 1);
			}
			return;
		case 'P':
			_battle->orderParry(_member);
			askMember(_member + 1);
			return;
		case 'R':
			if (_battle->tryRun())
				finish();
			else
				playRound();
			return;
		case 'T':
			_battle->startOrders();
			askMember(0);
			return;
		default:
			// Spells, items and dispelling are not there yet
			return;
		}
	}

	case kWhichGroup: {
		if (ascii == kKeyReturn) {
			askMember(_member);
			return;
		}
		const int g = ascii - '0';
		if (g < 1 || g > _reachable)
			return;
		_battle->orderFight(_member, g);
		askMember(_member + 1);
		return;
	}

	case kConfirm:
		if (ascii == kKeyReturn) {
			playRound();
		} else if (isKey(ascii, kMsgTakeBackKey)) {
			_battle->startOrders();
			askMember(0);
		}
		return;

	case kTelling:
		// A key hurries the telling along
		cancelDelay();
		timeout();
		return;

	case kOver:
		if (ascii != kKeyReturn)
			return;
		if ((_page + 1) * kEndingRows < _ending.size()) {
			++_page;
			redraw();
			return;
		}
		if (_wiped) {
			// SHOPS 33
			BlockMaze level;
			const BlockMazeState &state = _G(blockMazeState);
			level.load(_G(scenario), state.level);
			BlockBattle::wipeOut(_G(party), level, state, _G(scenario).type(kRecordMaze).count, _dice);
			g_events->replaceView("Town.Castle", true);
		} else {
			close();
		}
		return;

	default:
		return;
	}
}

void BlockBattleView::timeout() {
	switch (_state) {
	case kAnnounce:
		_battle->startOrders();
		askMember(0);
		break;

	case kTelling:
		if (++_line < _lines.size()) {
			delayFrames(lineFrames());
			redraw();
		} else {
			nextRound();
		}
		break;

	default:
		TownView::timeout();
		break;
	}
}

} // End of namespace InMaze
} // End of namespace Wizardry
