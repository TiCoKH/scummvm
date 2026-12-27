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

#include "wizardry/views/maze/werdna_maze_view.h"
#include "wizardry/game/inn.h"
#include "wizardry/game/random.h"
#include "wizardry/ui/maze_screens.h"
#include "wizardry/ui/title_screens.h"
#include "wizardry/views/maze/werdna_battle_view.h"
#include "wizardry/views/views.h"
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
	kWerdnaQuestion = 303,    ///< SPECIALS 35: answers in text aux 1 + 1
	kWerdnaGiveItem2 = 304,   ///< SPECIALS 37: as kind 2
	kWerdnaPortal = 310,      ///< SPECIALS 60: the amulet's guards
	kWerdnaNest = 313,        ///< SPECIALS 61: the packrat's nest
	kWerdnaBarons = 323,      ///< SPECIALS 62: the council of barons
	kWerdnaWitch = 312,       ///< SPECIALS 66: the witch's brew
	kWerdnaShop = 314,        ///< SPECIALS 68: item aux 0 for a price
	kWerdnaDukes = 311,       ///< SPECIALS 65: the dukes, then the throne
	kWerdnaKadorto = 666,     ///< SPECIALS 69: the amulet and the endings
	kWerdnaBoltac = 305,      ///< SPECIALS 53: steal from Boltac's, a fight
	kWerdnaRose = 306,        ///< SPECIALS 54: the ladies of the rose
	kWerdnaPelican = 307,     ///< SPECIALS 55: the order of the pelican
	kWerdnaLaurel = 308,      ///< SPECIALS 56: an order trades an item
	kWerdnaTygers = 309,      ///< SPECIALS 56, the same
	kWerdnaChivalry = 321,    ///< SPECIALS 58: lets by who has the four items
	kWerdnaCaptains = 322,    ///< SPECIALS 59: the captains sell item 110
	kTextQuestionRight = 199,
	kTextQuestionWrong = 216,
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
	kMsgFortuneChoice = 12050,
	kMsgFortuneKeys = 12099,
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
	kMsgEventYes = 115,
	kMsgEventNo = 116,
	kMsgWrong = 109,
	kMsgCorrect = 110,
	kMsgMoreGold = 111,
	kMsgThankYou = 112,
	kMsgSummonKeys = 125,   // next page, previous page, summon
	kMsgGuardians = 210,    // "SUMMONING THE GUARDIANS"
	kMsgPatrols = 211,      // "LAYING OUT PATROL AREAS!"
	kMsgTraps = 212,        // "SETTING  UP  THE  TRAPS!"
	kMsgInsectFumes = 272,
	kMsgEncounter = 702,
	kMsgOuch = 713,
	kMsgPit = 723,
	kMsgQuitYes = 725,
	kMsgWerdnaObtained = 19300
};

// The scenes of werdnaScene
enum {
	kPortalGuard = 448,
	kBaronsGuard = 460,
	kItemRumor = 14,       // in the packrat's nest
	kItemRing = 111,       // of good counsel
	kItemBrew = 18,        // the blue blood special
	kMsgSignIt = 22180,
	kMsgAcceptDeal = 24790,
	kHellX = 9,            // where the barons send him
	kHellY = 10,
	kHellLevel = 10,
	kDukesGuard = 466,
	kFlagThrone = 15,      // 2036[15]: the throne was offered
	kMsgChallenge = 24340,
	kMsgThrone = 24390,
	kTextMaster = 231,     // the ending's congratulations
	kTextGrandmaster = 229,
	kItemAmuletHand = 113, // the holy limp wrist
	kItemGauntlet = 112,
	kStatueStory = -13,    // SPECIALS 22: pictures 53 to 56
	kTextStatue = 220,
	kTextNothingWorks = 221,
	kTextDialko = 222,
	kTextPoof = 223,
	kTextCaught = 224,
	kTextNoGod = 225,
	kBoltacGuard = 408,
	kRoseGuard = 418,
	kPelicanGuard = 424,
	kChivalryGuard = 442,
	kCaptainsGuard = 454,
	kItemRose = 17,
	kItemCap = 20,
	kItemCaptains = 110,
	kFlagTreborLaid = 5,   // 2036[5]: Trebor's ghost no longer hunts
	kCaptainsPrice = 1000000
};

// SPECIALS 65: one of these as well as the barons' and the sword
static const int kDukesWeapons[] = { 7, 8, 9, 15 };

// SPECIALS 69: the weapon worn, its text and ending
static const int kKadortoEndings[][3] = {
	{ 7, 226, 2 }, { 8, 227, 3 }, { 9, 228, 4 }, { 15, 229, 5 }
};

// SPECIALS 57: the five items the barons want to see
static const int kBaronItems[] = { 17, 20, 108, 109, 110 };

// SPECIALS 66: the witch's six ingredients, lines 1 to 6 of text + 2
static const int kRecipe[] = { 13, 57, 88, 12, 11, 72 };

// SPECIALS 26 to 56: who, the item they give, the item they want
static const int kOrderTrades[][3] = { { 430, 108, 18 }, { 436, 109, 19 } };

