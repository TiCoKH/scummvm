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

#include "common/algorithm.h"
#include "common/config-manager.h"
#include "wizardry/views/maze/maze_view.h"
#include "wizardry/game/equip.h"
#include "wizardry/game/inn.h"
#include "wizardry/game/specials.h"
#include "wizardry/ui/maze_screens.h"
#include "wizardry/views/maze/battle_view.h"
#include "wizardry/views/views.h"
#include "wizardry/wizardry.h"

namespace Wizardry {
namespace InMaze {

enum {
	kMsgYesNo = 100,
	kMsgGotAnItem = 102,
	kMsgTraded = 105,
	kMsgNotWithoutPayment = 106,
	kMsgWillYouSearch = 107,
	kMsgEventYes = 115,
	kMsgEventNo = 116,
	kMsgWhoWillWade = 103,
	kMsgToLeave = 104,
	kMsgYourAnswer = 108,
	kMsgWrong = 109,
	kMsgCorrect = 110,
	kMsgMoreGold = 111,
	kMsgThankYou = 112,
	kMsgFeeIs = 113,
	kMsgWillYouPay = 114,
	kMsgSphinxFirst = 1810,   // to 1813
	kMsgSphinxPrompt = 1814,
	kMsgSphinxAnswer = 1815,
	kMsgSphinxFalse = 1816,
	kMsgSlaughtered = 510,
	kMsgLeaveCemetery = 511,
	kMsgEncounter = 702,
	kMsgCongratulations = 1600,
	kMsgMakeKnight = 1800,
	kMsgKnightKeys = 1801,
	kMsgGodsPraised = 1610,
	kMsgGuardianOfBalance = 1850,   // to 1852
	kMsgStairsDown = 703,
	kMsgStairsUp = 704,
	kMsgTakeThem = 705,
	kMsgYes = 706,
	kMsgNo = 707,
	kMsgRock = 709,
	kMsgDrown = 1890,
	kMsgForbidden = 1802,
	kMsgBegone = 1803,
	kMsgOuch = 713,
	kMsgChute = 714,
	kMsgWall = 715,
	kMsgKeys = 722,
	kMsgPit = 723,
	kMsgQuit = 724,
	kMsgQuitYes = 725,
	kMsgQuitNo = 726,
	kMsgHasDied = 727       // not in Japanese Wizardry I
};

// Places in the string of command keys: four keys for each way to move
enum {
	kCmdForward = 0,     // 0 to 3
	kCmdLeft = 4,
	kCmdRight = 8,
	kCmdAbout = 12,
	kCmdWindows = 16,
	kCmdParty = 17,
	kCmdDelay = 18,
	kCmdCamp = 19,
	kCmdInspect = 20,
	kCmdQuit = 21
};

MazeView &MazeView::current() {
	if (_G(rules).isWerdna())
		return views()._werdnaMaze;
	return views()._maze;
}

bool MazeView::partyInMaze() {
	return g_events->isPresent(&current()) || g_events->isPresent(&views()._blockMaze);
}

void MazeView::enter(const MazeState *start, bool inCamp) {
	Party &party = _G(party);
	MazeState &state = _G(mazeState);

	state = start ? *start : MazeState();
	state.lastLevel = _G(scenario).levelCount();
	state.rules = _G(rules);
	state.knightPieces = (_G(rules).knightPieces) ? Specials::knightPiecesOwned(party) : -1;
	MazeView *view = &current();
	view->_loadedLevel = -1;
	view->_campFirst = inCamp;

	// Everyone goes in with figures worked out afresh; from the castle
	// also with all spells
	for (uint i = 0; i < party.size(); ++i) {
		if (!start)
			Inn::setSpellSlots(party.member(i));
		Equip::recalc(party.member(i), _G(items));
	}

	g_events->replaceView(&current(), true);
}

bool MazeView::msgFocus(const FocusMessage &msg) {
	MazeState &state = _G(mazeState);
	EngineDice dice;

	if (_fromMap) {
		_fromMap = false;
		return TownView::msgFocus(msg);
	}

	_state = kWalking;
	_encounter = -1;

	// MALOR in camp came out at the castle
	if (state.toTown) {
		state.toTown = false;
		_said.clear();
		_said2.clear();
		_leaveAfterSaid = true;
		_state = kSaid;
		delayFrames(1);
		return TownView::msgFocus(msg);
	}

	if (!loadLevel())
		return TownView::msgFocus(msg);

	// After a teleporter the party comes down on a plain square
	if (state.randomPosition) {
		for (int tries = 0; tries < 1000 && _G(mazeLevel).squareTypeAt(state.x, state.y) != kSquareNormal; ++tries) {
			state.x = dice.roll(MazeLevel::kSize);
			state.y = dice.roll(MazeLevel::kSize);
		}
		state.randomPosition = false;
	}

	// There is no fight in the room the party stands in
	_G(roomFights).clearRoom(_G(mazeLevel), state.x, state.y);

	// An alarm brings its fight at once
	if (state.alarm) {
		_encounterKind = kEncounterGuardians;
		_encounter = Maze::pickMonster(_G(mazeLevel), dice);
		_canRun = true;
		_said = _G(messages).get(kMsgEncounter);
		_said2.clear();
		_state = kSaid;
		delayFrames(kPauseFrames);
	}

	// CAMP 1's L)EAVE sets global 41 to 23, so RUNNER 53 lets only
	// stairs and an elevator under the party act
	if (_fromCamp) {
		_fromCamp = false;
		const int type = _G(mazeLevel).squareTypeAt(state.x, state.y);
		if (_state == kWalking && (type == kSquareStairs || type == kSquareElevator))
			enterSquare();
	}

	// RUNNER starts with the step flag set: coming back from a fight or
	// the camp counts as a step for poison. The camp on the way in is first.
	_poisonDue = !_campFirst && !_G(rules).isWerdna();
	_died.clear();

	// The original went in by way of the camp menu; it opens once the
	// view has its focus
	if (_campFirst) {
		if (_encounter < 0)
			delayFrames(1);
		else
			_campFirst = false;
	}

	return TownView::msgFocus(msg);
}

bool MazeView::msgKeypress(const KeypressMessage &msg) {
	// Tab shows the automap, only while the party waits for a command
	if (msg.keycode == Common::KEYCODE_TAB) {
		if (_state == kWalking && ConfMan.getBool("automap")) {
			_fromMap = true;
			addView(&views()._map);
		}
		return true;
	}
	return TownView::msgKeypress(msg);
}

void MazeView::restartPress() {
	_pressFrames = 0;
	_pressHidden = false;
}

bool MazeView::tick() {
	if (_state == kEventText) {
		if (++_pressFrames >= pressBlinkFrames()) {
			_pressFrames = 0;
			_pressHidden = !_pressHidden;
			redraw();
		}
	} else {
		restartPress();
	}

	// Once an event, the stairs or a message is done with
	poisonStep();
	return TownView::tick();
}

void MazeView::loadLevels() {
	// The levels are kept as they are played, since they change
	Common::Array<MazeLevel> &levels = _G(mazeLevels);
	if (!levels.empty())
		return;
	for (int n = 1; n <= 64; ++n) {
		MazeLevel one;
		if (!one.load(_G(scenario), n))
			break;
		levels.push_back(one);
	}
}

bool MazeView::loadLevel() {
	const int level = _G(mazeState).level;
	Common::Array<MazeLevel> &levels = _G(mazeLevels);

	loadLevels();
	if (level < 1 || level > (int)levels.size())
		error("There is no level %d in the maze", level);
	_G(mazeLevel) = levels[level - 1];

	levelCopied();

	// Coming to a level, it is decided afresh which rooms are guarded,
	// and a field where spells fizzle is left behind
	if (_loadedLevel != level) {
		EngineDice dice;
		const bool arriving = _loadedLevel >= 0;
		_loadedLevel = level;
		_G(roomFights).reset(_G(mazeLevel), dice);
		_G(mazeState).spellsFizzle = false;
		levelEntered(dice);

		if (arriving && !Maze::mayEnter(_G(party), _G(mazeState))) {
			_said = _G(messages).get(kMsgForbidden);
			_said2 = _G(messages).get(kMsgBegone);
			_leaveAfterSaid = true;
			_state = kSaid;
			delayFrames(kPauseFrames);
			redraw();
			return false;
		}
	}

	return true;
}

void MazeView::storeLevel() {
	const int level = _G(mazeState).level;
	if (level >= 1 && level <= (int)_G(mazeLevels).size()) {
		_G(mazeLevels)[level - 1] = _G(mazeLevel);
		_G(mazeLevels)[level - 1].clearSquareAux();
	}
}

void MazeView::partyWipedOut() {
	EngineDice dice;
	Maze::wipedOut(_G(party), _G(mazeState), dice);

	_mainText.clear();
	_mainText.push_back(_G(messages).get(kMsgSlaughtered));
	_mainText.push_back("");
	_mainText.push_back(_G(messages).get(kMsgLeaveCemetery));
	_state = kMainText;
	redraw();
}

void MazeView::drawBackground(Screens &screens) {
	// Everything is drawn in drawTown()
}

void MazeView::drawTown(Screens &screens) {
	MazeScreens mazeScreens(screens);

	MazeState &state = _G(mazeState);

	// Wherever the party is shown is a square it stands on
	const MazeState &shown = (_state == kArrow) ? _arrowFrom : state;
	_G(explored).mark(shown.level, shown.x, shown.y);

	const bool party = _partyShown && (_windows || partyWithoutWindows());
	int markX = -1, markY = -1;
	bool markSeen = false;
	extraMark(markX, markY);
	mazeScreens.drawMaze(_G(mazeLevel), shown, _windows, party,
		(_state == kArrow) ? _arrow : 0, markX, markY, &markSeen);
	extraMarkSeen(markSeen);
	drawState(screens);
}

void MazeView::drawState(Screens &screens) {
	MazeScreens mazeScreens(screens);

	const MazeState &state = _G(mazeState);

	switch (_state) {
	case kMainText:
	case kOrbAsk:
		mazeScreens.drawMainText(_mainText);
		break;
	case kKnights: {
		Common::Array<Common::String> lines;
		lines.push_back(substCaret(_G(messages).get(kMsgMakeKnight), _G(party).rosterEntry(_knight).name));
		mazeScreens.drawMainText(lines);
		break;
	}
	case kElevator: {
		const uint index = _G(mazeLevel).squareIndex(state.x, state.y);
		mazeScreens.drawElevator(_G(mazeLevel).aux(1, index) - _G(mazeLevel).aux(2, index) + 1);
		break;
	}
	case kEventText:
		_eventNext = mazeScreens.drawEventText(_eventLines, _eventPage,
			_eventPicture.empty() ? nullptr : &_eventPicture, !_pressHidden);
		break;
	case kEventSearch:
		mazeScreens.drawEventLine("", _G(messages).get(kMsgWillYouSearch) + _G(messages).get(kMsgYesNo));
		break;
	case kEventFound:
		mazeScreens.drawEventLine(_said);
		break;
	case kEventPool:
		mazeScreens.drawEventLine(_G(messages).get(kMsgWhoWillWade), _G(messages).get(kMsgToLeave));
		break;
	case kEventRiddle: {
		Common::Array<Common::String> lines;
		lines.push_back(_G(messages).get(kMsgYourAnswer));
		mazeScreens.drawEventPrompt(lines, 0, 4, _typed);
		break;
	}
	case kEventFee: {
		Common::Array<Common::String> lines;
		lines.push_back(_G(messages).get(kMsgFeeIs) + _fee.shown);
		lines.push_back("");
		lines.push_back(_G(messages).get(kMsgWillYouPay) + _G(messages).get(kMsgYesNo));
		mazeScreens.drawEventPrompt(lines, 0);
		break;
	}
	case kEventSphinx: {
		Common::Array<Common::String> lines;
		for (uint i = 0; i < 4; ++i)
			lines.push_back(_G(messages).get(kMsgSphinxFirst + i));
		mazeScreens.drawEventPrompt(lines, 8, 0, _G(messages).get(kMsgSphinxPrompt) + _typed);
		break;
	}
	case kSearching:
		mazeScreens.drawSearching(_searchDots);
		break;
	case kNoOne:
	case kInspect:
		mazeScreens.drawInspect(_found, &_menu);
		break;
	case kInspectWho:
		mazeScreens.drawInspect(_found, nullptr);
		break;
	case kSaid:
		if (!_said.empty())
			mazeScreens.drawMazePopup(_said, _said2);
		break;
	case kDelay:
		mazeScreens.drawDelay(_typed);
		break;
	case kStairs:
		mazeScreens.drawMazePopup(_said, _G(messages).get(kMsgTakeThem));
		break;
	case kQuit:
		mazeScreens.drawMazePopup(_G(messages).get(kMsgQuit));
		break;
	default:
		break;
	}
}

// The glyphs of the arrow of a move
enum {
	kArrowLeft = 0x7a,
	kArrowForward = 0x7b,
	kArrowRight = 0x7c,
	kArrowAround = 0x7d
};

void MazeView::showArrow(const MazeState &from, uint16 glyph, bool step) {
	// The original drew the arrow over the view it was leaving, and it
	// stayed until the next view was drawn: a sign of the move to see
	// without sound
	_arrowFrom = from;
	_arrow = glyph;
	_arrowStep = step;
	_state = kArrow;
	delayFrames(kArrowFrames);
	redraw();
}

void MazeView::arrowDone() {
	_state = kWalking;
	_arrow = 0;
	if (_arrowStep) {
		_arrowStep = false;
		afterStep();
	} else if (!commandEncounter()) {
		redraw();
	}
}

void MazeView::afterStep() {
	Party &party = _G(party);

	// A step taken: the square acts, poison and healing items work
	enterSquare();
	if (g_events->focusedView() != this)
		return;
	if (squareWaits())
		return;

	if (!_G(rules).isWerdna()) {
		// RUNNER 53: a fight comes first; poison then works after it
		_poisonDue = true;
		if (_state == kWalking && stepEncounter())
			return;
		redraw();
		poisonStep();
		return;
	}

	EngineDice dice;
	Maze::poisonAndRegen(party, false, dice);

	// The step may have been the party's last
	if (!Maze::anyoneAlive(party, _G(mazeState)) && _state != kSaid) {
		partyWipedOut();
		return;
	}

	if (_state == kWalking && stepEncounter())
		return;

	redraw();
}

void MazeView::poisonStep() {
	if (_state != kWalking || _encounter >= 0 || g_events->focusedView() != this)
		return;

	Party &party = _G(party);
	if (_poisonDue) {
		EngineDice dice;
		_poisonDue = false;
		Maze::poisonAndRegen(party, _G(rules).poisonEveryStep, dice, &_died);
		if (!Maze::anyoneAlive(party, _G(mazeState))) {
			_died.clear();
			partyWipedOut();
			return;
		}
		redraw();
	}

	// One after the other
	if (!_died.empty()) {
		const uint member = _died.remove_at(0);
		const Common::String &text = _G(messages).get(kMsgHasDied);
		if (!text.empty())
			say(substCaret(text, party.member(member).name));
	}
}

bool MazeView::stepEncounter() {
	// A fight: the guardians of a room for certain, others now and then
	EngineDice dice;
	_encounterKind = Maze::encounter(_G(mazeLevel), _G(mazeState), _G(roomFights), dice);
	if (_encounterKind == kEncounterNone)
		return false;
	_encounter = Maze::pickMonster(_G(mazeLevel), dice);
	_canRun = true;
	say(_G(messages).get(kMsgEncounter));
	return true;
}

void MazeView::commandDone() {
	_state = kWalking;
	if (!commandEncounter())
		redraw();
}

void MazeView::say(const Common::String &text) {
	_said = text;
	_said2.clear();
	_state = kSaid;
	delayFrames(kPauseFrames);
	redraw();
}

void MazeView::timeout() {
	if (_campFirst) {
		_campFirst = false;
		campOpening();
		_fromCamp = true;
		addView(&views()._camp);
		return;
	}

	if (_state == kArrow) {
		arrowDone();
		return;
	}

	if (_state == kSearching) {
		if (_searchDots < _searchPasses) {
			++_searchDots;
			delayFrames(kSearchDotFrames);
		} else if (_found.empty()) {
			_state = kNoOne;
			// SPECIALS does the search, and RUNNER starts again after it
			_poisonDue = !_G(rules).isWerdna();
			delayFrames(kPauseFrames);
		} else {
			_state = kInspect;
			_poisonDue = !_G(rules).isWerdna();
		}
		redraw();
		return;
	}
	if (_state == kNoOne) {
		commandDone();
		return;
	}

	if (_state != kSaid) {
		TownView::timeout();
		return;
	}

	if (_leaveAfterSaid) {
		_leaveAfterSaid = false;
		backToTown();
		return;
	}

	if (afterSaid())
		return;

	if (_encounter >= 0) {
		const int monster = _encounter;
		_encounter = -1;
		_state = kWalking;

		// Wizardry III: L'Kbreth, the last monster, lets a party with
		// the neutral crystal or the orb pass
		if (_G(mazeState).rules.scenario == 3 && monster == (int)_G(monsters).size() - 1 &&
				(Specials::anyoneCarries(_G(party), Specials::kNeutralCrystal) ||
				 Specials::anyoneCarries(_G(party), Specials::kOrbOfEarithin))) {
			_eventLines.clear();
			for (uint id = kMsgGuardianOfBalance; id < kMsgGuardianOfBalance + 3; ++id)
				_eventLines.push_back(_G(messages).get(id));
			_eventPage = 0;
			_eventRefusal = true;
			_eventPicture = TileImage();
			_state = kEventText;
			redraw();
			return;
		}

		BattleView::start(monster, _canRun, _encounterKind);
		return;
	}

	// A pit or a trap may have finished the party
	if (!Maze::anyoneAlive(_G(party), _G(mazeState))) {
		partyWipedOut();
		return;
	}

	_state = kWalking;
	redraw();
}

void MazeView::backToTown() {
	Party &party = _G(party);
	const Goal goal = _G(rules).goal;

	// Who goes first, before those who cannot walk leave the party
	_winner = -1;
	for (uint r = 0; r < party.rosterSize() && party.size() > 0; ++r) {
		if (&party.rosterEntry(r) == &party.member(0))
			_winner = r;
	}

	// Wizardry III: all of the party get a star, those who cannot walk too
	_starParty.clear();
	for (uint r = 0; r < party.rosterSize(); ++r) {
		if (party.memberIndexOf(r) >= 0)
			_starParty.push_back(r);
	}

	if (Maze::returnToTown(party, goal)) {
		if (goal == kGoalOrb) {
			// The question ends the text; the keys follow "!END!"
			_orbKeys = endingText(kMsgCongratulations, false);
			_state = kOrbAsk;
			redraw();
			return;
		}
		endingText(kMsgCongratulations, true);
		_knightsNext = goal == kGoalStaff;
		_stars = false;
		_state = kMainText;
		redraw();
		return;
	}

	g_events->replaceView(&views()._townCastle, true);
}

Common::String MazeView::endingText(uint first, bool withLast) {
	const MessageData &messages = _G(messages);

	// The text ends with a line "!END!"; the one after asks for RETURN
	_mainText.clear();
	uint id = first;
	for (; messages.contains(id) && messages.get(id) != "!END!"; ++id)
		_mainText.push_back(messages.get(id));
	if (!messages.contains(id + 1))
		return Common::String();
	if (withLast) {
		_mainText.push_back("");
		_mainText.push_back(messages.get(id + 1));
	}
	return messages.get(id + 1);
}

bool MazeView::inStarParty(uint rosterIndex) const {
	for (uint i = 0; i < _starParty.size(); ++i) {
		if (_starParty[i] == rosterIndex)
			return true;
	}
	return false;
}

void MazeView::nextKnight(uint from) {
	const Party &party = _G(party);

	// Up to five knights, or six stars, of the others in the roster
	for (uint r = from; _knightsLeft > 0 && r < party.rosterSize(); ++r) {
		const bool other = _stars ? !inStarParty(r) : (int)r != _winner;
		if (other && party.rosterEntry(r).status != kStatusLost) {
			_knight = r;
			_state = kKnights;
			redraw();
			return;
		}
	}

	g_events->replaceView(&views()._townCastle, true);
}

void MazeView::showEventText(int text) {
	_eventLines = Specials::text(_G(messages), text);
	_eventPage = 0;

	if (_eventLines.empty()) {
		eventAfterText();
	} else {
		_state = kEventText;
		redraw();
	}
}

void MazeView::startEvent(uint index) {
	MazeState &state = _G(mazeState);

	_event = Specials::begin(_G(mazeLevel), index);
	storeLevel();
	_eventRefusal = false;
	_eventPicture = TileImage();
	if (!_event.happens)
		return;

	// The kinds of Wizardry III; only the picture comes with its text
	switch (_event.kind) {
	case Specials::kPictureText:
		_G(pictures).load(_event.param, _eventPicture);
		showEventText(_event.text);
		return;

	case Specials::kSendAway:
		if (!Specials::anyoneCarries(_G(party), _event.text)) {
			state.x = _event.param / 100;
			state.y = _event.param % 100;
		}
		return;

	case Specials::kGuardEvil:
	case Specials::kGuardGood:
		if (Specials::crystalGuarded(_G(party), _event.kind)) {
			_encounter = _event.text;
			_encounterKind = kEncounterCorridor;
			_canRun = false;
			say(_G(messages).get(kMsgEncounter));
		}
		return;

	default:
		break;
	}

	// Two kinds say nothing if the party may pass
	if (_event.kind == Specials::kRequireItem || _event.kind == Specials::kAlignmentGate) {
		const bool passes = (_event.kind == Specials::kRequireItem) ?
			Specials::anyoneCarries(_G(party), _event.param) : Specials::gateLetsBy(_G(party), _event.param);
		if (passes)
			return;

		Specials::pushBack(state);
		_eventRefusal = true;
		showEventText(_event.text);
		return;
	}

	// Wizardry II's sphinx: without the one who may answer, only its text
	if (_event.kind == Specials::kSphinx) {
		if (!Specials::sphinxMayTry(_G(party))) {
			_eventRefusal = true;
			showEventText(_event.text);
			return;
		}
		_typed.clear();
		_state = kEventSphinx;
		redraw();
		return;
	}

	showEventText(_event.text);
}

void MazeView::eventGive(int item) {
	if (_G(mazeState).rules.scenario == 3 && Specials::isOneOfAKind(item) &&
			Specials::rosterCarries(_G(party), item)) {
		_state = kWalking;
		redraw();
		return;
	}

	const int member = Specials::giveItem(_G(party), item);
	if (member < 0) {
		_state = kWalking;
	} else {
		_said = substCaret(_G(messages).get(kMsgGotAnItem), _G(party).member(member).name);
		_state = kEventFound;
	}
	redraw();
}

bool MazeView::typeAnswer(uint16 ascii, uint maxLength) {
	if (ascii == kKeyReturn)
		return true;
	if (ascii == kKeyBackspace) {
		if (!_typed.empty())
			_typed.deleteLastChar();
		else
			rejectKey();
	} else if (ascii >= ' ' && ascii < 127 && _typed.size() < maxLength) {
		_typed += (char)ascii;
	} else {
		rejectKey();
	}
	redraw();
	return false;
}

void MazeView::chooseEvent(uint16 ascii) {
	MazeState &state = _G(mazeState);
	Party &party = _G(party);
	const MessageData &messages = _G(messages);

	switch (_state) {
	case kEventPool: {
		if (ascii == kKeyReturn || ascii == kKeyEscape) {
			_state = kWalking;
			redraw();
			return;
		}
		if (ascii < '1' || ascii >= '1' + (int)party.size()) {
			rejectKey();
			return;
		}

		EngineDice dice;
		Specials::wade(party.member(ascii - '1'), _event.param, dice);
		if (!Maze::anyoneAlive(party, state)) {
			partyWipedOut();
			return;
		}
		_state = kWalking;
		redraw();
		return;
	}

	case kEventRiddle:
		if (!typeAnswer(ascii, 38))
			return;
		if (Specials::riddleSolved(messages, _event.param, _typed)) {
			say(messages.get(kMsgCorrect));
		} else {
			Specials::pushBack(state);
			say(messages.get(kMsgWrong));
		}
		return;

	case kEventFee:
		if (ascii == (byte)messages.get(kMsgEventNo)[0]) {
			if (!_fee.destination)
				Specials::pushBack(state);
			_state = kWalking;
			redraw();
		} else if (ascii == (byte)messages.get(kMsgEventYes)[0]) {
			if (Specials::partyGold(party) < _fee.amount) {
				if (!_fee.destination)
					Specials::pushBack(state);
				say(messages.get(kMsgMoreGold));
				return;
			}

			Specials::payFee(party, _fee.amount);
			if (_fee.destination) {
				// Taken where the numbers of that square say
				transfer(_fee.destination);
				if (g_events->focusedView() != this)
					return;
			}
			say(messages.get(kMsgThankYou));
		}
		return;

	case kEventSphinx: {
		const Common::String &prompt = messages.get(kMsgSphinxPrompt);
		if (!typeAnswer(ascii, 38 - MIN<uint>(prompt.size(), 38)))
			return;

		// Right or wrong, the equipment is gone
		Character &c = party.member(0);
		c.itemCount = 0;
		Equip::recalc(c, _G(items));

		if (_typed == messages.get(kMsgSphinxAnswer)) {
			_eventRefusal = false;
			showEventText(_event.param);
		} else {
			say(messages.get(kMsgSphinxFalse));
		}
		return;
	}

	default:
		return;
	}
}

void MazeView::eventAfterText() {
	MazeState &state = _G(mazeState);
	_state = kWalking;

	if (_eventRefusal) {
		redraw();
		return;
	}

	switch (_event.kind) {
	case Specials::kGiveItem:
		eventGive(_event.param);
		return;

	case Specials::kSearch:
		_state = kEventSearch;
		break;

	case Specials::kLightOrArmor:
		Specials::lightOrArmor(state, _event.param);
		break;

	case Specials::kToCastle:
		backToTown();
		return;

	case Specials::kArmRooms:
		_G(roomFights).arm(state.x, state.y, _event.param);
		break;

	case Specials::kPool:
		_state = kEventPool;
		break;

	case Specials::kRiddle:
		_typed.clear();
		_state = kEventRiddle;
		break;

	case Specials::kPayFee:
		_fee = Specials::fee(_G(messages), _event.param);
		_state = kEventFee;
		break;

	case Specials::kSphinx:
		// The answer was right: after the text, the staff
		eventGive(Specials::kStaffOfGnilda);
		return;

	default:
		break;
	}

	redraw();
}

void MazeView::transfer(uint index) {
	MazeState &state = _G(mazeState);
	const MazeLevel &level = _G(mazeLevel);
	const int target = level.aux(0, index);

	// RUNNER 65
	state.previousX = state.x;
	state.previousY = state.y;
	state.previousLevel = state.level;
	state.x = level.aux(2, index);
	state.y = level.aux(1, index);

	if (target != state.level)
		changeLevel(target);
}

void MazeView::changeLevel(int target) {
	_G(mazeState).level = target;
	// Level 0 is the castle
	if (target <= 0) {
		backToTown();
		return;
	}
	loadLevel();
}

void MazeView::enterSquare() {
	MazeState &state = _G(mazeState);
	const MazeLevel &level = _G(mazeLevel);
	Party &party = _G(party);
	const MessageData &messages = _G(messages);
	EngineDice dice;

	const uint index = level.squareIndex(state.x, state.y);
	_G(explored).mark(state.level, state.x, state.y);

	_G(mazeLevel).clearSquareAux();
	if (!squareNumbers(index))
		return;

	switch (level.squareType(index)) {
	case kSquareStairs:
		// Up if they lead to a level above this one
		_said = messages.get(state.isAbove(level.aux(0, index), state.level) ? kMsgStairsUp : kMsgStairsDown);
		_state = kStairs;
		break;

	case kSquarePit:
	case kSquareDamage:
		squareHarm(index, level.squareType(index));
		break;

	case kSquareChute:
		transfer(index);
		if (g_events->focusedView() == this && _state != kMainText && !_leaveAfterSaid)
			say(messages.get(kMsgChute));
		break;

	case kSquareSpinner:
		state.facing = dice.roll(4);
		break;

	case kSquareDark:
		if (level.aux(1, index) == 0)
			state.lightDuration = 0;
		break;

	case kSquareTransfer:
		transfer(index);
		break;

	case kSquareRock:
		// Wizardry III: on level 1 the rock is the lake. The ship in a
		// bottle carries the party; without it, all drown.
		if (state.rules.scenario == 3 && state.level == 1) {
			if (Specials::anyoneCarries(party, Specials::kShipInBottle))
				break;
			for (uint i = 0; i < party.size(); ++i)
				party.member(i).status = kStatusDead;
			_leaveAfterSaid = true;
			say(messages.get(kMsgDrown));
			break;
		}
		// Solid rock: everyone is lost
		for (uint i = 0; i < party.size(); ++i)
			party.member(i).status = kStatusLost;
		while (party.size())
			party.remove(party.size() - 1);
		_leaveAfterSaid = true;
		say(messages.get(kMsgRock));
		break;

	case kSquareFizzle:
		state.spellsFizzle = true;
		break;

	case kSquareElevator:
		_state = kElevator;
		break;

	case kSquareSpecial:
		squareSpecial(index);
		break;

	case kSquareEncounter:
		squareEncounter(index);
		break;

	default:
		break;
	}
}

void MazeView::squareHarm(uint index, uint type) {
	EngineDice dice;
	Maze::squareDamage(_G(party), _G(mazeLevel), index, _G(mazeState).level, dice);
	say(_G(messages).get(type == kSquarePit ? kMsgPit : kMsgOuch));
}

void MazeView::squareSpecial(uint index) {
	startEvent(index);
}

void MazeView::squareEncounter(uint index) {
	MazeState &state = _G(mazeState);
	EngineDice dice;
	const int monster = Maze::fixedEncounter(_G(mazeLevel), state, _G(roomFights), dice);
	storeLevel();
	// Wizardry II: a piece is found once only
	if (monster >= 0 && !Specials::guardianGone(state, monster)) {
		// No running from these
		_encounter = monster;
		_encounterKind = kEncounterGuardians;
		_canRun = false;
		say(_G(messages).get(kMsgEncounter));
	}
}

void MazeView::choose(int result, uint16 ascii) {
	MazeState &state = _G(mazeState);
	const MessageData &messages = _G(messages);
	Party &party = _G(party);

	switch (_state) {
	case kStairs:
		chooseStairs(ascii);
		return;

	case kSearching:
	case kNoOne:
		return;

	case kInspect:
		chooseInspect(result);
		return;

	case kInspectWho:
		chooseInspectWho(ascii);
		return;

	case kMainText:
		chooseMainText(ascii);
		return;

	case kOrbAsk:
		chooseOrbAsk(ascii);
		return;

	case kKnights:
		chooseKnights(ascii);
		return;

	case kElevator:
		chooseElevator(ascii);
		return;

	case kEventText:
		if (ascii != kKeyReturn)
			return;
		restartPress();
		if (_eventNext < _eventLines.size()) {
			_eventPage = _eventNext;
			redraw();
		} else {
			eventAfterText();
		}
		return;

	case kEventSearch:
		chooseEventSearch(ascii);
		return;

	case kEventFound:
		if (ascii != kKeyReturn)
			return;
		_state = kWalking;
		redraw();
		return;

	case kEventPool:
	case kEventRiddle:
	case kEventFee:
	case kEventSphinx:
		chooseEvent(ascii);
		return;

	case kQuit:
		if (ascii == (byte)messages.get(kMsgQuitYes)[0]) {
			Maze::quitHere(party, state);
			backToTown();
			return;
		}
		if (ascii != (byte)messages.get(kMsgQuitNo)[0])
			return;
		commandDone();
		return;

	case kSaid:
		return;

	case kArrow:
		// A key cuts the arrow short and is taken at once, as the
		// original's keyboard buffer kept walking going
		cancelDelay();
		arrowDone();
		if (_state != kWalking || g_events->focusedView() != this)
			return;
		break;

	case kDelay:
		chooseDelay(ascii);
		return;

	default:
		break;
	}

	chooseCommand(ascii);
}

void MazeView::chooseStairs(uint16 ascii) {
	MazeState &state = _G(mazeState);
	const MessageData &messages = _G(messages);

	if (ascii == (byte)messages.get(kMsgYes)[0]) {
		_state = kWalking;
		transfer(_G(mazeLevel).squareIndex(state.x, state.y));
		if (g_events->focusedView() != this)
			return;
	} else if (ascii == (byte)messages.get(kMsgNo)[0]) {
		_state = kWalking;
	} else {
		return;
	}
	redraw();
}

void MazeView::chooseInspect(int result) {
	Party &party = _G(party);

	// "G)ET/l(EAVE": RETURN leaves
	if (result == 0) {
		bool anyone = false;
		for (uint i = 0; i < _found.size(); ++i)
			anyone |= _found[i] != Screens::kNobody;
		if (anyone && !party.isFull())
			_state = kInspectWho;
	} else if (result == 1) {
		commandDone();
		return;
	} else {
		rejectKey();
		return;
	}
	redraw();
}

void MazeView::chooseInspectWho(uint16 ascii) {
	Party &party = _G(party);

	if (ascii == kKeyReturn || ascii == '0') {
		_state = kInspect;
	} else if (ascii >= '1' && ascii <= '0' + (int)_found.size() &&
			_found[ascii - '1'] != Screens::kNobody) {
		Maze::pickUp(party, _found[ascii - '1']);
		_found[ascii - '1'] = Screens::kNobody;
		_state = kInspect;
	} else {
		return;
	}
	redraw();
}

void MazeView::chooseMainText(uint16 ascii) {
	if (ascii != kKeyReturn)
		return;
	if (_knightsNext) {
		_knightsNext = false;
		if (_stars) {
			for (uint i = 0; i < _starParty.size(); ++i) {
				Character &c = _G(party).rosterEntry(_starParty[i]);
				if (c.status != kStatusLost)
					Maze::awardStar(c);
			}
		}
		_knightsLeft = _stars ? 6 : 5;
		nextKnight(0);
		return;
	}
	g_events->replaceView(&views()._townCastle, true);
}

void MazeView::chooseOrbAsk(uint16 ascii) {
	if (_orbKeys.size() < 2 || (ascii != (byte)_orbKeys[0] && ascii != (byte)_orbKeys[1]))
		return;
	// Kept: nothing more comes of it
	if (ascii == (byte)_orbKeys[1]) {
		g_events->replaceView(&views()._townCastle, true);
		return;
	}
	Maze::surrenderOrb(_G(party));
	endingText(kMsgGodsPraised, true);
	_knightsNext = true;
	_stars = true;
	_state = kMainText;
	redraw();
}

void MazeView::chooseKnights(uint16 ascii) {
	const Common::String &keys = _G(messages).get(kMsgKnightKeys);
	if (keys.size() < 2 || (ascii != (byte)keys[0] && ascii != (byte)keys[1]))
		return;
	if (ascii == (byte)keys[0]) {
		Character &c = _G(party).rosterEntry(_knight);
		if (_stars)
			Maze::awardStar(c);
		else
			c.honors |= 1 << kHonorKnight;
		--_knightsLeft;
	}
	nextKnight(_knight + 1);
}

void MazeView::chooseElevator(uint16 ascii) {
	MazeState &state = _G(mazeState);

	const MazeLevel &level = _G(mazeLevel);
	const uint index = level.squareIndex(state.x, state.y);
	const int first = level.aux(2, index), last = level.aux(1, index);

	// RETURN stays on this floor
	if (ascii == kKeyReturn) {
		_state = kWalking;
		redraw();
		return;
	}
	if (ascii < 'A' || ascii > 'A' + (last - first))
		return;

	// Some elevators let the party out at a place at random
	if (level.aux(0, index) > 0) {
		EngineDice dice;
		state.x = dice.roll(MazeLevel::kSize);
		state.y = dice.roll(MazeLevel::kSize);
	}
	state.level = first + (ascii - 'A');
	_state = kWalking;
	if (state.level <= 0) {
		backToTown();
		return;
	}
	if (!loadLevel())
		return;
	_G(roomFights).clearRoom(_G(mazeLevel), state.x, state.y);
	redraw();
}

void MazeView::chooseEventSearch(uint16 ascii) {
	const MessageData &messages = _G(messages);
	Party &party = _G(party);

	if (ascii == (byte)messages.get(kMsgEventNo)[0]) {
		_state = kWalking;
		redraw();
	} else if (ascii == (byte)messages.get(kMsgEventYes)[0]) {
		const int monster = Specials::searchMonster(_event);
		if (monster >= 0) {
			// What was waiting does not let the party run
			_encounter = monster;
			_encounterKind = kEncounterCorridor;
			_canRun = false;
			say(messages.get(kMsgEncounter));
		} else if (Specials::isTrade(_event)) {
			const int member = Specials::trade(party, _event);
			if (member < 0) {
				_said = messages.get(kMsgNotWithoutPayment);
			} else {
				Equip::recalc(party.member(member), _G(items));
				_said = substCaret(messages.get(kMsgTraded), party.member(member).name);
			}
			_state = kEventFound;
			redraw();
		} else if (Specials::searchItem(_event) >= 0) {
			eventGive(Specials::searchItem(_event));
		} else {
			_state = kWalking;
			redraw();
		}
	}
}

void MazeView::chooseDelay(uint16 ascii) {
	if (ascii == kKeyBackspace) {
		if (!_typed.empty())
			_typed.deleteLastChar();
		else
			rejectKey();
	} else if (ascii != kKeyReturn) {
		if (ascii >= ' ' && ascii < 127 && _typed.size() < 2)
			_typed += (char)ascii;
		else
			rejectKey();
	} else {
		// Only digits count, from 1 to 99
		int delay = _typed.empty() ? 0 : 1;
		if (delay) {
			delay = 0;
			for (uint i = 0; i < _typed.size() && delay >= 0; ++i)
				delay = Common::isDigit(_typed[i]) ? delay * 10 + (_typed[i] - '0') : -1;
		}
		if (delay > 0 && delay < 100) {
			_G(messageDelay) = delay;
			// Wizardry IV keeps it in the save record, global 30
			if (_G(rules).isWerdna())
				_G(werdnaGame).setGlobal(30, delay);
		}
		commandDone();
		return;
	}
	redraw();
}

void MazeView::chooseCommand(uint16 ascii) {
	MazeState &state = _G(mazeState);
	const MessageData &messages = _G(messages);
	Party &party = _G(party);

	// The command is the place of the key in a string of the scenario
	const Common::String &keys = messages.get(kMsgKeys);
	int command = -1;
	for (uint i = 0; i < keys.size(); ++i) {
		if ((byte)keys[i] == ascii)
			command = i;
	}
	// The cursor keys need nothing more: they arrive as the codes the
	// original's keyboard driver gives them, and those are in the string
	if (command < 0) {
		otherKey();
		return;
	}

	// Shown under the arrow of a move
	const MazeState from = state;

	// The lights burn down with every drawing of the view, turning included
	if (command < kCmdWindows) {
		if (state.lightDuration > 0)
			--state.lightDuration;
		if (state.monstersIdentified > 0)
			--state.monstersIdentified;
	}

	if (command < kCmdLeft) {
		if (!Maze::forward(state, _G(mazeLevel))) {
			g_engine->speakerCue(WizardryEngine::kCueWall);
			say(messages.get(kMsgWall));
			bumpedWall();
			return;
		}
		// RUNNER 79
		stepped(from);
		state.previousX = from.x;
		state.previousY = from.y;
		state.previousLevel = from.level;
		g_engine->speakerCue(WizardryEngine::kCueStep);
		showArrow(from, kArrowForward, true);
		return;
	} else if (command < kCmdRight) {
		Maze::turn(state, 3);
		showArrow(from, kArrowLeft, false);
		return;
	} else if (command < kCmdAbout) {
		Maze::turn(state, 1);
		showArrow(from, kArrowRight, false);
		return;
	} else if (command < kCmdWindows) {
		Maze::turn(state, 2);
		showArrow(from, kArrowAround, false);
		return;
	} else if (command == kCmdWindows) {
		_windows = !_windows;
		windowsToggled();
		commandDone();
		return;
	} else if (command == kCmdParty) {
		_partyShown = !_partyShown;
		commandDone();
		return;
	} else if (command == kCmdQuit) {
		_state = kQuit;
	} else if (command == kCmdCamp) {
		campOpening();
		_fromCamp = true;
		addView(&views()._camp);
		return;
	} else if (command == kCmdInspect) {
		// Who lies in the room, to be carried along
		_found = Maze::bodiesHere(party, _G(mazeLevel), state, &_searchPasses);
		_searchDots = 0;
		_state = kSearching;
		delayFrames(kSearchDotFrames);
	} else if (command == kCmdDelay) {
		_typed.clear();
		_state = kDelay;
	} else {
		return;
	}

	redraw();
}

} // End of namespace InMaze
} // End of namespace Wizardry
