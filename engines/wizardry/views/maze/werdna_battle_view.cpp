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


#include "wizardry/views/maze/werdna_battle_view.h"
#include "wizardry/ui/battle_screens.h"
#include "wizardry/wizardry.h"

namespace Wizardry {
namespace InMaze {

enum {
	kMsgNightmares = 510,      // "OH NO!!!  THE NIGHTMARES AND THE"
	kMsgBeginAnew = 514,       // "PRESS ~ TO BEGIN ANEW"
	kMsgWerdnaSurprises = 1020,
	kMsgAdventurersSurprise = 1021,
	kMsgOptFight = 1022,       // "f)IGHT/"
	kMsgOptSpell = 1024,       // "S)PELL/"
	kMsgOptRest = 1025,        // "U)SE ITEM/p)ARRY/R)UN"
	kMsgOptionsOf = 1027,      // "'S OPTIONS"
	kMsgUseWhich = 1013,
	kMsgUseLeave = 1014,
	kMsgFightWhich = 1030,
	kMsgSpellName = 1019,
	kMsgWhichSpell = 1080,
	kMsgNotCast = 1081,
	kMsgPressToFight = 1035,
	kMsgTakeBackOrders = 1036,
	kMsgTakeBackKey = 1037,
	kMsgAboutToBattle = 1040,
	kMsgHerald = 1007,         // two lines
	kMsgInquisition = 1075,    // two lines
	kMsgSacrifice = 25150      // four lines
};

uint WerdnaBattleView::EngineDice::roll(uint count) {
	return g_engine->getRandomNumber(count - 1);
}

bool WerdnaBattleView::start(int firstAdventurer, int kind, bool wandering) {
	WerdnaBattleView *view = static_cast<WerdnaBattleView *>(g_events->findView("WerdnaBattle"));
	// CINIT 36
	const Common::Array<WerdnaBattle::Adventurer> adventurers = (kind < Werdna::kPartyFixed) ?
		WerdnaBattle::randomParty(_G(scenario), _G(mazeLevel), kind, firstAdventurer,
			_G(adventurerFates), view->_dice) :
		WerdnaBattle::adventurerParty(_G(scenario), firstAdventurer, _G(adventurerFates));
	if (adventurers.empty())
		return false;

	view->_kind = kind;
	view->_wandering = wandering;
	view->_rearm = false;
	view->_ranAway = false;
	view->_battle.reset(new WerdnaBattle(_G(party), _G(monsters), _G(items), _G(messages), _G(mazeState),
		_G(werdnaGame), view->_dice));
	view->_battle->begin(adventurers, wandering);

	// CINIT 36: the name they go by, a backslash starting a new line
	const Common::String name = view->_battle->adventurersName();
	view->_partyLines.clear();
	Common::String line;
	for (uint i = 0; i < name.size(); ++i) {
		if (name[i] == '\\') {
			view->_partyLines.push_back(line);
			line.clear();
		} else {
			line += name[i];
		}
	}
	if (!line.empty())
		view->_partyLines.push_back(line);

	// CINIT 30: a new fight sends its pictures afresh
	view->_picturesSent = false;
	view->loadPictures();
	view->addView();
	if (view->_partyLines.empty()) {
		view->partyNamed();
	} else {
		view->_state = kAnnounceParty;
		view->delayFrames(kPauseFrames * 2);
		view->redraw();
	}
	return true;
}

bool WerdnaBattleView::takeRearm() {
	WerdnaBattleView *view = static_cast<WerdnaBattleView *>(g_events->findView("WerdnaBattle"));
	const bool rearm = view && view->_rearm;
	if (view)
		view->_rearm = false;
	return rearm;
}

bool WerdnaBattleView::takeRanAway() {
	WerdnaBattleView *view = static_cast<WerdnaBattleView *>(g_events->findView("WerdnaBattle"));
	const bool ranAway = view && view->_ranAway;
	if (view)
		view->_ranAway = false;
	return ranAway;
}

void WerdnaBattleView::loadPictures() {
	// The records hold the driver's picture numbers, from 1
	Common::Array<int> shown;
	for (uint i = 0; i < MIN<uint>(_battle->adventurerCount(), 4); ++i) {
		if (_battle->adventurerFighter(i).status == kStatusOk)
			shown.push_back(_battle->adventurer(i).picture);
	}

	// CINIT 19: only a change is sent to the driver; with the first
	// adventurer asleep or worse the pictures are cleared, not drawn
	if (_picturesSent && shown == _shownPictures)
		return;
	_picturesSent = true;
	_shownPictures = shown;
	_pictures.clear();
	if (_battle->adventurerCount() > 0 && _battle->adventurerFighter(0).status >= kStatusAsleep)
		return;
	for (uint i = 0; i < shown.size(); ++i) {
		TileImage image;
		if (shown[i] > 0)
			_G(pictures).load(shown[i], image);
		_pictures.push_back(image);
	}
}

void WerdnaBattleView::partyNamed() {
	// CINIT 35, 41
	if (_battle->inquisition())
		showLines(kInquisition, kMsgInquisition, 2, kPauseFrames * 2);
	else
		announce();
}

void WerdnaBattleView::showLines(State state, uint first, uint count, uint frames) {
	_ending.clear();
	for (uint i = 0; i < count; ++i)
		_ending.push_back(_G(messages).get(first + i));
	_state = state;
	delayFrames(frames);
	redraw();
}

void WerdnaBattleView::announce() {
	if (_battle->surprise() == WerdnaBattle::kNoSurprise) {
		nextRound();
		return;
	}

	_state = kAnnounce;
	delayFrames(kPauseFrames);
	redraw();
}

void WerdnaBattleView::drawBackground(Screens &screens) {
	// Everything is drawn in drawTown()
}

void WerdnaBattleView::drawTown(Screens &screens) {
	BattleScreens battleScreens(screens);

	const MessageData &messages = _G(messages);

	battleScreens.drawWerdnaBattle(*_battle, _pictures,
		_state == kTelling || _state == kBoon);
	TextWindow window = battleScreens.battleWindow();

	switch (_state) {
	case kAnnounceParty:
		window.printCenteredLine(messages.get(kMsgAboutToBattle));
		for (uint i = 0; i < _partyLines.size(); ++i)
			window.printCenteredLine(_partyLines[i]);
		break;

	case kAnnounce:
		window.printCenteredLine(messages.get(_battle->surprise() == WerdnaBattle::kWerdnaSurprises ?
			kMsgWerdnaSurprises : kMsgAdventurersSurprise));
		break;

	case kOptions:
		// CUTIL 2: in the message window, the options in columns below
		window.printCenteredLine(_G(party).member(0).name + messages.get(kMsgOptionsOf));
		window.newLine();
		_menu.print(window, _options);
		break;

	case kWhichEnemy:
		window.PRINTSTR(messages.get(kMsgFightWhich));
		break;

	case kSpellName:
		window.PRINTSTR(messages.get(kMsgSpellName));
		window.PRINTSTR(_typed);
		break;

	case kSpellPick:
		window.PRINTSTR(messages.get(kMsgSpellName));
		battleScreens.drawSpellPick(_G(party).member(0), _matches, kMsgWhichSpell, kMsgNotCast);
		break;

	case kRefusal:
		window.printCenteredLine("** " + _refusal + " **");
		break;

	case kBoon:
		battleScreens.drawBoons(_battle->boons());
		break;

	case kUseWhich:
		window.PRINTSTR(messages.get(kMsgUseWhich));
		window.newLine();
		window.PRINTSTR(messages.get(kMsgUseLeave));
		battleScreens.drawUsableItems(_G(party).member(0), _usable);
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

	case kInquisition:
	case kSacrifice:
	case kHerald:
	case kOver:
		for (uint i = 0; i < _ending.size(); ++i)
			window.printCenteredLine(_ending[i]);
		break;
	}
}

void WerdnaBattleView::nextRound() {
	_battle->prepareRound();
	if (_battle->outcome() != WerdnaBattle::kUndecided) {
		finish();
		return;
	}

	loadPictures();
	askWerdna();
}

void WerdnaBattleView::askWerdna() {
	_battle->startOrders();

	// Asleep, or caught unawares: the round just runs
	if (!_battle->werdnaMayAct()) {
		playRound();
		return;
	}

	// Spells cannot be cast when either side was surprised
	_options = _G(messages).get(kMsgOptFight);
	if (_battle->surprise() == WerdnaBattle::kNoSurprise)
		_options += _G(messages).get(kMsgOptSpell);
	_options += _G(messages).get(kMsgOptRest);

	_state = kOptions;
	redraw();
}

void WerdnaBattleView::orderSpell(int spell) {
	// CUTIL 8: a refusal stays until a key, then the choices again
	const uint refusal = _battle->orderSpell(spell);
	if (refusal) {
		_refusal = _G(messages).get(refusal);
		_state = kRefusal;
		redraw();
	} else {
		confirm();
	}
}

void WerdnaBattleView::typeSpell(uint16 ascii) {
	if (ascii == kKeyBackspace) {
		if (!_typed.empty())
			_typed.deleteLastChar();
	} else if (ascii == kKeyEscape) {
		_typed.clear();
	} else if (ascii != kKeyReturn) {
		if (ascii >= 'A' && ascii <= 'Z' && _typed.size() < 12)
			_typed += (char)ascii;
	} else {
		// CUTIL 12: no spell known by the name, back to the choices; when
		// several begin alike, a list to pick from
		const Common::Array<int> found = _battle->findSpells(_typed);
		_typed.clear();
		if (found.empty()) {
			askWerdna();
		} else if (found.size() == 1) {
			orderSpell(found[0]);
		} else {
			_matches = found;
			_state = kSpellPick;
			redraw();
		}
		return;
	}
	redraw();
}

void WerdnaBattleView::confirm() {
	_state = kConfirm;
	redraw();
}

void WerdnaBattleView::playRound() {
	_lines.clear();
	_battle->runRound(_lines);
	tellRound();
}

void WerdnaBattleView::tellRound() {
	// Even a round in which nothing is told takes a moment
	_line = 0;
	_state = kTelling;
	delayFrames(_lines.empty() ? 1 : lineFrames());
	redraw();
}

void WerdnaBattleView::roundTold() {
	if (_battle->boonPending()) {
		_state = kBoon;
		redraw();
	} else {
		nextRound();
	}
}

uint WerdnaBattleView::lineFrames() const {
	return MAX<uint>(1, kPauseFrames * _G(messageDelay) / 20);
}

void WerdnaBattleView::finish() {
	// CINIT 27: Werdna's hit points and what is left of his monsters, and
	// who of the adventurers fell, kept while Werdna is on the level
	_battle->writeBack();
	for (uint i = 0; i < _battle->adventurerCount(); ++i) {
		_G(adventurerFates).record(_battle->adventurer(i).number, _battle->adventurerFighter(i).status,
			_kind == Werdna::kPartyForgotten);
	}

	_ranAway = _battle->outcome() == WerdnaBattle::kRanAway;
	_rearm = _ranAway && _kind == Werdna::kPartyForgotten;

	if (_battle->heraldCalls()) {
		showLines(kHerald, kMsgHerald, 2, kPauseFrames * 3);
		return;
	}
	if (_battle->outcome() != WerdnaBattle::kDefeat) {
		close();
		return;
	}
	if (_battle->sacrificed()) {
		showLines(kSacrifice, kMsgSacrifice, 4, kPauseFrames * 5);
		return;
	}
	showNightmares();
}

void WerdnaBattleView::showNightmares() {
	const MessageData &messages = _G(messages);
	_ending.clear();
	for (uint id = kMsgNightmares; id <= kMsgBeginAnew; ++id)
		_ending.push_back(messages.get(id));
	_state = kOver;
	redraw();
}

void WerdnaBattleView::timeout() {
	switch (_state) {
	case kAnnounceParty:
		partyNamed();
		break;

	case kInquisition:
		announce();
		break;

	case kSacrifice:
		showNightmares();
		break;

	case kHerald:
		// CINIT 28: the party the trumpet calls comes at once
		close();
		// CINIT 28 leaves global 20 as it was
		start(WerdnaBattle::kCharHeraldParty, Werdna::kPartyForgotten, _wandering);
		break;

	case kAnnounce:
		nextRound();
		break;

	case kTelling:
		if (++_line < _lines.size()) {
			delayFrames(lineFrames());
			redraw();
		} else {
			roundTold();
		}
		break;

	default:
		TownView::timeout();
		break;
	}
}

void WerdnaBattleView::choose(int result, uint16 ascii) {
	switch (_state) {
	case kOptions: {
		const uint16 key = (ascii == kKeyReturn) ? 'F' : ascii;
		switch (key) {
		case 'F': {
			const uint standing = _battle->standingAdventurers();
			if (standing == 0)
				return;
			// With one adventurer there is nothing to ask
			if (standing == 1) {
				_battle->orderFight(0);
				confirm();
			} else {
				_state = kWhichEnemy;
				redraw();
			}
			return;
		}

		case 'P':
			_battle->orderParry();
			confirm();
			return;

		case 'R':
			if (_battle->tryRun())
				finish();
			else
				playRound();
			return;

		case 'S':
			// Not in a round when either side was surprised
			if (_battle->surprise() != WerdnaBattle::kNoSurprise)
				return;
			_typed.clear();
			_state = kSpellName;
			redraw();
			return;

		case 'U':
			// CUTIL 19: back to the choices if there is nothing to use
			_usable = _battle->usableItems();
			if (_usable.empty())
				return;
			_state = kUseWhich;
			redraw();
			return;

		default:
			return;
		}
	}

	case kUseWhich: {
		if (ascii == kKeyReturn) {
			askWerdna();
			return;
		}
		const uint number = ascii - '0';
		for (uint i = 0; i < _usable.size(); ++i) {
			if (_usable[i] + 1 == number) {
				_battle->orderUseItem(_usable[i]);
				confirm();
				return;
			}
		}
		return;
	}

	case kSpellName:
		typeSpell(ascii);
		return;

	case kSpellPick: {
		if (ascii == kKeyReturn) {
			askWerdna();
			return;
		}
		const int which = ascii - 'A';
		if (which >= 0 && which < (int)_matches.size())
			orderSpell(_matches[which]);
		return;
	}

	case kRefusal:
		askWerdna();
		return;

	case kBoon: {
		const int number = ascii - '0';
		if (number < 1 || number > (int)_battle->boons().size())
			return;
		_lines.clear();
		_battle->chooseBoon(number - 1, _lines);
		tellRound();
		return;
	}

	case kWhichEnemy: {
		const int number = ascii - '0';
		if (number < 1 || number > (int)_battle->standingAdventurers())
			return;
		_battle->orderFight(number - 1);
		confirm();
		return;
	}

	case kConfirm:
		if (ascii == kKeyReturn)
			playRound();
		else if (ascii == (byte)_G(messages).get(kMsgTakeBackKey)[0])
			askWerdna();
		return;

	case kAnnounceParty:
	case kInquisition:
	case kAnnounce:
	case kTelling:
	case kSacrifice:
	case kHerald:
		// A key hurries the telling along
		cancelDelay();
		timeout();
		return;

	case kOver:
		// Werdna is dead: SHOPS 4 goes back to the menu
		if (ascii == kKeyReturn)
			g_events->replaceView("Werdna.Start", true);
		return;

	default:
		return;
	}
}

} // End of namespace InMaze
} // End of namespace Wizardry