void WerdnaMazeView::moveGhost() {
	if (_G(werdnaGame).ghostGone())
		return;

	const Werdna::GhostMove move = Werdna::moveGhost(_ghost, _G(mazeState));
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

bool WerdnaMazeView::werdnaEncounter(bool stepped) {
	// RUNNER 60, then 58 and 59
	const MazeState &state = _G(mazeState);
	if (!Werdna::encounterChance(_patrols, _G(mazeLevel), state, stepped))
		return false;

	const Werdna::Encounter met = Werdna::meetAdventurers(_patrols, _G(mazeLevel), state, stepped,
		state.previousX, state.previousY, _G(adventurerFates), _G(werdnaGame).noPatrols());
	if (met.first < 0)
		return false;
	_adventurers = met.first;
	_adventurerKind = met.kind;
	_adventurersWander = true;
	say(_G(messages).get(kMsgEncounter));
	return true;
}

bool WerdnaMazeView::werdnaGrenade() {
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

void WerdnaMazeView::werdnaHarm(uint index, uint type) {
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
		Werdna::squareDamage(werdna, level, index);
	} else if (state.level == kZigguratLevel) {
		// The edge of the ziggurat: a square to the south, unless flying
		if (flying) {
			say(_G(messages).get(kMsgFlying));
			return;
		}
		Werdna::squareDamage(werdna, level, index);
		state.y = (state.y + MazeLevel::kSize - 1) % MazeLevel::kSize;
		_squareAfterSaid = true;
		message = kMsgZiggurat;
	} else {
		Werdna::squareDamage(werdna, level, index);
		message = kMsgOuch;
	}

	_killedBySaid = werdna.status >= kStatusDead;
	say(_G(messages).get(message));
}

void WerdnaMazeView::startWerdnaEvent(uint index) {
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
		werdnaGuards(text, level.aux(0, index) == -2);
	} else if (kind == Specials::kTextOnly) {
		_event = Specials::begin(level, index);
		storeLevel();
		if (_event.happens)
			showEventText(_event.text);
	} else if (kind == kWerdnaStory || kind == kWerdnaPictures) {
		werdnaStory(kind, level.aux(0, index), text);
	} else if (kind == kWerdnaPool || kind == kWerdnaFountain) {
		werdnaFountain(kind, level.aux(0, index), text);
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
		// 84 then sets level 0 and reloads; UTILITIE 2 and 9 take level 0
		// to the save question of Q)UIT (global 19 = 8)
		_event = Specials::begin(level, index);
		storeLevel();
		_event.kind = Specials::kNothing;
		if (_event.happens) {
			_werdnaTexts.clear();
			_werdnaNext = kNextLevelZero;
			showEventText(_event.text);
		}
	} else if (kind == kWerdnaArmPatrols) {
		armPatrols(level.aux(0, index));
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
	} else if (kind == kWerdnaQuestion) {
		werdnaQuestion(text);
	} else if (kind == kWerdnaPortal || kind == kWerdnaNest || kind == kWerdnaBarons ||
			kind == kWerdnaWitch || kind == kWerdnaShop || kind == kWerdnaDukes ||
			kind == kWerdnaKadorto || (kind >= kWerdnaBoltac && kind <= kWerdnaTygers) ||
			kind == kWerdnaChivalry || kind == kWerdnaCaptains) {
		_event.kind = kind;
		_event.text = text;
		_event.param = level.aux(0, index);
		_sceneStep = 0;
		werdnaScene();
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
	} else if (kind == kWerdnaGiveItem || kind == kWerdnaGiveItem2 ||
			(kind >= kWerdnaFloorItem && kind < kWerdnaPentagram)) {
		// SPECIALS 19, 37 and 30: nothing at all if he has it already
		_werdnaTexts.clear();
		werdnaGive((kind < kWerdnaFloorItem || kind >= kWerdnaPentagram) ? level.aux(0, index) :
			kind - kWerdnaFloorItem + 1,
			kTextSlotsFull, text);
		_werdnaNext = kNextLeave;
		werdnaContinue();
	} else if (isPentagram(kind)) {
		_event.kind = kind;
		_pentagramGroup = level.aux(0, index);
		_pentagramChance = level.aux(1, index);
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

void WerdnaMazeView::werdnaGuards(int first, bool forgotten) {
	// RUNNER 72: guards wait while their square is armed, and their
	// patrol leaves as soon as the fight begins (RUNNER 53)
	const MazeState &state = _G(mazeState);
	if (!_patrols.armed[state.x][state.y] || fumesKeepAway())
		return;
	if (_G(werdnaGame).noPatrols() && state.level == 1)
		return;
	_adventurers = first;
	_adventurerKind = forgotten ? Werdna::kPartyForgotten : Werdna::kPartyFixed;
	_adventurersWander = false;
	_G(adventurerFates).revive(first);
	Werdna::clearPatrol(_patrols, _G(mazeLevel), state.x, state.y, true);
	say(_G(messages).get(kMsgEncounter));
}

void WerdnaMazeView::werdnaFountain(int kind, int pool, int text) {
	// SPECIALS 77: a fountain is open once item aux 1 % 100 has been
	// worn there, and then shows text aux 1 / 100 first
	WerdnaSaveGame &game = _G(werdnaGame);
	_werdnaTexts.clear();
	_werdnaPool = pool;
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
}

void WerdnaMazeView::armPatrols(int reach) {
	// The squares around wrap at the maze edges; Werdna's own stays clear
	const MazeState &state = _G(mazeState);
	const int size = MazeLevel::kSize;
	for (int i = -reach; i <= reach; i++)
		for (int j = -reach; j <= reach; j++)
			_patrols.armed[((state.x + i) % size + size) % size]
					[((state.y + j) % size + size) % size] = true;
	_patrols.armed[state.x][state.y] = false;
}

void WerdnaMazeView::werdnaStory(int kind, int aux0, int text) {
	enum {
		kFirstFighter = 200,
		kFallbackPicture = 111
	};

	Common::Array<int> pictures;
	_storyFighter = -1;
	_storyWanders = false;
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

void WerdnaMazeView::werdnaGoBack(int text) {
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

void WerdnaMazeView::werdnaRiddle(int answers, int text) {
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
	_question = false;
	_event.kind = Specials::kRiddle;
	_event.text = text;
	_event.param = answers;
	showEventText(text);
}

void WerdnaMazeView::werdnaAnswer() {
	const MessageData &messages = _G(messages);
	if (_question) {
		// SPECIALS 36 when right, else SPECIALS 24 with text 216
		if (Specials::riddleSolved(messages, _event.param, _typed)) {
			_event.kind = Specials::kNothing;
			showEventText(kTextQuestionRight);
		} else {
			_state = kWalking;
			werdnaGoBack(kTextQuestionWrong);
		}
		return;
	}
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

void WerdnaMazeView::werdnaFee(uint16 ascii) {
	// SPECIALS 90; with no square to go to, Werdna goes back
	const MessageData &messages = _G(messages);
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

void WerdnaMazeView::werdnaQuestion(int text) {
	_werdnaTexts.clear();
	_werdnaNext = kNextNone;
	_question = true;
	_event.kind = Specials::kRiddle;
	_event.text = text;
	_event.param = text + 1;
	showEventText(text);
}

void WerdnaMazeView::startWerdnaEncounter(uint index) {
	// RUNNER 70: the adventurers of aux 2, or one of the aux 1 after it,
	// wait while the square is armed, aux 0 times or for ever
	MazeLevel &level = _G(mazeLevel);
	const MazeState &state = _G(mazeState);
	const int times = level.aux(0, index);
	if (times == 0 || !_patrols.armed[state.x][state.y] || fumesKeepAway())
		return;

	int first = level.aux(2, index);
	if (level.aux(1, index) > 1)
		first += roll(level.aux(1, index));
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

bool WerdnaMazeView::fumesKeepAway() {
	WerdnaSaveGame &game = _G(werdnaGame);
	if (_G(mazeState).level != 6 || game.insectFumes() <= 0)
		return false;
	game.setInsectFumes(game.insectFumes() - 1);
	say(_G(messages).get(kMsgInsectFumes));
	return true;
}

void WerdnaMazeView::startSummon() {
	enum {
		kFightFrom = 275,
		kForgottenRoll = 57
	};

	// SPECIALS 27: on levels 2-4 one time in a hundred the forgotten party
	// comes instead
	const int level = _G(mazeState).level;
	if (level >= 2 && level <= 4 && (int)roll(100) == kForgottenRoll) {
		sceneFight(kForgottenFighter);
		return;
	}

	// From 275 aux 1 in 100 a fight with aux 0 after the summoning, the
	// kind kept; otherwise 75 less
	int kind = _event.kind;
	_pentagramFighter = -1;
	if (kind >= kFightFrom) {
		if ((int)roll(100) < _pentagramChance)
			_pentagramFighter = _pentagramGroup;
		else
			kind -= 75;
	}

	Werdna::restore(_G(party).member(0), level);
	_pentagram = Werdna::pentagram(kind, _G(monsters).size());
	_summonPage = 0;
	_summonChosen.clear();
	_state = kEventSummon;
	redraw();
}

void WerdnaMazeView::chooseSummon(uint16 ascii) {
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
		_G(party).setSummoned(Werdna::summon(_summonChosen, _pentagram, _G(monsters),
			_G(messages)));
		_state = kWalking;
		if (_pentagramFighter >= 0) {
			// SPECIALS 20 had set the fight; RUNNER starts it now
			const int who = _pentagramFighter;
			_pentagramFighter = -1;
			_werdnaTexts.clear();
			sceneFight(who);
			return;
		}
	} else {
		return;
	}
	redraw();
}

void WerdnaMazeView::werdnaGates() {
	_event.kind = kWerdnaGates;
	_state = kGates;
	redraw();
}

void WerdnaMazeView::werdnaAltar() {
	const MessageData &messages = _G(messages);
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

void WerdnaMazeView::werdnaGive(int id, int failText, int text) {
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

void WerdnaMazeView::showWerdnaText(uint firstMessage) {
	// SPECIALS 11 reads on to the first message missing, past the 50 of
	// a text
	_eventLines.clear();
	for (uint msg = firstMessage; _G(messages).contains(msg) && _eventLines.size() < 200; ++msg)
		_eventLines.push_back(_G(messages).get(msg));
	_eventPage = 0;
	_eventPicture = TileImage();
	_state = kEventText;
	redraw();
}

void WerdnaMazeView::werdnaContinue() {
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
		_adventurersWander = _storyWanders;
		say(_G(messages).get(kMsgEncounter));
		break;
	case kNextAsk:
		_state = kAsk;
		redraw();
		break;
	case kNextScene:
		_state = kWalking;
		werdnaScene();
		break;
	case kNextFortune:
		_state = kFortune;
		redraw();
		break;
	case kNextLevelZero:
		_state = kWalking;
		_G(mazeState).level = 0;
		WerdnaStart::quitExpedition();
		break;
	case kNextCodes: {
		// SPECIALS 63: experience, gold times 5 + n and experience over
		// 3 + n, as WIZARDRY 8 and 9 work them out on 12 digits
		const int64 kLimit = 1000000000000LL;
		const Character &werdna = _G(party).member(0);
		_codes[0] = werdna.experience % kLimit;
		_codes[1] = (werdna.gold % kLimit) * (5 + _ending) % kLimit;
		_codes[2] = (werdna.experience % kLimit) / (3 + _ending);
		_state = kCodes;
		redraw();
		break;
	}
	default:
		_state = kWalking;
		redraw();
		break;
	}
}

void WerdnaMazeView::chooseWerdnaEvent(uint16 ascii) {
	const MessageData &messages = _G(messages);

	switch (_state) {
	case kGates:
		chooseGates(ascii);
		return;

	case kWade:
		chooseWade(ascii);
		return;

	case kVoidDoor:
		chooseVoidDoor(ascii);
		return;

	case kGatesEnter:
		chooseGatesEnter(ascii);
		return;

	case kAltar:
		chooseAltar(ascii);
		return;

	case kAltarGold:
		chooseAltarGold(ascii);
		return;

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

	case kItemChoice:
		chooseItemChoice(ascii);
		return;

	case kSceneLines:
		if (ascii == kKeyReturn)
			werdnaContinue();
		return;

	default:
		return;
	}
}

void WerdnaMazeView::chooseGates(uint16 ascii) {
	const MessageData &messages = _G(messages);
	Character &werdna = _G(party).member(0);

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
}

void WerdnaMazeView::chooseWade(uint16 ascii) {
	const MessageData &messages = _G(messages);
	Character &werdna = _G(party).member(0);
	WerdnaSaveGame &game = _G(werdnaGame);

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
}

void WerdnaMazeView::chooseVoidDoor(uint16 ascii) {
	const MessageData &messages = _G(messages);
	Character &werdna = _G(party).member(0);
	WerdnaSaveGame &game = _G(werdnaGame);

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
}

void WerdnaMazeView::chooseGatesEnter(uint16 ascii) {
	const MessageData &messages = _G(messages);
	Character &werdna = _G(party).member(0);
	WerdnaSaveGame &game = _G(werdnaGame);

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
}

void WerdnaMazeView::chooseAltar(uint16 ascii) {
	const MessageData &messages = _G(messages);
	Character &werdna = _G(party).member(0);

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
}

void WerdnaMazeView::chooseAltarGold(uint16 ascii) {
	const MessageData &messages = _G(messages);
	Character &werdna = _G(party).member(0);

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
}

void WerdnaMazeView::chooseItemChoice(uint16 ascii) {
	const MessageData &messages = _G(messages);
	Character &werdna = _G(party).member(0);
	WerdnaSaveGame &game = _G(werdnaGame);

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
	static const uint kLines[][2] = {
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
		for (uint msg = kLines[offering][0]; msg <= kLines[offering][1]; ++msg)
			_sceneLines.push_back(messages.get(msg));
	}
	_werdnaNext = (offering == Werdna::kOfferFatal) ? kNextDies : kNextAltar;
	_state = kSceneLines;
	redraw();
}

void WerdnaMazeView::werdnaScene() {
	const int step = _sceneStep++;
	_werdnaTexts.clear();
	_werdnaNext = kNextNone;

	switch (_event.kind) {
	case kWerdnaPortal:
		if (!scenePortal(step))
			return;
		break;

	case kWerdnaNest:
		if (!sceneNest(step))
			return;
		break;

	case kWerdnaBarons:
		if (!sceneBarons(step))
			return;
		break;

	case kWerdnaWitch:
		if (!sceneWitch(step))
			return;
		break;

	case kWerdnaShop:
		if (!sceneShop(step))
			return;
		break;

	case kWerdnaDukes:
		if (!sceneDukes(step))
			return;
		break;

	case kWerdnaKadorto:
		if (!sceneKadorto(step))
			return;
		break;

	case kWerdnaBoltac:
		if (!sceneBoltac(step))
			return;
		break;

	case kWerdnaRose:
		if (!sceneRose())
			return;
		break;

	case kWerdnaPelican:
		if (!scenePelican())
			return;
		break;

	case kWerdnaLaurel:
	case kWerdnaTygers:
		if (!sceneOrderTrade())
			return;
		break;

	case kWerdnaChivalry:
		if (!sceneChivalry())
			return;
		break;

	case kWerdnaCaptains:
		if (!sceneCaptains(step))
			return;
		break;

	default:
		break;
	}

	// The queued texts, if any, then the maze
	_werdnaNext = kNextLeave;
	werdnaContinue();
}

bool WerdnaMazeView::scenePortal(int step) {
	const int t = _event.text;

	if (step == 0) {
		if (_G(adventurerFates).status(kPortalGuard) != kStatusOk)
			return true;
		sceneText(t);
		sceneAsk(kFirstSpecialText + kSpecialTextStep * (t + 1));
		return false;
	}
	if (!_sceneYes) {
		werdnaGoBack(-1);
		return false;
	}
	sceneText(t + 2);
	sceneFight(kPortalGuard);
	return false;
}

bool WerdnaMazeView::sceneNest(int step) {
	Character &werdna = _G(party).member(0);
	WerdnaSaveGame &game = _G(werdnaGame);
	const int t = _event.text;

	// Proc 3 shows the text first
	if (step == 0) {
		sceneText(t);
		sceneAsk(kFirstSpecialText + kSpecialTextStep * t + 40);
		return false;
	}
	if (step == 1) {
		if (!_sceneYes)
			return true;
		if (Werdna::hasItem(werdna, kItemRumor, false, game)) {
			sceneText(t + 3);
			return true;
		}
		sceneText(t + 1);
		sceneAsk(kFirstSpecialText + kSpecialTextStep * (t + 1) + 40);
		return false;
	}
	if (_sceneYes)
		werdnaGive(kItemRumor, kTextSlotsFull);
	else
		sceneText(t + 2);
	return true;
}

bool WerdnaMazeView::sceneBarons(int step) {
	MazeState &state = _G(mazeState);
	Character &werdna = _G(party).member(0);
	WerdnaSaveGame &game = _G(werdnaGame);
	const int t = _event.text;

	if (step == 0) {
		if (_G(adventurerFates).status(kBaronsGuard) != kStatusOk ||
				Werdna::hasItem(werdna, kItemRing, false, game))
			return true;
		bool all = true;
		for (uint i = 0; i < ARRAYSIZE(kBaronItems); ++i)
			all = all && Werdna::hasItem(werdna, kBaronItems[i], false, game);
		if (!all) {
			sceneFight(kBaronsGuard);
			return false;
		}
		sceneText(t);
		sceneAsk(kMsgSignIt);
		return false;
	}
	if (step == 1 && _sceneYes) {
		sceneText(t + 1);
		werdnaGive(kItemRing, kTextSlotsFull);
		return true;
	}
	if (step == 1) {
		sceneText(t + 2);
		_werdnaNext = kNextScene;
		werdnaContinue();
		return false;
	}
	// Only MAZEX, MAZEY and MAZELEV are set
	state.x = kHellX;
	state.y = kHellY;
	if (state.level != kHellLevel) {
		state.level = kHellLevel;
		loadLevel();
	}
	_state = kWalking;
	redraw();
	return false;
}

bool WerdnaMazeView::sceneWitch(int step) {
	const MessageData &messages = _G(messages);
	Character &werdna = _G(party).member(0);
	WerdnaSaveGame &game = _G(werdnaGame);
	const int t = _event.text;

	// Proc 3 shows the text first; then what he has and lacks
	if (step == 0) {
		sceneText(t);
		_werdnaNext = kNextScene;
		werdnaContinue();
		return false;
	}
	if (step == 1) {
		const uint first = kFirstSpecialText + kSpecialTextStep * (t + 2);
		_eventLines.clear();
		for (uint msg = kFirstSpecialText + kSpecialTextStep * (t + 1); messages.contains(msg); ++msg)
			_eventLines.push_back(messages.get(msg));
		_eventLines.push_back("");
		for (int pass = 0; pass < 2; ++pass) {
			for (uint i = 0; i < ARRAYSIZE(kRecipe); ++i) {
				const bool has = Werdna::hasItem(werdna, kRecipe[i], false, game);
				if (has == (pass == 1))
					continue;
				_eventLines.push_back(substCaret(messages.get(first + (has ? 1 : 0)),
					messages.get(first + 2 + i)));
			}
			_eventLines.push_back("");
		}
		_eventPage = 0;
		_eventPicture = TileImage();
		_werdnaNext = kNextScene;
		_state = kEventText;
		redraw();
		return false;
	}
	if (step == 2) {
		bool all = true;
		for (uint i = 0; i < ARRAYSIZE(kRecipe); ++i)
			all = all && Werdna::hasItem(werdna, kRecipe[i], false, game);
		if (!all) {
			sceneText(t + 3);
			return true;
		}
		sceneText(t + 4);
		sceneAsk(kMsgAcceptDeal);
		return false;
	}
	if (!_sceneYes)
		return true;
	sceneText(t + 5);
	for (uint i = 0; i < ARRAYSIZE(kRecipe); ++i)
		Werdna::takeItem(werdna, kRecipe[i], game);
	werdnaGive(kItemBrew, kTextSlotsFull);
	return true;
}

bool WerdnaMazeView::sceneShop(int step) {
	const MessageData &messages = _G(messages);
	Character &werdna = _G(party).member(0);
	const int t = _event.text;

	// Proc 3 shows the text first; line 41 holds the price as three
	// words, units first
	if (step == 0) {
		sceneText(t);
		sceneAsk(kFirstSpecialText + kSpecialTextStep * t + 40);
		return false;
	}
	if (!_sceneYes)
		return true;
	const Common::String &raw = messages.get(kFirstSpecialText + kSpecialTextStep * t + 41);
	int64 price = 0;
	for (int word = 2; word >= 0; --word) {
		const uint at = 4 - 2 * word;
		const int value = (raw.size() > at + 1) ?
			(byte)raw[at] | ((byte)raw[at + 1] << 8) : 0;
		price = price * 10000 + value;
	}
	if (werdna.gold < price) {
		_eventLines.clear();
		_eventLines.push_back(messages.get(kMsgMoreGold));
		_eventPage = 0;
		_eventPicture = TileImage();
		_state = kEventText;
		redraw();
		return false;
	}
	werdna.gold -= price;
	werdnaGive(_event.param, kTextSlotsFull);
	return true;
}

bool WerdnaMazeView::sceneDukes(int step) {
	Character &werdna = _G(party).member(0);
	WerdnaSaveGame &game = _G(werdnaGame);
	const int t = _event.text;

	// Proc 3 shows the text first
	if (step == 0) {
		sceneText(t);
		if (_G(adventurerFates).status(kDukesGuard) != kStatusOk || game.flag(kFlagThrone) != 0)
			return true;
		bool ready = Werdna::hasItem(werdna, kItemRing, false, game);
		for (uint i = 0; i < ARRAYSIZE(kBaronItems); ++i)
			ready = ready && Werdna::hasItem(werdna, kBaronItems[i], false, game);
		bool weapon = false;
		for (uint i = 0; i < ARRAYSIZE(kDukesWeapons); ++i)
			weapon = weapon || Werdna::hasItem(werdna, kDukesWeapons[i], false, game);
		if (!ready || !weapon) {
			sceneFight(kDukesGuard);
			return false;
		}
		sceneText(t + 1);
		sceneAsk(kMsgChallenge);
		return false;
	}
	if (step == 1 && !_sceneYes) {
		sceneText(t + 4);
		sceneFight(kDukesGuard);
		return false;
	}
	if (step == 1) {
		game.setFlag(kFlagThrone, 1);
		sceneText(t + 2);
		sceneAsk(kMsgThrone);
		return false;
	}
	if (!_sceneYes) {
		sceneText(t + 3);
		return true;
	}
	sceneText(t + 5);
	sceneText(kTextMaster);
	sceneEnding(1);
	return false;
}

bool WerdnaMazeView::sceneKadorto(int step) {
	Character &werdna = _G(party).member(0);
	WerdnaSaveGame &game = _G(werdnaGame);

	if (step == 0) {
		werdnaStory(kWerdnaStory, kStatueStory, kTextStatue);
		_werdnaNext = kNextScene;
		return false;
	}
	if (!Werdna::hasItem(werdna, kItemAmuletHand, false, game)) {
		sceneText(kTextNothingWorks);
		return true;
	}
	sceneText(kTextDialko);
	if (!Werdna::hasItem(werdna, kItemGauntlet, true, game)) {
		sceneDeath(kTextPoof);
		return false;
	}
	sceneText(kTextCaught);
	for (uint i = 0; i < ARRAYSIZE(kKadortoEndings); ++i) {
		if (Werdna::hasItem(werdna, kKadortoEndings[i][0], true, game)) {
			sceneText(kKadortoEndings[i][1]);
			if (kKadortoEndings[i][1] != kTextGrandmaster)
				sceneText(kTextMaster);
			sceneEnding(kKadortoEndings[i][2]);
			return false;
		}
	}
	sceneDeath(kTextNoGod);
	return false;
}

bool WerdnaMazeView::sceneBoltac(int step) {
	const int t = _event.text;

	// Proc 3 shows the text first
	if (step == 0) {
		sceneText(t);
		sceneAsk(kFirstSpecialText + kSpecialTextStep * (t + 1));
		return false;
	}
	if (_sceneYes) {
		sceneFight(kBoltacGuard);
		return false;
	}
	return true;
}

bool WerdnaMazeView::sceneRose() {
	Character &werdna = _G(party).member(0);
	WerdnaSaveGame &game = _G(werdnaGame);
	const int t = _event.text;

	if (_G(adventurerFates).status(kRoseGuard) != kStatusOk)
		return true;
	sceneText(t);
	if (Werdna::hasItem(werdna, kItemRose, false, game))
		return true;
	if (game.flag(kFlagTreborLaid) != 0) {
		if (werdna.alignment == kAlignGood) {
			sceneText(t + 4);
			werdnaGive(kItemRose, kTextSlotsFull);
			return true;
		}
		sceneText(t + 3);
	} else {
		sceneText(werdna.alignment == kAlignGood ? t + 2 : t + 1);
	}
	sceneFight(kRoseGuard);
	return false;
}

bool WerdnaMazeView::scenePelican() {
	Character &werdna = _G(party).member(0);
	WerdnaSaveGame &game = _G(werdnaGame);
	const int t = _event.text;

	if (_G(adventurerFates).status(kPelicanGuard) != kStatusOk)
		return true;
	sceneText(t);
	if (Werdna::hasItem(werdna, kItemCap, false, game))
		return true;
	// The three stones on the ziggurat's altar
	bool laid = true;
	for (uint i = 1; i <= 3; ++i)
		laid = laid && game.itemFound(i) == WerdnaSaveGame::kItemOnAltar;
	if (laid) {
		sceneText(t + 2);
		werdnaGive(kItemCap, kTextSlotsFull);
		return true;
	}
	sceneText(t + 1);
	sceneFight(kPelicanGuard);
	return false;
}

bool WerdnaMazeView::sceneOrderTrade() {
	Character &werdna = _G(party).member(0);
	WerdnaSaveGame &game = _G(werdnaGame);
	const int t = _event.text;

	const int *trade = kOrderTrades[_event.kind - kWerdnaLaurel];
	if (_G(adventurerFates).status(trade[0]) != kStatusOk)
		return true;
	sceneText(t);
	if (Werdna::hasItem(werdna, trade[1], false, game))
		return true;
	if (Werdna::hasItem(werdna, trade[2], false, game)) {
		sceneText(t + 2);
		Werdna::takeItem(werdna, trade[2], game);
		werdnaGive(trade[1], kTextSlotsFull);
		return true;
	}
	sceneText(t + 1);
	sceneFight(trade[0]);
	return false;
}

bool WerdnaMazeView::sceneChivalry() {
	Character &werdna = _G(party).member(0);
	WerdnaSaveGame &game = _G(werdnaGame);
	const int t = _event.text;

	if (_G(adventurerFates).status(kChivalryGuard) != kStatusOk)
		return true;
	// SPECIALS 57 with 0: the four items
	bool all = true;
	for (uint i = 0; i < 4; ++i)
		all = all && Werdna::hasItem(werdna, kBaronItems[i], false, game);
	if (all) {
		sceneText(t);
		return true;
	}
	sceneFight(kChivalryGuard);
	return false;
}

bool WerdnaMazeView::sceneCaptains(int step) {
	Character &werdna = _G(party).member(0);
	WerdnaSaveGame &game = _G(werdnaGame);
	const int t = _event.text;

	if (step == 0) {
		if (_G(adventurerFates).status(kCaptainsGuard) != kStatusOk ||
				Werdna::hasItem(werdna, kItemCaptains, false, game))
			return true;
		bool all = true;
		for (uint i = 0; i < 4; ++i)
			all = all && Werdna::hasItem(werdna, kBaronItems[i], false, game);
		if (!all) {
			sceneFight(kCaptainsGuard);
			return false;
		}
		sceneText(t);
		sceneAsk(kFirstSpecialText + kSpecialTextStep * (t + 1));
		return false;
	}
	if (_sceneYes) {
		if (werdna.gold >= kCaptainsPrice) {
			werdna.gold -= kCaptainsPrice;
			werdnaGive(kItemCaptains, kTextSlotsFull);
			return true;
		}
		sceneText(t + 2);
	}
	sceneFight(kCaptainsGuard);
	return false;
}

void WerdnaMazeView::sceneText(int text) {
	_werdnaTexts.push_back(kFirstSpecialText + kSpecialTextStep * text);
}

void WerdnaMazeView::sceneAsk(uint message) {
	_askMessage = message;
	_werdnaNext = kNextAsk;
	werdnaContinue();
}

void WerdnaMazeView::sceneFight(int who) {
	_storyFighter = who;
	_storyWanders = true;
	_werdnaNext = kNextFight;
	werdnaContinue();
}

void WerdnaMazeView::sceneEnding(int ending) {
	enum {
		kMsgCodes = 1950   // SPECIALS 10 with text -261
	};
	_werdnaTexts.push_back(kMsgCodes);
	_ending = ending;
	_werdnaNext = kNextCodes;
	werdnaContinue();
}

void WerdnaMazeView::sceneDeath(int text) {
	_G(party).member(0).hp = 0;
	sceneText(text);
	_werdnaNext = kNextDies;
	werdnaContinue();
}

void WerdnaMazeView::placeFortune() {
	// Five squares back to four ahead of Werdna on each axis
	const MazeState &state = _G(mazeState);
	_fortuneX = (15 + state.x + roll(10)) % MazeLevel::kSize;
	_fortuneY = (15 + state.y + roll(10)) % MazeLevel::kSize;
}

void WerdnaMazeView::fleeFortune(const MazeState &from) {
	enum {
		kStay = 10,
		kThrough = 75
	};
	// RUNNER 81: the distance with no wrapping at the edges
	struct Distance {
		static int to(int x, int y, const MazeState &w) {
			return ABS(x - w.x) + ABS(y - w.y);
		}
	};
	static const int kSteps[4][2] = { { 0, 1 }, { 1, 0 }, { 0, -1 }, { -1, 0 } };

	if ((int)roll(100) < kStay)
		return;
	const MazeLevel &level = _G(mazeLevel);
	const int start = Distance::to(_fortuneX, _fortuneY, from);
	int dir = roll(4);
	for (int pass = 0; pass < 2; ++pass) {
		for (int i = 0; i < 4; ++i) {
			const int dx = kSteps[dir][0], dy = kSteps[dir][1];
			if (Distance::to(_fortuneX + dx, _fortuneY + dy, from) > start) {
				// Through an open side, or on the second pass through a
				// door or hidden door three times in four
				const uint wall = level.wall(_fortuneX, _fortuneY, dir);
				const bool through = (int)roll(100) < kThrough;
				if (wall == 0 || (pass == 1 && wall != 1 && through)) {
					_fortuneX = (_fortuneX + dx + MazeLevel::kSize) % MazeLevel::kSize;
					_fortuneY = (_fortuneY + dy + MazeLevel::kSize) % MazeLevel::kSize;
					return;
				}
			}
			dir = (dir + 1) % 4;
		}
	}
}

bool WerdnaMazeView::meetFortune() {
	enum {
		kTextFortune = -60   // message 12000
	};
	const MazeState &state = _G(mazeState);
	if (state.x != _fortuneX || state.y != _fortuneY)
		return false;

	// The way back to RUNNER goes through RUNNER 1
	placeFortune();
	_werdnaTexts.clear();
	sceneText(kTextFortune);
	_werdnaNext = kNextFortune;
	werdnaContinue();
	return true;
}

void WerdnaMazeView::chooseFortune(int choice) {
	enum {
		kCash = 2500,
		kItemCard = 65,       // what B) CHARGE needs
		kCardWorks = 80,
		kTextDeclined = -55,  // and the card is cut up: death
		kTextNoCard = -56,
		kTextNoCash = -57,
		kTextLeave = -58
	};
	Character &werdna = _G(party).member(0);
	WerdnaSaveGame &game = _G(werdnaGame);
	_state = kWalking;
	_werdnaTexts.clear();
	_werdnaNext = kNextLeave;

	if (choice == 0) {
		// SPECIALS 75
		if (werdna.gold < kCash) {
			sceneText(kTextNoCash);
		} else {
			werdna.gold -= kCash;
			tellFortune();
			return;
		}
	} else if (choice == 1) {
		// SPECIALS 76
		if (!Werdna::hasItem(werdna, kItemCard, false, game)) {
			sceneText(kTextNoCard);
		} else if ((int)roll(100) < kCardWorks) {
			tellFortune();
			return;
		} else {
			Werdna::takeItem(werdna, kItemCard, game);
			werdna.status = kStatusDead;
			sceneDeath(kTextDeclined);
			return;
		}
	} else {
		sceneText(kTextLeave);
	}
	werdnaContinue();
}

void WerdnaMazeView::tellFortune() {
	enum {
		kMsgFirstFortune = 12300,
		kMsgLastFortune = 12398,   // the number dialed is no longer in service
		kFlagFortunes = 16         // 2036[16]: fortunes told
	};
	const MessageData &messages = _G(messages);
	WerdnaSaveGame &game = _G(werdnaGame);
	const int told = game.flag(kFlagFortunes);
	const uint msg = kMsgFirstFortune + 2 * told;
	if (msg < kMsgLastFortune)
		game.setFlag(kFlagFortunes, told + 1);

	// SPECIALS 5(2): two lines, then PRESS
	_eventLines.clear();
	_eventLines.push_back(messages.get(msg));
	_eventLines.push_back(messages.get(msg + 1));
	_eventPage = 0;
	_eventPicture = TileImage();
	_werdnaNext = kNextLeave;
	_state = kEventText;
	redraw();
}

void WerdnaMazeView::levelCopied() {
	placeFortune();
	// RUNNER 1: the wall the jeweled fruit blew open stays open, and the
	// jail card takes Werdna out of a closed square
	if (_G(mazeState).level == 2 && _G(werdnaGame).wallBlown())
		Werdna::blowWall(_G(mazeLevel));
	Werdna::leaveJail(_G(mazeState), _G(mazeLevel), _G(werdnaGame));
}

void WerdnaMazeView::levelEntered() {
	// UTILITIE 2: the ghost of Trebor starts afresh on each level, the
	// adventurers slain come back (UTILITIE 8), and UTILITIE 4 lays out
	// the patrols and traps
	Werdna::placeGhost(_ghost);
	_G(adventurerFates).reset(_G(mazeState).level);
	Werdna::layOutPatrols(_patrols, _G(mazeLevel));
	_ghostSaid.clear();
	_ghostAfterKey = false;
	_idleFrames = 0;
	_state = kGuardians;
	delayFrames(kGuardianFrames);
}

bool WerdnaMazeView::squareNumbers(uint index) {
	// RUNNER 62 and 74: the numbers of the kind may be the square's own
	const MazeState &state = _G(mazeState);
	const MazeLevel &level = _G(mazeLevel);
	if (level.aux(2, index) < Werdna::kIndirectAux) {
		int aux[3] = { level.aux(0, index), level.aux(1, index), level.aux(2, index) };
		if (Werdna::indirectAux(_G(messages), state.x, state.y, aux)) {
			_G(mazeLevel).setSquareAux(index, aux[0], aux[1], aux[2]);
		} else if (!_indErrorShown) {
			_indErrorStep = false;
			_state = kIndError;
			redraw();
			return false;
		}
	}
	_indErrorShown = false;
	return true;
}

bool WerdnaMazeView::squareWaits() {
	if (_state != kIndError)
		return false;
	_indErrorStep = true;
	return true;
}

void WerdnaMazeView::squareDone() {
	Party &party = _G(party);
	Maze::poisonAndRegen(party, false);

	// The step may have been Werdna's last
	if (!Maze::anyoneAlive(party, _G(mazeState)) && _state != kSaid) {
		partyWipedOut();
		return;
	}

	if (_state == kWalking && stepEncounter())
		return;

	redraw();
}

void WerdnaMazeView::squareHarm(uint index, uint type) {
	werdnaHarm(index, type);
}

void WerdnaMazeView::squareSpecial(uint index) {
	// RUNNER 71 leaves RUNNER for every special; RUNNER 1 on the way back
	// places the fortune anew
	placeFortune();
	startWerdnaEvent(index);
}

void WerdnaMazeView::squareEncounter(uint index) {
	startWerdnaEncounter(index);
}

bool WerdnaMazeView::stepEncounter() {
	return meetFortune() || werdnaEncounter(true) || werdnaGrenade();
}

bool WerdnaMazeView::commandEncounter() {
	// Every pass of RUNNER 60's loop tests for adventurers, then counts the fruit
	return meetFortune() || werdnaEncounter(false) || werdnaGrenade();
}

bool WerdnaMazeView::afterSaid() {
	if (_killedBySaid) {
		_killedBySaid = false;
		_fallAfterSaid = 0;
		_squareAfterSaid = false;
		WerdnaStart::nightmares(false);
		return true;
	}
	if (_fallAfterSaid) {
		// RUNNER 61: the same square, the level below
		const int fallTo = _fallAfterSaid;
		_fallAfterSaid = 0;
		_state = kWalking;
		changeLevel(fallTo);
		redraw();
		return true;
	}
	if (_squareAfterSaid) {
		_squareAfterSaid = false;
		_state = kWalking;
		enterSquare();
		if (_state == kWalking && g_events->focusedView() == this)
			redraw();
		return true;
	}
	if (_grenadeAfterSaid) {
		_grenadeAfterSaid = false;
		commandDone();
		return true;
	}
	if (_werdnaNext != kNextNone || !_werdnaTexts.empty()) {
		werdnaContinue();
		return true;
	}
	if (_adventurers >= 0) {
		const int first = _adventurers;
		_adventurers = -1;
		_state = kWalking;
		if (WerdnaBattleView::start(first, _adventurerKind, _adventurersWander))
			_grenadeOnFocus = true;
		else
			redraw();
		return true;
	}
	return false;
}

void WerdnaMazeView::otherKey() {
	// RUNNER 52 gives -1 for any other key, and the loop goes round
	if (_state == kWalking)
		commandDone();
}

void WerdnaMazeView::bumpedWall() {
	_grenadeAfterSaid = true;
}

void WerdnaMazeView::windowsToggled() {
	// RUNNER 60: the party comes and goes with them
	_partyShown = _windows;
}

void WerdnaMazeView::delaySet(int delay) {
	// The save record keeps it, global 30
	_G(werdnaGame).setGlobal(30, delay);
}

void WerdnaMazeView::campOpening() {
	_grenadeOnFocus = true;
}

void WerdnaMazeView::drawState(Screens &screens) {
	MazeScreens mazeScreens(screens);
	TitleScreens titleScreens(screens);

	const MazeState &state = _G(mazeState);

	switch (_state) {
	case kElevator: {
		const uint index = _G(mazeLevel).squareIndex(state.x, state.y);
		mazeScreens.drawWerdnaElevator(Werdna::elevatorButton(_G(mazeLevel).aux(2, index)),
			Werdna::elevatorButton(_G(mazeLevel).aux(1, index)));
		break;
	}
	case kEventText:
		if (!_scenePictures.empty())
			titleScreens.drawWerdnaStory(_scenePictures, 0, 0);
		_eventNext = mazeScreens.drawEventText(_eventLines, _eventPage,
			_eventPicture.empty() ? nullptr : &_eventPicture, !_pressHidden, _pressAtBottom ? kPressRow : -1);
		break;
	case kWade:
		mazeScreens.drawEventLine("", _G(messages).get(kMsgWillYouWade) + _G(messages).get(kMsgYesNo));
		break;
	case kAsk:
		mazeScreens.drawEventLine("", _G(messages).get(_askMessage) + _G(messages).get(kMsgYesNo));
		break;
	case kCodes:
		mazeScreens.drawWerdnaCodes(_codes);
		break;
	case kFortune:
		// SPECIALS 5(1) at the top: "PAY A) CASH, B) CHARGE, C) LEAVE"
		mazeScreens.drawEventLine(_G(messages).get(kMsgFortuneChoice));
		break;
	case kVoidDoor:
		mazeScreens.drawEventText(Specials::text(_G(messages), _event.text), 0, nullptr, false);
		break;
	case kGates:
	case kGatesEnter:
		mazeScreens.drawEventText(Specials::text(_G(messages), _state == kGates ?
			kTextGates : Werdna::kTextGatesOpen), 0, nullptr, false);
		break;
	case kAltar:
	case kAltarGold:
	case kAltarSwords:
	case kSceneLines:
		mazeScreens.drawWerdnaLines(_sceneLines, (_state == kSceneLines) ? _sceneLines.size() + 2 : 23,
			_state == kSceneLines);
		break;
	case kItemChoice:
		if (_event.kind == kWerdnaGates)
			mazeScreens.drawEventText(Specials::text(_G(messages), kTextGates), 0, nullptr, false);
		else
			mazeScreens.drawWerdnaLines(_sceneLines, 23, false);
		mazeScreens.drawItemChoices(_G(party).member(0), _itemChoices,
			(_event.kind == kWerdnaGates) ? kMsgUseWhich : kMsgOfferWhich);
		break;
	case kEventSummon:
		mazeScreens.drawSummon(_summonChosen, _summonPage, _pentagram.pages, _G(monsters).size());
		break;
	case kIndError:
		// RUNNER 74: not a message of the game's file
		mazeScreens.drawMazePopup("IND ERR");
		break;
	case kGuardians:
		mazeScreens.drawWerdnaLoading(kMsgGuardians, 6);
		break;
	case kPatrols:
		mazeScreens.drawWerdnaLoading(kMsgPatrols, 12);
		break;
	case kTraps:
		mazeScreens.drawWerdnaLoading(kMsgTraps, 18);
		break;
	case kCaught:
		if (_caughtWindow)
			mazeScreens.drawWerdnaCaught();
		else
			mazeScreens.drawMazePopup(_ghostSaid);
		break;
	case kWalking:
		if (!_ghostSaid.empty())
			mazeScreens.drawMazePopup(_ghostSaid);
		break;
	default:
		MazeView::drawState(screens);
		break;
	}
}

void WerdnaMazeView::extraMark(int &x, int &y) const {
	// RUNNER 13 marks the fortune's square as a special
	x = _fortuneX;
	y = _fortuneY;
}

void WerdnaMazeView::extraMarkSeen(bool seen) {
	// RUNNER 2 clears local 455, RUNNER 13 sets it
	_fortuneSeen = seen;
}

void WerdnaMazeView::stepped(const MazeState &from) {
	// RUNNER 79: once in sight, the fortune's square moves before Werdna
	if (_fortuneSeen)
		fleeFortune(from);
}

void WerdnaMazeView::eventAfterText() {
	if (_werdnaNext != kNextNone || !_werdnaTexts.empty()) {
		_state = kWalking;
		werdnaContinue();
		return;
	}
	if (!_eventRefusal && isPentagram(_event.kind)) {
		_state = kWalking;
		startSummon();
		return;
	}
	MazeView::eventAfterText();
}

void WerdnaMazeView::changeLevel(int target) {
	enum {
		kLevelFiveCopy = 15
	};

	const int level = Werdna::runnerLevel(target);
	_G(mazeState).level = level;
	loadLevels();
	Common::Array<MazeLevel> &levels = _G(mazeLevels);
	if (level == WerdnaSaveGame::kLevelStateLevel && (int)levels.size() >= kLevelFiveCopy)
		levels[level - 1] = levels[kLevelFiveCopy - 1];
	loadLevel();
}

void WerdnaMazeView::backToTown() {
	// Wizardry IV has no town: the game is over
	g_events->replaceView(&views()._title, true);
}

void WerdnaMazeView::choose(int result, uint16 ascii) {
	MazeState &state = _G(mazeState);
	const MessageData &messages = _G(messages);

	if (_state == kCaught || _state == kGuardians || _state == kPatrols || _state == kTraps)
		return;

	// RUNNER 52: a key takes the ghost's call away, and one key in ten
	// lets him move once the command is done
	if (_state == kWalking || _state == kArrow) {
		_idleFrames = 0;
		if (roll(10) == 5)
			_ghostAfterKey = true;
		if (!_ghostSaid.empty()) {
			_ghostSaid.clear();
			redraw();
		}
	}

	switch (_state) {
	case kMainText:
		if (ascii == kKeyReturn)
			backToTown();
		return;

	case kElevator:
		chooseWerdnaElevator(ascii);
		return;

	case kEventText:
		if (ascii == kKeyReturn)
			restartPress();
		break;

	case kEventSearch:
		chooseWerdnaEventSearch(ascii);
		return;

	case kEventFound:
		if (ascii == kKeyReturn && (_werdnaNext != kNextNone || !_werdnaTexts.empty())) {
			werdnaContinue();
			return;
		}
		break;

	case kEventRiddle:
		if (typeAnswer(ascii, 38))
			werdnaAnswer();
		return;

	case kEventFee:
		werdnaFee(ascii);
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
		chooseWerdnaIndError(ascii);
		return;

	case kEventSummon:
		chooseSummon(ascii);
		return;

	case kFortune: {
		// SPECIALS 72: only the three keys
		const Common::String &keys = messages.get(kMsgFortuneKeys);
		for (uint i = 0; i < 3 && i < keys.size(); ++i) {
			if (ascii == (byte)keys[i]) {
				chooseFortune(i);
				return;
			}
		}
		return;
	}

	case kCodes:
		// WIZARDRY 13; global 19 = 1 is SHOPS 19, the menu of the start
		if (ascii == kKeyReturn)
			g_events->replaceView(&views()._werdnaStart, true);
		return;

	case kAsk:
		// SPECIALS 8: only the two keys
		if (ascii == (byte)messages.get(kMsgEventYes)[0])
			_sceneYes = true;
		else if (ascii == (byte)messages.get(kMsgEventNo)[0])
			_sceneYes = false;
		else
			return;
		_state = kWalking;
		werdnaScene();
		return;

	case kQuit:
		if (ascii == (byte)messages.get(kMsgQuitYes)[0]) {
			// RUNNER 87: Werdna leaves the maze where he stands, to be saved
			Character &werdna = _G(party).member(0);
			werdna.inMaze = false;
			werdna.lostPosition = state.x * 100 + state.y;
			werdna.lostLevel = state.level;
			WerdnaStart::quitExpedition();
			return;
		}
		break;

	default:
		break;
	}

	MazeView::choose(result, ascii);
}

void WerdnaMazeView::chooseWerdnaElevator(uint16 ascii) {
	MazeState &state = _G(mazeState);

	// RUNNER 73: the first button goes to aux 2, the second to aux 1;
	// RETURN stays on this floor
	if (ascii == kKeyReturn) {
		_state = kWalking;
		redraw();
		return;
	}
	const MazeLevel &level = _G(mazeLevel);
	const uint index = level.squareIndex(state.x, state.y);
	const int toFirst = level.aux(2, index), toSecond = level.aux(1, index);
	const char firstKey = Werdna::elevatorButton(toFirst);
	const char secondKey = Werdna::elevatorButton(toSecond);
	if (ascii == '?' || (ascii != firstKey && ascii != secondKey))
		return;
	if (level.aux(0, index) > 0) {
		state.x = roll(MazeLevel::kSize);
		state.y = roll(MazeLevel::kSize);
		state.previousX = state.x;
		state.previousY = state.y;
	}
	_state = kWalking;
	changeLevel(ascii == firstKey ? toFirst : toSecond);
	redraw();
}

void WerdnaMazeView::chooseWerdnaEventSearch(uint16 ascii) {
	const MessageData &messages = _G(messages);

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
}

void WerdnaMazeView::chooseWerdnaIndError(uint16 ascii) {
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
}

void WerdnaMazeView::timeout() {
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

	if (!_campFirst && _squareFirst) {
		_squareFirst = false;
		const uint index = _G(mazeLevel).squareIndex(_G(mazeState).x, _G(mazeState).y);
		if (_G(mazeLevel).squareType(index) == kSquareSpecial)
			startWerdnaEvent(index);
		else if (_G(mazeLevel).squareType(index) == kSquareEncounter)
			startWerdnaEncounter(index);
		return;
	}

	MazeView::timeout();
}

bool WerdnaMazeView::msgFocus(const FocusMessage &msg) {
	MazeState &state = _G(mazeState);

	if (_fromMap)
		return MazeView::msgFocus(msg);

	_adventurers = -1;
	_killedBySaid = false;
	_grenadeAfterSaid = false;
	_ghostSaid.clear();

	// CUTIL 43: running away arms the square of a kind 3 party again;
	// then SPECIALS 95 swaps the square with the one before, and the
	// level is loaded again if that changes it
	if (WerdnaBattleView::takeRearm())
		_patrols.armed[state.x][state.y] = true;
	if (WerdnaBattleView::takeRanAway()) {
		SWAP(state.x, state.previousX);
		SWAP(state.y, state.previousY);
		SWAP(state.level, state.previousLevel);
	}

	const bool result = MazeView::msgFocus(msg);

	if (_squareFirst && _state == kWalking)
		delayFrames(1);

	// RUNNER 60 starts again after camp or a fight, with a pass of its loop
	if (_grenadeOnFocus) {
		_grenadeOnFocus = false;
		if (_state == kWalking && !_campFirst && !_squareFirst)
			commandDone();
	}
	return result;
}

bool WerdnaMazeView::tick() {
	// RUNNER 52: the ghost of Trebor moves while Werdna waits for a command
	if (_state == kWalking) {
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

	return MazeView::tick();
}

void WerdnaMazeView::enterWerdna(const MazeState &place, bool windows, bool party) {
	WerdnaMazeView *view = &views()._werdnaMaze;
	view->_windows = windows;
	view->_partyShown = party;
	view->_squareFirst = true;
	view->_grenadeOnFocus = false;

	// UTILITIE 9: a game left on level 0 asks to be saved again
	if (place.level == 0) {
		_G(mazeState) = place;
		WerdnaStart::quitExpedition();
		return;
	}

	// SHOPS 7: on level 5 the saved state of the level goes back into the
	// scenario (CXP 1,5); the other levels are as the scenario has them
	loadLevels();
	if (place.level == WerdnaSaveGame::kLevelStateLevel && place.level <= (int)_G(mazeLevels).size())
		_G(werdnaGame).readLevelState(_G(mazeLevels)[place.level - 1]);
	enter(&place);
}

void WerdnaMazeView::enterWerdna(const MazeState &place, bool windows, bool party,
		const Werdna::Visit &visit) {
	WerdnaMazeView *view = &views()._werdnaMaze;
	view->_windows = windows;
	view->_partyShown = party;
	view->_squareFirst = false;
	view->_grenadeOnFocus = false;

	_G(mazeLevels) = visit.levels;
	enter(&place);

	// Over what levelEntered() has just set up
	view->_ghost = visit.ghost;
	view->_patrols = visit.patrols;
	view->_fortuneX = visit.fortuneX;
	view->_fortuneY = visit.fortuneY;
	_G(adventurerFates) = visit.fates;
	_G(mazeState).spellsFizzle = visit.spellsFizzle;
	view->cancelDelay();
	view->_state = kWalking;
	view->redraw();
}

Werdna::Visit WerdnaMazeView::visit() {
	const WerdnaMazeView &view = views()._werdnaMaze;
	Werdna::Visit visit;
	visit.known = true;
	visit.ghost = view._ghost;
	visit.patrols = view._patrols;
	visit.fates = _G(adventurerFates);
	visit.fortuneX = view._fortuneX;
	visit.fortuneY = view._fortuneY;
	visit.spellsFizzle = _G(mazeState).spellsFizzle;
	visit.levels = _G(mazeLevels);
	return visit;
}

Common::Array<byte> WerdnaMazeView::levelState() {
	const int level = _G(mazeState).level;
	if (level != WerdnaSaveGame::kLevelStateLevel)
		return Common::Array<byte>();

	// The record's padding as the scenario has it, then the level as the
	// specials wrote it back
	return WerdnaSaveGame::makeLevelState(
		level <= (int)_G(mazeLevels).size() ? &_G(mazeLevels)[level - 1] : nullptr,
		_G(scenario).stateLevelRecord);
}

} // End of namespace InMaze
} // End of namespace Wizardry
