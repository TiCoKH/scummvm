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
#include "wizardry/views/maze/battle_view.h"
#include "wizardry/views/maze/werdna_battle_view.h"
#include "wizardry/views/werdna_start.h"
#include "wizardry/wizardry.h"

namespace Wizardry {
namespace InMaze {

// SPECIALS 85: riddle texts and the item each gives
static const int kRiddleRewards[][2] = { { 197, 112 }, { 214, 56 } };

// Wizardry IV's specials: what happens is aux 2 (SPECIALS proc 3)
enum {
	kWerdnaGiveItem = 2,      ///< SPECIALS 19: item aux 0 is given
	kWerdnaPool = 3,          ///< SPECIALS 77: a pool, aux 0 its kind
	kWerdnaSearch = 4,        ///< SPECIALS 78: searched, adventurer aux 0 fights
	kWerdnaStory = 12,        ///< SPECIALS 22: four pictures, the text, a fight
	kWerdnaPictures = 13,     ///< SPECIALS 22: up to four pictures and the text
	kForgottenFighter = 493,  ///< SPECIALS 20: the one fought as global 31 = 3
	kWerdnaFountain = 16,     ///< SPECIALS 77 after a fountain's sign
	kTextFountainClosed = 151,
	kTextFountainOpen = 152,
	kFlagFountainOpen = 14,   ///< 2036[14]
	kWerdnaNeedsItem = 5,     ///< SPECIALS 81: past only with item aux 0
	kWerdnaAlignmentGate = 6, ///< SPECIALS 82: aux 0 has a bit per alignment
	kWerdnaLightOrArmor = 7,  ///< SPECIALS 83: after the text, as I-III's
	kWerdnaLevelZero = 8,     ///< SPECIALS 84: counted, the text, then level 0
	kWerdnaArmPatrols = 9,    ///< SPECIALS 94: patrols armed within aux 0 squares
	kWerdnaRiddle = 10,       ///< SPECIALS 85: answers in text aux 0
	kWerdnaFee = 11,          ///< SPECIALS 90: fee in text aux 0, as I-III's
	kRiddleShiftLevel = 12,   ///< SPECIALS 85: text 160 there moves with the square
	kRiddleShiftText = 160,
	kRiddleWrongText = 179,   ///< answers that show text 217 when wrong
	kTextRiddleWrong = 217,
	kWerdnaFloorItem = 100,   ///< to 199: item aux 2 - 99 lies here
	kWerdnaPentagram = 200,   ///< to 299
	kWerdnaGuards = Werdna::kGuardSquare,
	kWerdnaGates = 300,       ///< the gates of hell (SPECIALS 45)
	kWerdnaAltar = 301,       ///< the altar on the ziggurat (SPECIALS 38)
	kWerdnaVoidDoor = 302,    ///< the doorway to the void (SPECIALS 34)
	kVoidX = 1,               ///< where its first key takes Werdna
	kVoidY = 14,
	kFirstSpecialText = 15000, ///< special text n is 50 n on from here
	kSpecialTextStep = 50,
	kTextPentagram = 90
};

// SPECIALS 15 to 51: special texts, then messages
enum {
	kTextGates = 62,
	kPressRow = 22,           ///< SPECIALS 9 after SPECIALS 22
	kTextBribe = 69,
	kTextGatesReform = 78,
	kTextNoRoom = 83,
	kTextInBlackBox = 84,
	kTextBoxFull = 85,
	kTextNoRoomForSword = 87,
	kTextNoRoomForFruit = 88,
	kTextSlotsFull = 89,
	kMsgGatesKeys = 18149,    // B)RIBES, U)SE, R)UN
	kMsgAltar = 170,          // to 176
	kMsgStonesNone = 180,
	kMsgStonesOne = 181,      // and 182
	kMsgStonesTwo = 183,      // and 184
	kMsgOffer = 185,          // and 186
	kMsgAltarKeys = 187,      // G)OLD, I)TEM, L)EAVE, then yes and no
	kMsgHalfGold = 188,
	kMsgVanishes = 189,
	kMsgUponAltar = 190,
	kMsgGold = 191,
	kMsgItem = 192,
	kMsgOfferWhich = 193,     // and 194
	kMsgStonePlaced = 195,    // to 197
	kMsgStoneStruck = 177,    // to 179
	kMsgWerdnaStruck = 215,   // to 217
	kMsgUseWhich = 220,       // and 221
	kMsgSwords = 300,         // to 315
	kMsgWhichSword = 320,     // to 324
	kMsgSwordKeys = 330,
	kMsgTempleWhole = 350,    // the swords are gone
	kHellPicture = 111,       // to 114, side by side
	kHellPictures = 4,
	kItemJeweledFruit = 4,
	kItemFirstSword = 7       // the green, blue and amber swords
};

static bool isPentagram(int kind) {
	return kind >= kWerdnaPentagram && kind < kWerdnaPentagram + 100;
}

enum {
	kMsgYesNo = 100,
	kMsgWillYouWade = 103,
	kMsgGuardians = 210, // Wizardry IV: "SUMMONING THE GUARDIANS"
	kMsgPatrols = 211,   // "LAYING OUT PATROL AREAS!"
	kMsgInsectFumes = 272,
	kMsgTraps = 212,     // "SETTING  UP  THE  TRAPS!"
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
	kMsgWerdnaObtained = 19300,
	kMsgSummonKeys = 125,   // next page, previous page, summon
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
	kMsgQuitNo = 726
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

namespace {

class EngineDice : public Dice {
public:
	uint roll(uint count) override {
		return g_engine->getRandomNumber(count - 1);
	}
};

} // End of anonymous namespace

void MazeView::enter(const MazeState *start, bool inCamp) {
	Party &party = _G(party);
	MazeState &state = _G(mazeState);

	state = start ? *start : MazeState();
	state.lastLevel = _G(scenario).type(kRecordMaze).count;
	state.japanese = hasJapaneseRules(g_engine->getProfile());
	// Japanese Wizardry I and Wizardry II roll seven dice more than the level
	state.trapDice = (state.japanese || g_engine->getGameType() == kWizardry2) ? 7 : 0;
	state.scenario = g_engine->getGameType() - kWizardry1 + 1;
	// PC-98 Wizardry II and III keep some of Wizardry I's ways
	const bool pc98 = g_engine->getPlatform() == Common::kPlatformPC98;
	state.spellsSkipDead = state.scenario >= 2 && !pc98;
	state.asleepStillStand = state.scenario >= 2 && pc98;
	state.doorEdgeGlyph = state.spellsSkipDead ? 0 : 0x80;
	state.knightPieces = (g_engine->getGameType() == kWizardry2) ? Specials::knightPiecesOwned(party) : -1;
	MazeView *view = static_cast<MazeView *>(g_events->findView("Maze"));
	view->_loadedLevel = -1;
	view->_campFirst = inCamp;

	// Everyone goes in with figures worked out afresh; from the castle
	// also with all spells
	for (uint i = 0; i < party.size(); ++i) {
		if (!start)
			Inn::setSpellSlots(party.member(i));
		Equip::recalc(party.member(i), _G(items));
	}

	g_events->replaceView("Maze", true);
}

void MazeView::enterWerdna(const MazeState &place, bool windows, bool party) {
	MazeView *view = static_cast<MazeView *>(g_events->findView("Maze"));
	view->_windows = windows;
	view->_partyShown = party;
	view->_squareFirst = true;
	view->_grenadeOnFocus = false;
	enter(&place);
}

bool MazeView::msgFocus(const FocusMessage &msg) {
	MazeState &state = _G(mazeState);
	EngineDice dice;

	_state = kWalking;
	_encounter = -1;
	_adventurers = -1;
	_killedBySaid = false;
	_grenadeAfterSaid = false;
	_ghostSaid.clear();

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

	// CUTIL 43: running away arms the square of a kind 3 party again;
	// then SPECIALS 95 swaps the square with the one before, and the
	// level is loaded again if that changes it
	if (state.scenario == 4) {
		if (WerdnaBattleView::takeRearm())
			_patrols.armed[state.x][state.y] = true;
		if (WerdnaBattleView::takeRanAway()) {
			SWAP(state.x, state.previousX);
			SWAP(state.y, state.previousY);
			SWAP(state.level, state.previousLevel);
		}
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

	// The original went in by way of the camp menu; it opens once the
	// view has its focus
	if (_campFirst) {
		if (_encounter < 0)
			delayFrames(1);
		else
			_campFirst = false;
	}
	if (_squareFirst && _state == kWalking)
		delayFrames(1);

	// RUNNER 60 starts again after camp or a fight, with a pass of its loop
	if (_grenadeOnFocus) {
		_grenadeOnFocus = false;
		if (state.scenario == 4 && _state == kWalking && !_campFirst && !_squareFirst)
			commandDone();
	}

	return TownView::msgFocus(msg);
}

bool MazeView::msgKeypress(const KeypressMessage &msg) {
	// Tab shows the automap, only while the party waits for a command
	if (msg.keycode == Common::KEYCODE_TAB) {
		if (_state == kWalking && ConfMan.getBool("automap"))
			addView("Maze.Map");
		return true;
	}
	return TownView::msgKeypress(msg);
}

bool MazeView::tick() {
	// RUNNER 52: the ghost of Trebor moves while Werdna waits for a command
	if (_G(mazeState).scenario == 4 && _state == kWalking) {
		if (_ghostAfterKey) {
			_ghostAfterKey = false;
			moveGhost();
		} else if (++_idleFrames >= kGhostIdleFrames) {
			_idleFrames = 0;
			moveGhost();
		}
	} else {
		// The count starts afresh with each wait for a command
		_idleFrames = 0;
	}

	if (_G(mazeState).scenario == 4 && _state == kEventText) {
		if (++_pressFrames >= kPressBlinkFrames) {
			_pressFrames = 0;
			_pressHidden = !_pressHidden;
			redraw();
		}
	} else {
		_pressFrames = 0;
		_pressHidden = false;
	}
	return TownView::tick();
}

void MazeView::moveGhost() {
	if (_G(werdnaGame).ghostGone())
		return;

	EngineDice dice;
	const Werdna::GhostMove move = Werdna::moveGhost(_ghost, _G(mazeState), dice);
	if (move == Werdna::kGhostSilent)
		return;

	_ghostSaid = _G(messages).get(_ghost.message);
	if (move == Werdna::kGhostCatches) {
		// SHOPS 5
		_G(party).member(0).status = kStatusDead;
		_state = kCaught;
		_caughtWindow = false;
		delayFrames(kPauseFrames * 2);
	}
	redraw();
}

bool MazeView::loadLevel() {
	const int level = _G(mazeState).level;
	Common::Array<MazeLevel> &levels = _G(mazeLevels);

	// The levels are kept as they are played, since they change
	if (levels.empty()) {
		for (int n = 1; n <= 64; ++n) {
			MazeLevel one;
			if (!one.load(_G(scenario), n))
				break;
			levels.push_back(one);
		}
	}
	if (level < 1 || level > (int)levels.size())
		error("There is no level %d in the maze", level);
	_G(mazeLevel) = levels[level - 1];

	// RUNNER 1: the wall the jeweled fruit blew open stays open, and the
	// jail card takes Werdna out of a closed square
	if (_G(mazeState).scenario == 4) {
		if (level == 2 && _G(werdnaGame).wallBlown())
			Werdna::blowWall(_G(mazeLevel));
		EngineDice dice;
		Werdna::leaveJail(_G(mazeState), _G(mazeLevel), _G(werdnaGame), dice);
	}

	// Coming to a level, it is decided afresh which rooms are guarded,
	// and a field where spells fizzle is left behind
	if (_loadedLevel != level) {
		EngineDice dice;
		const bool arriving = _loadedLevel >= 0;
		_loadedLevel = level;
		_G(roomFights).reset(_G(mazeLevel), dice);
		_G(mazeState).spellsFizzle = false;

		// UTILITIE 2: the ghost of Trebor starts afresh on each level,
		// the adventurers slain come back (UTILITIE 8), and UTILITIE 4
		// lays out the patrols and traps
		if (_G(mazeState).scenario == 4) {
			Werdna::placeGhost(_ghost, dice);
			_G(adventurerFates).reset(level);
			Werdna::layOutPatrols(_patrols, _G(mazeLevel), dice);
			_ghostSaid.clear();
			_ghostAfterKey = false;
			_idleFrames = 0;
			_state = kGuardians;
			delayFrames(kGuardianFrames);
		}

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

void MazeView::drawBackground(TownScreens &screens) {
	// Everything is drawn in drawTown()
}

void MazeView::drawTown(TownScreens &screens) {
	MazeState &state = _G(mazeState);

	// Wherever the party is shown is a square it stands on
	const MazeState &shown = (_state == kArrow) ? _arrowFrom : state;
	_G(explored).mark(shown.level, shown.x, shown.y);

	// Wizardry IV: S)TATUS shows the party with the windows off too
	const bool party = _partyShown && (_windows || state.scenario == 4);
	screens.drawMaze(_G(mazeLevel), shown, _windows, party,
		(_state == kArrow) ? _arrow : 0);

	switch (_state) {
	case kMainText:
	case kOrbAsk:
		screens.drawMainText(_mainText);
		break;
	case kKnights: {
		Common::Array<Common::String> lines;
		lines.push_back(substCaret(_G(messages).get(kMsgMakeKnight), _G(party).rosterEntry(_knight).name));
		screens.drawMainText(lines);
		break;
	}
	case kElevator: {
		const uint index = _G(mazeLevel).squareIndex(state.x, state.y);
		if (state.scenario == 4) {
			screens.drawWerdnaElevator(Werdna::elevatorButton(_G(mazeLevel).aux(2, index)),
				Werdna::elevatorButton(_G(mazeLevel).aux(1, index)));
			break;
		}
		screens.drawElevator(_G(mazeLevel).aux(1, index) - _G(mazeLevel).aux(2, index) + 1);
		break;
	}
	case kEventText:
		if (!_scenePictures.empty())
			screens.drawWerdnaStory(_scenePictures, 0, 0);
		_eventNext = screens.drawEventText(_eventLines, _eventPage,
			_eventPicture.empty() ? nullptr : &_eventPicture, !_pressHidden, _pressAtBottom ? kPressRow : -1);
		break;
	case kWade:
		screens.drawEventLine("", _G(messages).get(kMsgWillYouWade) + _G(messages).get(kMsgYesNo));
		break;
	case kVoidDoor:
		screens.drawEventText(Specials::text(_G(messages), _event.text), 0, nullptr, false);
		break;
	case kGates:
	case kGatesEnter:
		screens.drawEventText(Specials::text(_G(messages), _state == kGates ?
			kTextGates : Werdna::kTextGatesOpen), 0, nullptr, false);
		break;
	case kAltar:
	case kAltarGold:
	case kAltarSwords:
	case kSceneLines:
		screens.drawWerdnaLines(_sceneLines, (_state == kSceneLines) ? _sceneLines.size() + 2 : 23,
			_state == kSceneLines);
		break;
	case kItemChoice:
		if (_event.kind == kWerdnaGates)
			screens.drawEventText(Specials::text(_G(messages), kTextGates), 0, nullptr, false);
		else
			screens.drawWerdnaLines(_sceneLines, 23, false);
		screens.drawItemChoices(_G(party).member(0), _itemChoices,
			(_event.kind == kWerdnaGates) ? kMsgUseWhich : kMsgOfferWhich);
		break;
	case kEventSearch:
		screens.drawEventLine("", _G(messages).get(kMsgWillYouSearch) + _G(messages).get(kMsgYesNo));
		break;
	case kEventFound:
		screens.drawEventLine(_said);
		break;
	case kEventPool:
		screens.drawEventLine(_G(messages).get(kMsgWhoWillWade), _G(messages).get(kMsgToLeave));
		break;
	case kEventRiddle: {
		Common::Array<Common::String> lines;
		lines.push_back(_G(messages).get(kMsgYourAnswer));
		screens.drawEventPrompt(lines, 0, 4, _typed);
		break;
	}
	case kEventFee: {
		Common::Array<Common::String> lines;
		lines.push_back(_G(messages).get(kMsgFeeIs) + _fee.shown);
		lines.push_back("");
		lines.push_back(_G(messages).get(kMsgWillYouPay) + _G(messages).get(kMsgYesNo));
		screens.drawEventPrompt(lines, 0);
		break;
	}
	case kEventSummon:
		screens.drawSummon(_summonChosen, _summonPage, _pentagram.pages, _G(monsters).size());
		break;
	case kEventSphinx: {
		Common::Array<Common::String> lines;
		for (uint i = 0; i < 4; ++i)
			lines.push_back(_G(messages).get(kMsgSphinxFirst + i));
		screens.drawEventPrompt(lines, 8, 0, _G(messages).get(kMsgSphinxPrompt) + _typed);
		break;
	}
	case kInspect:
		screens.drawInspect(_found, &_menu);
		break;
	case kInspectWho:
		screens.drawInspect(_found, nullptr);
		break;
	case kSaid:
		if (!_said.empty())
			screens.drawMazePopup(_said, _said2);
		break;
	case kIndError:
		// RUNNER 74: not a message of the game's file
		screens.drawMazePopup("IND ERR");
		break;
	case kDelay:
		screens.drawDelay(_typed);
		break;
	case kStairs:
		screens.drawMazePopup(_said, _G(messages).get(kMsgTakeThem));
		break;
	case kQuit:
		screens.drawMazePopup(_G(messages).get(kMsgQuit));
		break;
	case kGuardians:
		screens.drawWerdnaLoading(kMsgGuardians, 6);
		break;
	case kPatrols:
		screens.drawWerdnaLoading(kMsgPatrols, 12);
		break;
	case kTraps:
		screens.drawWerdnaLoading(kMsgTraps, 18);
		break;
	case kCaught:
		if (_caughtWindow)
			screens.drawWerdnaCaught();
		else
			screens.drawMazePopup(_ghostSaid);
		break;
	case kWalking:
		if (!_ghostSaid.empty())
			screens.drawMazePopup(_ghostSaid);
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
	} else if (_G(mazeState).scenario != 4 || (!werdnaEncounter(false) && !werdnaGrenade())) {
		redraw();
	}
}

void MazeView::afterStep() {
	MazeState &state = _G(mazeState);
	Party &party = _G(party);

	// A step taken: the square acts, poison and healing items work
	enterSquare();
	if (g_events->focusedView() != this)
		return;
	if (_state == kIndError) {
		_indErrorStep = true;
		return;
	}

	EngineDice dice;
	Maze::poisonAndRegen(party, dice);

	// The step may have been the party's last
	if (!Maze::anyoneAlive(party, _G(mazeState)) && _state != kSaid) {
		partyWipedOut();
		return;
	}

	// A fight: the guardians of a room for certain, others now and then
	if (_state == kWalking && state.scenario == 4) {
		if (werdnaEncounter(true) || werdnaGrenade())
			return;
	} else if (_state == kWalking) {
		_encounterKind = Maze::encounter(_G(mazeLevel), state, _G(roomFights), dice);
		if (_encounterKind != kEncounterNone) {
			_encounter = Maze::pickMonster(_G(mazeLevel), dice);
			_canRun = true;
			say(_G(messages).get(kMsgEncounter));
			return;
		}
	}

	redraw();
}

bool MazeView::werdnaEncounter(bool stepped) {
	// RUNNER 60, then 58 and 59
	const MazeState &state = _G(mazeState);
	EngineDice dice;
	if (!Werdna::encounterChance(_patrols, _G(mazeLevel), state, stepped, dice))
		return false;

	const Werdna::Encounter met = Werdna::meetAdventurers(_patrols, _G(mazeLevel), state, stepped,
		state.previousX, state.previousY, _G(adventurerFates), _G(werdnaGame).noPatrols(), dice);
	if (met.first < 0)
		return false;
	_adventurers = met.first;
	_adventurerKind = met.kind;
	_adventurersWander = true;
	say(_G(messages).get(kMsgEncounter));
	return true;
}

bool MazeView::werdnaGrenade() {
	const Werdna::Grenade grenade = Werdna::tickGrenade(_G(mazeState), _G(werdnaGame));
	if (!grenade.message)
		return false;

	if (grenade.wallBlown && _G(mazeState).level == 2)
		Werdna::blowWall(_G(mazeLevel));
	if (grenade.werdnaKilled) {
		Character &werdna = _G(party).member(0);
		werdna.hp = 0;
		werdna.status = kStatusDead;
		_killedBySaid = true;
	}
	say(_G(messages).get(grenade.message));
	return true;
}

void MazeView::werdnaHarm(uint index, uint type) {
	enum {
		kMsgFlying = 728,
		kMsgLevitatePit = 729,
		kMsgFellOneStory = 730,
		kMsgFellTwoStories = 731,
		kMsgLandMine = 732,
		kMsgLevitateMines = 733,
		kMsgZiggurat = 2509,
		kMineLevel = 9,
		kZigguratLevel = 8
	};
	MazeState &state = _G(mazeState);
	const MazeLevel &level = _G(mazeLevel);
	Character &werdna = _G(party).member(0);
	const bool flying = Werdna::levitates(state, _G(werdnaGame));
	EngineDice dice;
	uint message;

	if (type == kSquarePit) {
		if (flying) {
			say(_G(messages).get(state.level == kMineLevel ? kMsgLevitateMines : kMsgLevitatePit));
			return;
		}
		const int aux1 = level.aux(1, index);
		if (aux1 < 0) {
			message = (aux1 == -1) ? kMsgFellOneStory : kMsgFellTwoStories;
			_fallAfterSaid = Werdna::fallTarget(state.level, -aux1);
		} else {
			message = (state.level == kMineLevel) ? kMsgLandMine : kMsgPit;
		}
		Werdna::squareDamage(werdna, level, index, dice);
	} else if (state.level == kZigguratLevel) {
		// The edge of the ziggurat: a square to the south, unless flying
		if (flying) {
			say(_G(messages).get(kMsgFlying));
			return;
		}
		Werdna::squareDamage(werdna, level, index, dice);
		state.y = (state.y + MazeLevel::kSize - 1) % MazeLevel::kSize;
		_squareAfterSaid = true;
		message = kMsgZiggurat;
	} else {
		Werdna::squareDamage(werdna, level, index, dice);
		message = kMsgOuch;
	}

	_killedBySaid = werdna.status >= kStatusDead;
	say(_G(messages).get(message));
}

void MazeView::commandDone() {
	// Every pass of RUNNER 60's loop tests for adventurers, then counts the fruit
	_state = kWalking;
	if (_G(mazeState).scenario == 4 && (werdnaEncounter(false) || werdnaGrenade()))
		return;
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
	if (_state == kGuardians) {
		_state = kPatrols;
		delayFrames(kPatrolFrames);
		redraw();
		return;
	}
	if (_state == kPatrols) {
		_state = kTraps;
		delayFrames(kTrapFrames);
		redraw();
		return;
	}
	if (_state == kTraps) {
		_state = kWalking;
		// The special of the square acts; on any other square the maze shows
		if (_squareFirst)
			timeout();
		if (_state == kWalking && g_events->focusedView() == this)
			redraw();
		return;
	}

	if (_state == kCaught) {
		if (_caughtWindow) {
			WerdnaStart::nightmares(true);
		} else {
			_caughtWindow = true;
			delayFrames(kPauseFrames * 3);
			redraw();
		}
		return;
	}

	if (_campFirst) {
		_campFirst = false;
		_grenadeOnFocus = true;
		addView("Camp");
		return;
	}

	if (_squareFirst) {
		_squareFirst = false;
		const uint index = _G(mazeLevel).squareIndex(_G(mazeState).x, _G(mazeState).y);
		if (_G(mazeLevel).squareType(index) == kSquareSpecial)
			startWerdnaEvent(index);
		else if (_G(mazeLevel).squareType(index) == kSquareEncounter)
			startWerdnaEncounter(index);
		return;
	}

	if (_state == kArrow) {
		arrowDone();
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

	if (_killedBySaid) {
		_killedBySaid = false;
		_fallAfterSaid = 0;
		_squareAfterSaid = false;
		WerdnaStart::nightmares(false);
		return;
	}
	if (_fallAfterSaid) {
		// RUNNER 61: the same square, the level below
		_G(mazeState).level = _fallAfterSaid;
		_fallAfterSaid = 0;
		_state = kWalking;
		loadLevel();
		redraw();
		return;
	}
	if (_squareAfterSaid) {
		_squareAfterSaid = false;
		_state = kWalking;
		enterSquare();
		if (_state == kWalking && g_events->focusedView() == this)
			redraw();
		return;
	}
	if (_grenadeAfterSaid) {
		_grenadeAfterSaid = false;
		commandDone();
		return;
	}
	if (_werdnaNext != kNextNone || !_werdnaTexts.empty()) {
		werdnaContinue();
		return;
	}

	if (_encounter >= 0) {
		const int monster = _encounter;
		_encounter = -1;
		_state = kWalking;

		// Wizardry III: L'Kbreth, the last monster, lets a party with
		// the neutral crystal or the orb pass
		if (_G(mazeState).scenario == 3 && monster == (int)_G(monsters).size() - 1 &&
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

	if (_adventurers >= 0) {
		const int first = _adventurers;
		_adventurers = -1;
		_state = kWalking;
		if (WerdnaBattleView::start(first, _adventurerKind, _adventurersWander))
			_grenadeOnFocus = true;
		else
			redraw();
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

	// Wizardry IV has no town: the game is over
	if (_G(mazeState).scenario == 4) {
		g_events->replaceView("Title", true);
		return;
	}
	const Maze::Goal goal = g_engine->goal();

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
		if (goal == Maze::kGoalOrb) {
			// The question ends the text; the keys follow "!END!"
			_orbKeys = endingText(kMsgCongratulations, false);
			_state = kOrbAsk;
			redraw();
			return;
		}
		endingText(kMsgCongratulations, true);
		_knightsNext = goal == Maze::kGoalStaff;
		_stars = false;
		_state = kMainText;
		redraw();
		return;
	}

	g_events->replaceView("Town.Castle", true);
}

Common::String MazeView::endingText(uint first, bool withLast) {
	const MessageFile &messages = _G(messages);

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

	g_events->replaceView("Town.Castle", true);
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

void MazeView::startWerdnaEvent(uint index) {
	MazeLevel &level = _G(mazeLevel);
	const int kind = level.aux(2, index);
	const int text = level.aux(1, index);

	_eventRefusal = false;
	_eventPicture = TileImage();
	_event.kind = Specials::kNothing;
	_event.text = -1;
	_event.param = 0;
	_event.happens = true;

	if (kind == kWerdnaGuards) {
		// RUNNER 72: guards wait while their square is armed, and their
		// patrol leaves as soon as the fight begins (RUNNER 53)
		const MazeState &state = _G(mazeState);
		if (!_patrols.armed[state.x][state.y] || fumesKeepAway())
			return;
		if (_G(werdnaGame).noPatrols() && state.level == 1)
			return;
		_adventurers = text;   // aux 1: the first of them
		_adventurerKind = (level.aux(0, index) == -2) ? Werdna::kPartyForgotten : Werdna::kPartyFixed;
		_adventurersWander = false;
		_G(adventurerFates).revive(text);
		Werdna::clearPatrol(_patrols, level, state.x, state.y, true);
		say(_G(messages).get(kMsgEncounter));
	} else if (kind == Specials::kTextOnly) {
		_event = Specials::begin(level, index);
		storeLevel();
		if (_event.happens)
			showEventText(_event.text);
	} else if (kind == kWerdnaStory || kind == kWerdnaPictures) {
		werdnaStory(kind, level.aux(0, index), text);
	} else if (kind == kWerdnaPool || kind == kWerdnaFountain) {
		// SPECIALS 77: a fountain is open once item aux 1 % 100 has been
		// worn there, and then shows text aux 1 / 100 first
		WerdnaSaveGame &game = _G(werdnaGame);
		_werdnaTexts.clear();
		_werdnaPool = level.aux(0, index);
		_werdnaNext = kNextWade;
		if (kind == kWerdnaPool) {
			_werdnaTexts.push_back(kFirstSpecialText + kSpecialTextStep * text);
		} else if (game.flag(kFlagFountainOpen) == 1 ||
				Werdna::hasItem(_G(party).member(0), text % 100, true, game)) {
			game.setFlag(kFlagFountainOpen, 1);
			_werdnaTexts.push_back(kFirstSpecialText + kSpecialTextStep * (text / 100));
			_werdnaTexts.push_back(kFirstSpecialText + kSpecialTextStep * kTextFountainOpen);
		} else {
			_werdnaTexts.push_back(kFirstSpecialText + kSpecialTextStep * kTextFountainClosed);
			_werdnaNext = kNextLeave;
		}
		werdnaContinue();
	} else if (kind == kWerdnaSearch) {
		// SPECIALS 6 and 78: nothing at 0, nor once that one has fallen;
		// aux 0 below 0 has no square in the data
		const int who = level.aux(0, index);
		if (who <= 0 || _G(adventurerFates).status(who) != kStatusOk)
			return;
		_event.kind = Specials::kSearch;
		_event.text = text;
		_event.param = who;
		showEventText(text);
	} else if (kind == kWerdnaNeedsItem) {
		if (!Werdna::hasItem(_G(party).member(0), level.aux(0, index), false, _G(werdnaGame)))
			werdnaGoBack(text);
	} else if (kind == kWerdnaLevelZero) {
		// SPECIALS 6 counts aux 0 down and proc 3 shows the text. SPECIALS
		// 84 then sets level 0, which IV has not got (RUNNER 1 would read
		// maze record -1), so Werdna stays where he is.
		_event = Specials::begin(level, index);
		storeLevel();
		_event.kind = Specials::kNothing;
		if (_event.happens) {
			_werdnaTexts.clear();
			_werdnaNext = kNextNone;
			showEventText(_event.text);
		}
	} else if (kind == kWerdnaArmPatrols) {
		// The squares around wrap at the maze edges; Werdna's own stays clear
		const MazeState &state = _G(mazeState);
		const int size = MazeLevel::kSize;
		int reach = level.aux(0, index);
		for (int i = -reach; i <= reach; i++)
			for (int j = -reach; j <= reach; j++)
				_patrols.armed[((state.x + i) % size + size) % size]
						[((state.y + j) % size + size) % size] = true;
		_patrols.armed[state.x][state.y] = false;
		_werdnaTexts.clear();
		_werdnaNext = kNextNone;
		_event.kind = Specials::kNothing;
		showEventText(text);
	} else if (kind == kWerdnaFee) {
		// Proc 3 shows the text first
		_werdnaTexts.clear();
		_werdnaNext = kNextNone;
		_event.kind = Specials::kPayFee;
		_event.param = level.aux(0, index);
		showEventText(text);
	} else if (kind == kWerdnaRiddle) {
		werdnaRiddle(level.aux(0, index), text);
	} else if (kind == kWerdnaLightOrArmor) {
		// Proc 3 shows the text first
		_werdnaTexts.clear();
		_werdnaNext = kNextNone;
		_event.kind = Specials::kLightOrArmor;
		_event.param = level.aux(0, index);
		showEventText(text);
	} else if (kind == kWerdnaAlignmentGate) {
		if (!Werdna::alignmentLetsBy(_G(party).member(0), level.aux(0, index)))
			werdnaGoBack(text);
	} else if (kind == kWerdnaGiveItem || (kind >= kWerdnaFloorItem && kind < kWerdnaPentagram)) {
		// SPECIALS 19 and 30: nothing at all if he has it already
		_werdnaTexts.clear();
		werdnaGive((kind == kWerdnaGiveItem) ? level.aux(0, index) : kind - kWerdnaFloorItem + 1,
			kTextSlotsFull, text);
		_werdnaNext = kNextLeave;
		werdnaContinue();
	} else if (isPentagram(kind)) {
		_event.kind = kind;
		showEventText(kTextPentagram);
	} else if (kind == kWerdnaVoidDoor) {
		_event.text = text;
		_event.param = level.aux(0, index);
		_state = kVoidDoor;
		redraw();
	} else if (kind == kWerdnaGates || kind == kWerdnaAltar) {
		_werdnaTexts.clear();
		_werdnaNext = kNextNone;
		_scenePictures.clear();
		_gatesStep = 0;
		if (kind == kWerdnaGates)
			werdnaGates();
		else
			werdnaAltar();
	}
}

void MazeView::werdnaStory(int kind, int aux0, int text) {
	enum {
		kFirstFighter = 200,
		kFallbackPicture = 111
	};

	Common::Array<int> pictures;
	_storyFighter = -1;
	if (kind == kWerdnaPictures) {
		// Below 0 one picture, else four from aux 0
		if (aux0 < 0) {
			pictures.push_back(-aux0);
		} else {
			for (int i = 0; i < 4; ++i)
				pictures.push_back(aux0 + i);
		}
	} else {
		// aux 0 % 100 picks four, aux 0 / 100 the adventurer (SPECIALS 21:
		// nothing at all once he has fallen)
		const int a = ABS(aux0);
		int first = 1 + 4 * (a % 100);
		if (first == 1)
			first = kFallbackPicture;
		const int who = a / 100;
		if (who != 0) {
			if (_G(adventurerFates).status(who + kFirstFighter) != kStatusOk)
				return;
			_storyFighter = who + kFirstFighter;
		}
		for (int i = 0; i < 4; ++i)
			pictures.push_back(first + i);
	}

	_scenePictures.resize(pictures.size());
	for (uint i = 0; i < pictures.size(); ++i)
		_G(pictures).load(pictures[i], _scenePictures[i]);
	_werdnaTexts.clear();
	_werdnaNext = (_storyFighter >= 0) ? kNextFight : kNextLeave;
	_pressAtBottom = true;
	showEventText(text);
}

void MazeView::werdnaGoBack(int text) {
	// SPECIALS 24; the square before itself stays as it was
	MazeState &state = _G(mazeState);
	state.x = state.previousX;
	state.y = state.previousY;
	if (state.level != state.previousLevel) {
		state.level = state.previousLevel;
		loadLevel();
	}
	if (text < 0) {
		redraw();
		return;
	}
	_eventRefusal = true;
	showEventText(text);
}

void MazeView::werdnaRiddle(int answers, int text) {
	// Squares of level 12 that move text 160 and its answers on by 2 each
	static const int kShifts[][2] = {
		{ 11, 19 }, { 18, 15 }, { 2, 15 }, { 18, 12 }, { 2, 11 },
		{ 12, 9 }, { 18, 7 }, { 2, 6 }, { 10, 4 }, { 10, 0 }
	};
	const MazeState &state = _G(mazeState);
	const Character &werdna = _G(party).member(0);
	// No riddle once its reward is carried
	for (uint i = 0; i < ARRAYSIZE(kRiddleRewards); ++i)
		if (text == kRiddleRewards[i][0] && Werdna::hasItem(werdna, kRiddleRewards[i][1], false, _G(werdnaGame)))
			return;

	if (state.level == kRiddleShiftLevel && text == kRiddleShiftText) {
		for (uint i = 0; i < ARRAYSIZE(kShifts); ++i) {
			if (state.x == kShifts[i][0] && state.y == kShifts[i][1]) {
				text += 2 * i;
				answers += 2 * i;
			}
		}
	}

	_werdnaTexts.clear();
	_werdnaNext = kNextNone;
	_event.kind = Specials::kRiddle;
	_event.text = text;
	_event.param = answers;
	showEventText(text);
}

void MazeView::werdnaAnswer() {
	const MessageFile &messages = _G(messages);
	if (Specials::riddleSolved(messages, _event.param, _typed)) {
		// SPECIALS 86: the reward goes in quietly
		for (uint i = 0; i < ARRAYSIZE(kRiddleRewards); ++i)
			if (_event.text == kRiddleRewards[i][0])
				Werdna::giveItem(_G(party).member(0), kRiddleRewards[i][1], _G(werdnaGame));
		say(messages.get(kMsgCorrect));
		return;
	}

	_werdnaTexts.clear();
	if (_event.param == kRiddleWrongText)
		_werdnaTexts.push_back(kFirstSpecialText + kSpecialTextStep * kTextRiddleWrong);
	_werdnaNext = kNextBack;
	say(messages.get(kMsgWrong));
}

void MazeView::werdnaFee(uint16 ascii) {
	// SPECIALS 90; with no square to go to, Werdna goes back
	const MessageFile &messages = _G(messages);
	Character &werdna = _G(party).member(0);
	if (ascii == (byte)messages.get(kMsgEventNo)[0]) {
		_state = kWalking;
		if (_fee.destination)
			redraw();
		else
			werdnaGoBack(-1);
	} else if (ascii == (byte)messages.get(kMsgEventYes)[0]) {
		if (werdna.gold < _fee.amount) {
			if (!_fee.destination)
				_werdnaNext = kNextBack;
			say(messages.get(kMsgMoreGold));
			return;
		}
		werdna.gold -= _fee.amount;
		if (_fee.destination)
			_werdnaNext = kNextFeePaid;
		say(messages.get(kMsgThankYou));
	}
}

void MazeView::startWerdnaEncounter(uint index) {
	// RUNNER 70: the adventurers of aux 2, or one of the aux 1 after it,
	// wait while the square is armed, aux 0 times or for ever
	MazeLevel &level = _G(mazeLevel);
	const MazeState &state = _G(mazeState);
	const int times = level.aux(0, index);
	if (times == 0 || !_patrols.armed[state.x][state.y] || fumesKeepAway())
		return;

	EngineDice dice;
	int first = level.aux(2, index);
	if (level.aux(1, index) > 1)
		first += dice.roll(level.aux(1, index));
	// Slain already: the patrol stays, as the square itself ends it
	if (_G(adventurerFates).isSlain(first)) {
		Werdna::clearPatrol(_patrols, level, state.x, state.y);
		return;
	}

	Werdna::clearPatrol(_patrols, level, state.x, state.y, true);
	// The count is the kind's own, whatever RUNNER 74 gave
	const int left = level.ownAux(0, index);
	if (left > 0) {
		level.setAux(0, index, left - 1);
		if (left == 1)
			level.setSquareType(index, kSquareNormal);
	}
	storeLevel();

	_adventurers = first;
	_adventurerKind = Werdna::kPartyFixed;
	_adventurersWander = false;
	say(_G(messages).get(kMsgEncounter));
}

bool MazeView::fumesKeepAway() {
	WerdnaSaveGame &game = _G(werdnaGame);
	if (_G(mazeState).level != 6 || game.insectFumes() <= 0)
		return false;
	game.setInsectFumes(game.insectFumes() - 1);
	say(_G(messages).get(kMsgInsectFumes));
	return true;
}

void MazeView::startSummon() {
	Werdna::restore(_G(party).member(0), _G(mazeState).level);
	_pentagram = Werdna::pentagram(_event.kind, _G(monsters).size());
	_summonPage = 0;
	_summonChosen.clear();
	_state = kEventSummon;
	redraw();
}

void MazeView::chooseSummon(uint16 ascii) {
	Common::String keys = _G(messages).get(kMsgSummonKeys);
	if (keys.size() < 3)
		keys = "NPS";

	if (ascii == (byte)keys[1]) {
		if (_summonPage > 0)
			--_summonPage;
	} else if (ascii == kKeyReturn || ascii == (byte)keys[0]) {
		if (_summonPage + 1 < _pentagram.pages)
			++_summonPage;
	} else if (ascii >= 'A' && ascii < 'A' + Werdna::kMonstersPerPage) {
		const uint id = _summonPage * Werdna::kMonstersPerPage + (ascii - 'A');
		if (id >= _G(monsters).size())
			return;
		bool wasChosen = false;
		for (uint i = 0; i < _summonChosen.size() && !wasChosen; ++i) {
			if (_summonChosen[i] == id) {
				_summonChosen.remove_at(i);
				wasChosen = true;
			}
		}
		if (!wasChosen && _summonChosen.size() < Werdna::kGroupCount)
			_summonChosen.push_back(id);
	} else if (ascii == (byte)keys[2] && _summonChosen.size() == Werdna::kGroupCount) {
		// The groups are made in the order of the monsters
		Common::sort(_summonChosen.begin(), _summonChosen.end());
		EngineDice dice;
		_G(party).setSummoned(Werdna::summon(_summonChosen, _pentagram, _G(monsters),
			_G(messages), dice));
		_state = kWalking;
	} else {
		return;
	}
	redraw();
}

void MazeView::eventGive(int item) {
	if (_G(mazeState).scenario == 3 && Specials::isOneOfAKind(item) &&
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

void MazeView::werdnaGates() {
	_event.kind = kWerdnaGates;
	_state = kGates;
	redraw();
}

void MazeView::werdnaAltar() {
	const MessageFile &messages = _G(messages);
	const WerdnaSaveGame &game = _G(werdnaGame);
	_event.kind = kWerdnaAltar;
	_sceneLines.clear();

	const int stones = Werdna::stonesOnAltar(game);
	if (stones == 3) {
		if (Werdna::hasSword(_G(party).member(0), game)) {
			_werdnaNext = kNextLeave;
			showWerdnaText(kMsgTempleWhole);
			return;
		}
		for (uint msg = kMsgSwords; messages.contains(msg); ++msg)
			_sceneLines.push_back(messages.get(msg));
		for (uint msg = kMsgWhichSword; messages.contains(msg); ++msg)
			_sceneLines.push_back(messages.get(msg));
		_state = kAltarSwords;
		redraw();
		return;
	}

	for (uint msg = kMsgAltar; messages.contains(msg); ++msg)
		_sceneLines.push_back(messages.get(msg));
	_sceneLines.push_back("");
	const uint first = (stones == 0) ? kMsgStonesNone : (stones == 1 ? kMsgStonesOne : kMsgStonesTwo);
	for (uint msg = first; msg <= first + (stones ? 1 : 0); ++msg)
		_sceneLines.push_back(messages.get(msg));
	_sceneLines.push_back("");
	_sceneLines.push_back(messages.get(kMsgOffer));
	_sceneLines.push_back(messages.get(kMsgOffer + 1));
	_sceneLines.push_back("");
	_state = kAltar;
	redraw();
}

void MazeView::werdnaGive(int id, int failText, int text) {
	const int result = Werdna::giveItem(_G(party).member(0), id, _G(werdnaGame));
	_werdnaItem = id;
	switch (result) {
	case Werdna::kGiveCarried:
	case Werdna::kGiveBoxed:
		// SPECIALS 16
		if (text > 0)
			_werdnaTexts.push_back(15000 + 50 * text);
		_werdnaTexts.push_back(kQueueObtained);
		if (result == Werdna::kGiveBoxed)
			_werdnaTexts.push_back(15000 + 50 * kTextInBlackBox);
		break;
	case Werdna::kGiveBoxFull:
	case Werdna::kGiveNoRoom:
		_werdnaTexts.push_back(15000 + 50 * (result == Werdna::kGiveBoxFull ? kTextBoxFull : kTextNoRoom));
		if (failText >= 0)
			_werdnaTexts.push_back(15000 + 50 * failText);
		break;
	default:
		break;
	}
}

void MazeView::showWerdnaText(uint firstMessage) {
	_eventLines.clear();
	for (uint msg = firstMessage; _G(messages).contains(msg) && _eventLines.size() < 50; ++msg)
		_eventLines.push_back(_G(messages).get(msg));
	_eventPage = 0;
	_eventPicture = TileImage();
	_state = kEventText;
	redraw();
}

void MazeView::werdnaContinue() {
	_scenePictures.clear();
	_pressAtBottom = false;
	if (!_werdnaTexts.empty()) {
		const int first = _werdnaTexts.remove_at(0);
		if (first == kQueueObtained) {
			_said = substCaret(_G(messages).get(kMsgWerdnaObtained),
				_G(messages).get(ItemList::nameMessage(_werdnaItem, false)));
			_state = kEventFound;
			redraw();
		} else {
			showWerdnaText(first);
		}
		return;
	}

	const int next = _werdnaNext;
	_werdnaNext = kNextNone;
	switch (next) {
	case kNextGates:
		werdnaGates();
		break;
	case kNextAltar:
		werdnaAltar();
		break;
	case kNextDies:
		WerdnaStart::nightmares(false);
		break;
	case kNextWade:
		_state = kWade;
		redraw();
		break;
	case kNextBack:
		_state = kWalking;
		werdnaGoBack(-1);
		break;
	case kNextFeePaid: {
		// Square A, B... of this level holds x, y and level in aux 2, 1, 0
		MazeState &state = _G(mazeState);
		const MazeLevel &level = _G(mazeLevel);
		const uint index = _fee.destination;
		_state = kWalking;
		state.x = level.aux(2, index);
		state.y = level.aux(1, index);
		state.level = Werdna::runnerLevel(level.aux(0, index));
		loadLevel();
		redraw();
		break;
	}
	case kNextFight:
		// SPECIALS 20
		_state = kWalking;
		_adventurers = _storyFighter;
		_adventurerKind = (_storyFighter == kForgottenFighter) ? Werdna::kPartyForgotten : Werdna::kPartyFixed;
		_adventurersWander = false;
		say(_G(messages).get(kMsgEncounter));
		break;
	default:
		_state = kWalking;
		redraw();
		break;
	}
}

void MazeView::chooseWerdnaEvent(uint16 ascii) {
	const MessageFile &messages = _G(messages);
	Character &werdna = _G(party).member(0);
	WerdnaSaveGame &game = _G(werdnaGame);

	switch (_state) {
	case kGates: {
		const Common::String &keys = messages.get(kMsgGatesKeys);
		if (keys.size() < 3)
			return;
		if (ascii == (byte)keys[0]) {
			// SPECIALS 47: all his gold
			werdna.gold = 0;
			_werdnaNext = kNextGates;
			showEventText(kTextBribe);
		} else if (ascii == (byte)keys[1]) {
			_itemChoices = Werdna::itemChoices(werdna, true);
			_state = _itemChoices.empty() ? kGates : kItemChoice;
			redraw();
		} else if (ascii == (byte)keys[2] || ascii == kKeyReturn) {
			_state = kWalking;
			redraw();
		}
		return;
	}

	case kWade: {
		if (ascii == (byte)messages.get(kMsgEventNo)[0]) {
			_state = kWalking;
			redraw();
			return;
		}
		if (ascii != (byte)messages.get(kMsgEventYes)[0])
			return;
		const Werdna::Wading w = Werdna::wade(werdna, _werdnaPool, game);
		_werdnaTexts.clear();
		if (w.text >= 0)
			_werdnaTexts.push_back(kFirstSpecialText + kSpecialTextStep * w.text);
		if (w.alliesFlee)
			_G(party).setSummoned(Common::Array<SummonedGroup>());
		// SPECIALS 77 does not look at what SPECIALS 15 says
		if (w.item >= 0)
			werdnaGive(w.item, -1, w.itemText);
		_werdnaNext = kNextLeave;
		werdnaContinue();
		return;
	}

	case kVoidDoor: {
		// SPECIALS 34: the second key goes back on the same level; the
		// first needs the item worn, and lands at 1/14
		const Common::String &keys = messages.get(kFirstSpecialText + kSpecialTextStep * (_event.text + 1));
		if (keys.size() < 2)
			return;
		MazeState &state = _G(mazeState);
		if (ascii == (byte)keys[1]) {
			state.x = state.previousX;
			state.y = state.previousY;
		} else if (ascii == (byte)keys[0]) {
			if (!Werdna::hasItem(werdna, _event.param, true, game)) {
				WerdnaStart::nightmares(false);
				return;
			}
			state.x = kVoidX;
			state.y = kVoidY;
		} else {
			return;
		}
		_state = kWalking;
		redraw();
		return;
	}

	case kGatesEnter:
		if (ascii == (byte)messages.get(kMsgEventNo)[0]) {
			_werdnaNext = kNextLeave;
			showEventText(kTextGatesReform);
		} else if (ascii == (byte)messages.get(kMsgEventYes)[0]) {
			const int text = Werdna::hellText(werdna, game);
			if (text == Werdna::kTextFruitPlucked) {
				// SPECIALS 51: back out, with the fruit if there is room
				werdnaGive(kItemJeweledFruit, kTextNoRoomForFruit);
				_werdnaNext = kNextGates;
			} else {
				// SPECIALS 50
				werdna.status = kStatusAshes;
				_werdnaNext = kNextDies;
			}
			_scenePictures.resize(kHellPictures);
			for (uint i = 0; i < kHellPictures; ++i)
				_G(pictures).load(kHellPicture + i, _scenePictures[i]);
			showEventText(text);
		}
		return;

	case kAltar: {
		const Common::String &keys = messages.get(kMsgAltarKeys);
		if (keys.size() < 5)
			return;
		if (ascii == (byte)keys[0]) {
			_sceneLines.push_back(messages.get(kMsgHalfGold));
			_state = kAltarGold;
			redraw();
		} else if (ascii == (byte)keys[1]) {
			_itemChoices = Werdna::itemChoices(werdna, false);
			_state = _itemChoices.empty() ? kAltar : kItemChoice;
			redraw();
		} else if (ascii == (byte)keys[2] || ascii == kKeyReturn) {
			_state = kWalking;
			redraw();
		}
		return;
	}

	case kAltarGold: {
		const Common::String &keys = messages.get(kMsgAltarKeys);
		if (keys.size() < 5)
			return;
		if (ascii == (byte)keys[3]) {
			// SPECIALS 40
			werdna.gold /= 2;
			_sceneLines.clear();
			_sceneLines.push_back(substCaret(messages.get(kMsgVanishes), messages.get(kMsgGold)));
			_sceneLines.push_back(messages.get(kMsgUponAltar));
			_werdnaNext = kNextAltar;
			_state = kSceneLines;
			redraw();
		} else if (ascii == (byte)keys[4]) {
			werdnaAltar();
		}
		return;
	}

	case kAltarSwords: {
		const Common::String &keys = messages.get(kMsgSwordKeys);
		for (uint i = 0; i < keys.size(); ++i) {
			if (ascii == (byte)keys[i]) {
				werdnaGive(kItemFirstSword + i, kTextNoRoomForSword);
				_werdnaNext = kNextLeave;
				werdnaContinue();
				return;
			}
		}
		return;
	}

	case kItemChoice: {
		uint slot = 0;
		if (ascii >= '1' && ascii < '1' + (int)_itemChoices.size())
			slot = _itemChoices[ascii - '1'] + 1;
		else if (ascii != kKeyReturn)
			return;

		if (_event.kind == kWerdnaGates) {
			if (!slot) {
				werdnaGates();
				return;
			}
			const int text = Werdna::useAtGates(werdna.items[slot - 1].id, _gatesStep);
			if (text == Werdna::kTextGatesOpen) {
				_state = kGatesEnter;
				redraw();
			} else {
				_werdnaNext = kNextGates;
				showEventText(text);
			}
			return;
		}

		// SPECIALS 41
		if (!slot) {
			werdnaAltar();
			return;
		}
		static const uint LINES[][2] = {
			{ 0, 0 },   // kOfferVanishes, put together below
			{ kMsgStonePlaced, kMsgStonePlaced + 2 },
			{ kMsgStoneStruck, kMsgStoneStruck + 2 },
			{ kMsgWerdnaStruck, kMsgWerdnaStruck + 2 }
		};
		const int offering = Werdna::offerItem(werdna, slot - 1, game);
		_sceneLines.clear();
		if (offering == Werdna::kOfferVanishes) {
			_sceneLines.push_back(substCaret(messages.get(kMsgVanishes), messages.get(kMsgItem)));
			_sceneLines.push_back(messages.get(kMsgUponAltar));
		} else {
			for (uint msg = LINES[offering][0]; msg <= LINES[offering][1]; ++msg)
				_sceneLines.push_back(messages.get(msg));
		}
		_werdnaNext = (offering == Werdna::kOfferFatal) ? kNextDies : kNextAltar;
		_state = kSceneLines;
		redraw();
		return;
	}

	case kSceneLines:
		if (ascii == kKeyReturn)
			werdnaContinue();
		return;

	default:
		return;
	}
}

bool MazeView::typeAnswer(uint16 ascii, uint maxLength) {
	if (ascii == kKeyReturn)
		return true;
	if (ascii == kKeyBackspace) {
		if (!_typed.empty())
			_typed.deleteLastChar();
	} else if (ascii >= ' ' && ascii < 127 && _typed.size() < maxLength) {
		_typed += (char)ascii;
	}
	redraw();
	return false;
}

void MazeView::chooseEvent(uint16 ascii) {
	MazeState &state = _G(mazeState);
	Party &party = _G(party);
	const MessageFile &messages = _G(messages);

	switch (_state) {
	case kEventPool: {
		if (ascii == kKeyReturn || ascii == kKeyEscape) {
			_state = kWalking;
			redraw();
			return;
		}
		if (ascii < '1' || ascii >= '1' + (int)party.size())
			return;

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
		if (state.scenario == 4) {
			werdnaAnswer();
			return;
		}
		if (Specials::riddleSolved(messages, _event.param, _typed)) {
			say(messages.get(kMsgCorrect));
		} else {
			Specials::pushBack(state);
			say(messages.get(kMsgWrong));
		}
		return;

	case kEventFee:
		if (state.scenario == 4) {
			werdnaFee(ascii);
			return;
		}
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

	if (state.scenario == 4 && (_werdnaNext != kNextNone || !_werdnaTexts.empty())) {
		werdnaContinue();
		return;
	}

	if (_eventRefusal) {
		redraw();
		return;
	}

	if (state.scenario == 4 && isPentagram(_event.kind)) {
		startSummon();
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

	if (target != state.level) {
		state.level = target;
		// Level 0 is the castle
		if (target <= 0) {
			backToTown();
			return;
		}
		loadLevel();
	}
}

void MazeView::enterSquare() {
	MazeState &state = _G(mazeState);
	const MazeLevel &level = _G(mazeLevel);
	Party &party = _G(party);
	const MessageFile &messages = _G(messages);
	EngineDice dice;

	const uint index = level.squareIndex(state.x, state.y);
	_G(explored).mark(state.level, state.x, state.y);

	// RUNNER 62 and 74: the numbers of the kind may be the square's own
	_G(mazeLevel).clearSquareAux();
	if (state.scenario == 4 && level.aux(2, index) < Werdna::kIndirectAux) {
		int aux[3] = { level.aux(0, index), level.aux(1, index), level.aux(2, index) };
		if (Werdna::indirectAux(messages, state.x, state.y, aux)) {
			_G(mazeLevel).setSquareAux(index, aux[0], aux[1], aux[2]);
		} else if (!_indErrorShown) {
			_indErrorStep = false;
			_state = kIndError;
			redraw();
			return;
		}
	}
	_indErrorShown = false;

	switch (level.squareType(index)) {
	case kSquareStairs:
		// Up if they lead to a level above this one
		_said = messages.get(state.isAbove(level.aux(0, index), state.level) ? kMsgStairsUp : kMsgStairsDown);
		_state = kStairs;
		break;

	case kSquarePit:
		if (state.scenario == 4) {
			werdnaHarm(index, kSquarePit);
			break;
		}
		Maze::squareDamage(party, level, index, state.level, dice);
		say(messages.get(kMsgPit));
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

	case kSquareDamage:
		if (state.scenario == 4) {
			werdnaHarm(index, kSquareDamage);
			break;
		}
		Maze::squareDamage(party, level, index, state.level, dice);
		say(messages.get(kMsgOuch));
		break;

	case kSquareRock:
		// Wizardry III: on level 1 the rock is the lake. The ship in a
		// bottle carries the party; without it, all drown.
		if (state.scenario == 3 && state.level == 1) {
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
		if (state.scenario == 4)
			startWerdnaEvent(index);
		else
			startEvent(index);
		break;

	case kSquareEncounter: {
		if (state.scenario == 4) {
			startWerdnaEncounter(index);
			break;
		}
		MazeLevel &changing = _G(mazeLevel);
		const int monster = Maze::fixedEncounter(changing, state, _G(roomFights), dice);
		storeLevel();
		// Wizardry II: a piece is found once only
		if (monster >= 0 && !Specials::guardianGone(state, monster)) {
			// No running from these
			_encounter = monster;
			_encounterKind = kEncounterGuardians;
			_canRun = false;
			say(messages.get(kMsgEncounter));
		}
		break;
	}

	default:
		break;
	}
}

void MazeView::choose(int result, uint16 ascii) {
	MazeState &state = _G(mazeState);
	const MessageFile &messages = _G(messages);
	Party &party = _G(party);

	if (_state == kCaught || _state == kGuardians || _state == kPatrols || _state == kTraps)
		return;

	// RUNNER 52: a key takes the ghost's call away, and one key in ten
	// lets him move once the command is done
	if (state.scenario == 4 && (_state == kWalking || _state == kArrow)) {
		EngineDice dice;
		_idleFrames = 0;
		if (dice.roll(10) == 5)
			_ghostAfterKey = true;
		if (!_ghostSaid.empty()) {
			_ghostSaid.clear();
			redraw();
		}
	}

	switch (_state) {
	case kStairs:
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
		return;

	case kInspect:
		// "G)ET/l(EAVE": RETURN leaves
		if (result == 0) {
			bool anyone = false;
			for (uint i = 0; i < _found.size(); ++i)
				anyone |= _found[i] != TownScreens::kNobody;
			if (anyone && !party.isFull())
				_state = kInspectWho;
		} else if (result == 1) {
			commandDone();
			return;
		} else {
			return;
		}
		redraw();
		return;

	case kInspectWho:
		if (ascii == kKeyReturn || ascii == '0') {
			_state = kInspect;
		} else if (ascii >= '1' && ascii <= '0' + (int)_found.size() &&
				_found[ascii - '1'] != TownScreens::kNobody) {
			Maze::pickUp(party, _found[ascii - '1']);
			_found[ascii - '1'] = TownScreens::kNobody;
			_state = kInspect;
		} else {
			return;
		}
		redraw();
		return;

	case kMainText:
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
		g_events->replaceView(_G(mazeState).scenario == 4 ? "Title" : "Town.Castle", true);
		return;

	case kOrbAsk:
		if (_orbKeys.size() < 2 || (ascii != (byte)_orbKeys[0] && ascii != (byte)_orbKeys[1]))
			return;
		// Kept: nothing more comes of it
		if (ascii == (byte)_orbKeys[1]) {
			g_events->replaceView("Town.Castle", true);
			return;
		}
		Maze::surrenderOrb(_G(party));
		endingText(kMsgGodsPraised, true);
		_knightsNext = true;
		_stars = true;
		_state = kMainText;
		redraw();
		return;

	case kKnights: {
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
		return;
	}

	case kElevator: {
		const MazeLevel &level = _G(mazeLevel);
		const uint index = level.squareIndex(state.x, state.y);
		const int first = level.aux(2, index), last = level.aux(1, index);

		// RETURN stays on this floor
		if (ascii == kKeyReturn) {
			_state = kWalking;
			redraw();
			return;
		}
		if (state.scenario == 4) {
			// RUNNER 73: the first button goes to aux 2, the second to aux 1
			const int toFirst = level.aux(2, index), toSecond = level.aux(1, index);
			const char firstKey = Werdna::elevatorButton(toFirst);
			const char secondKey = Werdna::elevatorButton(toSecond);
			if (ascii == '?' || (ascii != firstKey && ascii != secondKey))
				return;
			if (level.aux(0, index) > 0) {
				EngineDice dice;
				state.x = dice.roll(MazeLevel::kSize);
				state.y = dice.roll(MazeLevel::kSize);
				state.previousX = state.x;
				state.previousY = state.y;
			}
			state.level = Werdna::runnerLevel(ascii == firstKey ? toFirst : toSecond);
			_state = kWalking;
			loadLevel();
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
		return;
	}

	case kEventText:
		if (ascii != kKeyReturn)
			return;
		// Each wait starts with PRESS shown
		_pressFrames = 0;
		_pressHidden = false;
		if (_eventNext < _eventLines.size()) {
			_eventPage = _eventNext;
			redraw();
		} else {
			eventAfterText();
		}
		return;

	case kEventSearch:
		if (state.scenario == 4) {
			// SPECIALS 78: no goes back, yes fights adventurer aux 0
			if (ascii == (byte)messages.get(kMsgEventNo)[0]) {
				_state = kWalking;
				werdnaGoBack(-1);
			} else if (ascii == (byte)messages.get(kMsgEventYes)[0]) {
				_state = kWalking;
				_adventurers = _event.param;
				_adventurerKind = Werdna::kPartyFixed;
				_adventurersWander = false;
				say(messages.get(kMsgEncounter));
			}
			return;
		}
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
		return;

	case kEventFound:
		if (ascii != kKeyReturn)
			return;
		if (_werdnaNext != kNextNone || !_werdnaTexts.empty()) {
			werdnaContinue();
			return;
		}
		_state = kWalking;
		redraw();
		return;

	case kGates:
	case kGatesEnter:
	case kAltar:
	case kAltarGold:
	case kAltarSwords:
	case kVoidDoor:
	case kWade:
	case kItemChoice:
	case kSceneLines:
		chooseWerdnaEvent(ascii);
		return;

	case kIndError:
		// The square acts with the numbers of its kind
		if (ascii != kKeyReturn)
			return;
		_state = kWalking;
		_indErrorShown = true;
		if (_indErrorStep) {
			afterStep();
		} else {
			enterSquare();
			if (_state == kWalking && g_events->focusedView() == this)
				redraw();
		}
		return;

	case kEventPool:
	case kEventRiddle:
	case kEventFee:
	case kEventSphinx:
		chooseEvent(ascii);
		return;

	case kEventSummon:
		chooseSummon(ascii);
		return;

	case kQuit:
		if (ascii == (byte)messages.get(kMsgQuitYes)[0] && state.scenario == 4) {
			// RUNNER 87: Werdna leaves the maze where he stands, to be saved
			Character &werdna = party.member(0);
			werdna.inMaze = false;
			werdna.lostPosition = state.x * 100 + state.y;
			werdna.lostLevel = state.level;
			WerdnaStart::quitExpedition();
			return;
		}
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
		if (ascii == kKeyBackspace) {
			if (!_typed.empty())
				_typed.deleteLastChar();
		} else if (ascii != kKeyReturn) {
			if (ascii >= ' ' && ascii < 127 && _typed.size() < 2)
				_typed += (char)ascii;
		} else {
			// Only digits count, from 1 to 99
			int delay = _typed.empty() ? 0 : 1;
			if (delay) {
				delay = 0;
				for (uint i = 0; i < _typed.size() && delay >= 0; ++i)
					delay = Common::isDigit(_typed[i]) ? delay * 10 + (_typed[i] - '0') : -1;
			}
			if (delay > 0 && delay < 100)
				_G(messageDelay) = delay;
			commandDone();
			return;
		}
		redraw();
		return;

	default:
		break;
	}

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
		// RUNNER 52 gives -1 for any other key, and the loop goes round
		if (state.scenario == 4 && _state == kWalking)
			commandDone();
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
			_grenadeAfterSaid = state.scenario == 4;
			return;
		}
		// RUNNER 79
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
		// RUNNER 60: in Wizardry IV the party comes and goes with them
		if (state.scenario == 4)
			_partyShown = _windows;
		commandDone();
		return;
	} else if (command == kCmdParty) {
		_partyShown = !_partyShown;
		commandDone();
		return;
	} else if (command == kCmdQuit) {
		_state = kQuit;
	} else if (command == kCmdCamp) {
		_grenadeOnFocus = true;
		addView("Camp");
		return;
	} else if (command == kCmdInspect) {
		// Who lies in the room, to be carried along
		_found = Maze::bodiesHere(party, _G(mazeLevel), state);
		_state = kInspect;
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
