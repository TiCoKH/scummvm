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
#include "wizardry/game/block_spells.h"
#include "wizardry/game/equip.h"
#include "wizardry/game/maze.h"
#include "wizardry/ui/maze_screens.h"
#include "wizardry/views/maze/block_battle_view.h"
#include "wizardry/views/maze/block_ending_view.h"
#include "wizardry/views/maze/block_meeting_view.h"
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
	kMsgFloat = 2104,    // '$' stands for what is floated over
	kMsgQuit = 724,
	kMsgQuitYes = 725,
	kMsgQuitNo = 726,
	kMsgInspectMenu = 810,
	kMsgInspect = 811,
	kMsgQuickSave = 2015,
	kMsgWhat = 631,
	kMsgLocked = 714,
	kMsgSecretDoor = 799,
	kMsgCastCalific = 803,
	kMsgNothing = 805,
	kMsgFoundDoor = 807,      // '^' stands for the name
	kMsgSecretMenu = 808,
	kMsgPickMenu = 809,
	kMsgSecretTitle = 812,
	kMsgDone = 890,
	kMsgCastDesto = 891,
	kMsgPickTheLock = 892,
	kMsgPicked = 893,         // '^' stands for the name
	kMsgNotOpened = 894,
	kMsgPicking = 898,
	kMsgPickTitle = 899,
	kMsgSearching = 2010,
	kMsgUnlocks = 2103,
	kMsgSeesSomething = 806,  // '^' stands for the name
	kMsgFoundNothing = 713,
	kMsgYesNo = 2100,
	kMsgGotItem = 2102,       // '^' stands for the name
	kMsgSearchAsk = 2107,
	kMsgAnswer = 2108,
	kMsgWrong = 2109,
	kMsgRight = 2110,
	kMsgNoGold = 2111,
	kMsgFee = 2113,           // '^' stands for the fee
	kMsgPay = 2114,
	kMsgAskYes = 2115,
	kMsgAskNo = 2116,
	kMsgWade = 780
};

// SPECIAL 22: an outcome above this is a message, else a flag
enum {
	kMaxOutcomeFlag = 63,
	kMaxAnswer = 38
};

// REWARDS 21: the base of the chance of finding a hidden item
enum {
	kItemChance = 50
};

// REWARDS 32: the dots of picking, and the wait after a lock did not open
enum {
	kPickTime = 20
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

/** REWARDS 6: a mage spell of the level given, known and with a slot left, is used up */
static bool castMageSpell(Character &c, uint spell, uint level) {
	if (c.status != kStatusOk || !c.knowsSpellWizardry5(spell) || c.mageSlots[level - 1] <= 0)
		return false;
	--c.mageSlots[level - 1];
	return true;
}

// SPECIAL 46: the text up to the next '/', going on into the next message
// where none is left
static Common::String nextToken(const MessageData &messages, uint &id, Common::String &rest) {
	size_t slash = rest.findFirstOf('/');
	if (slash == Common::String::npos) {
		rest = messages.get(++id);
		slash = rest.findFirstOf('/');
		if (slash == Common::String::npos)
			return Common::String();
	}
	const Common::String token(rest.c_str(), slash);
	rest = Common::String(rest.c_str() + slash + 1);
	return token;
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
	_G(blockLevels).apply(_level, level);

	EngineDice dice;
	_areas.build(_level, dice);
	_stalkers.clear();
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
	case kAfterFight: {
		// RUNNER 51: a person may be met instead; one killed is
		// replaced by its partner (monster word 45)
		EngineDice dice;
		const Monster &m = _G(monsters)[_fightMonster];
		if ((m.personFlags & 1) && m.person >= 0 && _G(blockLevels).killed(m.person))
			_fightMonster = m.partnerId;
		else if (BlockMeeting::meets(m, dice) && BlockMeetingView::start(m.person))
			break;
		BlockBattleView::start(_fightMonster, _fightKind);
		break;
	}
	case kAfterSpecial:
		if (!runSpecial(_special))
			commandDone();
		break;
	case kAfterPit:
		pitDone();
		break;
	case kAfterLeave:
		leave();
		break;
	case kAfterConveyor:
		conveyorDone();
		break;
	case kAfterPool:
		if (BlockWalk::partyOut(_G(party)))
			pitDone();
		else
			startWade();
		break;
	default:
		commandDone();
		break;
	}
}

void BlockMazeView::forward(bool kick) {
	BlockMazeState &state = _G(blockMazeState);

	// Only a kick goes through a door, and not a locked one (RUNNER 87)
	const uint wall = BlockWalk::wall(_level, state.x, state.y, state.facing);
	const uint lock = state.locks[state.facing & 3];
	if (lock == 1 || lock == 2) {
		g_engine->speakerCue(WizardryEngine::kCueWall);
		say(_G(messages).get((kick && wall == kDoor) ? kMsgLocked : kMsgOuch));
		return;
	}
	if (lock == 3 || (wall != kOpen && !(kick && wall == kDoor))) {
		// RUNNER 84 sounds; a kick at a wall (RUNNER 85) does not
		if (lock == 3 || !kick)
			g_engine->speakerCue(WizardryEngine::kCueWall);
		say(_G(messages).get(kMsgOuch));
		return;
	}

	// RUNNER 83
	g_engine->speakerCue(WizardryEngine::kCueStep);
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
	_stepped = true;
	BlockWalk::darkness(_G(blockMazeState), _level, _areas);
	stepOn(0);
}

void BlockMazeView::stepOn(uint first) {
	if (squareSpecials(first))
		return;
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
	const MessageData &messages = _G(messages);

	uint indices[BlockMaze::kSquares];
	const uint count = _level.squaresAt(state.x, state.y, indices, BlockMaze::kSquares, state.levelFlags());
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
	_G(blockLevels).enterLevel(state);
	memset(state.locks, 0, sizeof(state.locks));
	state.x = _level.blockX(block) + x;
	state.y = _level.blockY(block) + y;
	BlockWalk::darkness(state, _level, _areas);
	_state = kWalking;
	commandDone();
}

void BlockMazeView::backToTown() {
	BlockEndingView::backToTown();
}

void BlockMazeView::commandDone() {
	const bool kicked = _kicked;
	_kicked = false;

	EngineDice dice;
	if (_commandTaken) {
		// RUNNER 78, before the next command
		_commandTaken = false;
		const bool stepped = _stepped;
		_stepped = false;
		Common::Array<int16> said;
		const int monster = BlockWalk::stalk(_stalkers, _G(blockMazeState), stepped, dice, said);
		for (uint i = 0; i < said.size(); ++i)
			say(_G(messages).get(said[i]));
		if (monster >= 0) {
			// RUNNER 79: the room becomes one where fights come often
			const BlockMazeState &state = _G(blockMazeState);
			_areas.set(BlockAreas::kAreaFightOften, _level, state.x, state.y,
				_areas.has(BlockAreas::kAreaFight, _level, state.x, state.y));
			fight(monster);
			return;
		}
		if (!said.empty())
			return;
	}
	if (_G(party).size() && BlockWalk::encounterDue(_level, _areas, _G(blockMazeState), kicked, dice))
		encounter();
	else
		redraw();
}

void BlockMazeView::encounter() {
	EngineDice dice;
	fight(BlockWalk::encounterMonster(_level, _G(blockMazeState), dice));
}

void BlockMazeView::fight(int monster) {
	const BlockMazeState &state = _G(blockMazeState);
	if (monster < 0 || monster >= (int)_G(monsters).size()) {
		redraw();
		return;
	}

	_fightMonster = monster;
	_fightKind = BlockWalk::roomKind(_level, _areas, state);
	say(_G(messages).get(kMsgEncounter), kAfterFight);
}

bool BlockMazeView::squareSpecials(uint first) {
	enum {
		kMostCarried = 64   // conveyors carrying onto conveyors
	};

	BlockMazeState &state = _G(blockMazeState);
	uint indices[BlockMaze::kSquares];
	uint count = _level.squaresAt(state.x, state.y, indices, BlockMaze::kSquares, state.levelFlags());
	uint carried = 0;
	for (uint i = first; i < count; ++i) {
		const BlockMaze::Square &s = _level.square(indices[i]);
		if (s.type == BlockMaze::kSpecialConveyor) {
			if (s.a > 0) {
				// RUNNER 50: its text first
				_special = indices[i];
				_scanNext = i + 1;
				say(_G(messages).get(s.a), kAfterConveyor);
				return true;
			}
			EngineDice dice;
			if (BlockWalk::conveyor(_level, state, indices[i], dice) && ++carried < kMostCarried) {
				// RUNNER 64 starts again with the squares where it lands
				BlockWalk::darkness(state, _level, _areas);
				count = _level.squaresAt(state.x, state.y, indices, BlockMaze::kSquares, state.levelFlags());
				i = (uint)-1;
			}
		} else if (s.type == BlockMaze::kSpecialExits && s.a == 0) {
			if (BlockWalk::exits(_level, _G(blockLevels), state, indices[i]))
				BlockWalk::darkness(state, _level, _areas);
		} else if (s.type == BlockMaze::kSpecialSetWalls) {
			if (BlockWalk::setWalls(_level, state, indices[i]))
				BlockWalk::darkness(state, _level, _areas);
		} else if (s.type == BlockMaze::kSpecialSetFlag) {
			BlockWalk::changeFlag(_level, _G(blockLevels), state, indices[i]);
		} else if (s.type == BlockMaze::kSpecialOther && s.b == 2) {
			BlockWalk::setEncounterTables(_level, state, indices[i]);
		} else if (s.type == BlockMaze::kSpecialOther && s.b == 3) {
			BlockWalk::antiMagic(_level, state, indices[i]);
		} else if (s.type == BlockMaze::kSpecialFight) {
			EngineDice dice;
			const int monster = BlockWalk::fightSquare(_level, _G(blockLevels), state, indices[i], _stalkers, dice);
			if (monster >= 0) {
				_areas.set(BlockAreas::kAreaFightOften, _level, state.x, state.y, true);
				fight(monster);
				return true;
			}
		} else if (s.type == BlockMaze::kSpecialExits || (s.type == BlockMaze::kSpecialMessage && s.a > 0) ||
				s.type == BlockMaze::kSpecialNeedsItem || s.type == BlockMaze::kSpecialPit ||
				s.type == BlockMaze::kSpecialFee || s.type == BlockMaze::kSpecialRiddle ||
				s.type == BlockMaze::kSpecialChoice || (s.type == BlockMaze::kSpecialOther && s.b == 0) ||
				s.type == BlockMaze::kSpecialPool ||
				(s.type == BlockMaze::kSpecialOther && s.b == 1)) {
			// RUNNER 76: SPECIAL 1 takes over, and the step ends there
			return runSpecial(indices[i]);
		}
	}
	return false;
}

void BlockMazeView::conveyorDone() {
	BlockMazeState &state = _G(blockMazeState);
	EngineDice dice;
	const bool carried = BlockWalk::conveyor(_level, state, _special, dice);
	BlockWalk::darkness(state, _level, _areas);
	stepOn(carried ? 0 : _scanNext);
}

bool BlockMazeView::runSpecial(uint index) {
	BlockMazeState &state = _G(blockMazeState);
	const BlockMaze::Square &s = _level.square(index);
	if (s.type == BlockMaze::kSpecialExits) {
		// SPECIAL 39: the text, then the locks
		if (BlockWalk::exits(_level, _G(blockLevels), state, index))
			BlockWalk::darkness(state, _level, _areas);
		if (s.a <= 0)
			return false;
	} else if (s.type == BlockMaze::kSpecialOther && s.b == 1) {
		// SPECIAL 44: c bit 8 pauses instead of waiting; then the square is
		// off for now (c low byte 1) or for good too (2)
		const uint off = s.c & 0xff;
		if (off > 0)
			_G(blockLevels).setFlag(state, s.flag, off > 1);
		if (s.a <= 0)
			return false;
		showText(s.a, !(s.c & 0x100));
		return true;
	} else if (s.type == BlockMaze::kSpecialNeedsItem) {
		// SPECIAL 41: without the item the party steps back
		const bool has = BlockWalk::partyHas(_G(party), s.b);
		showText(s.a);
		const uint next = s.a + (has ? (s.c >> 8) & 0xff : s.c & 0xff);
		_text.push_back(BlockText::build(_G(messages), next, false));
		_pushBack = !has;
		return true;
	} else if (s.type == BlockMaze::kSpecialFee || s.type == BlockMaze::kSpecialRiddle) {
		_special = index;
		showText(s.a);
		_textNext = (s.type == BlockMaze::kSpecialFee) ? kTextFee : kTextRiddle;
		return true;
	} else if (s.type == BlockMaze::kSpecialOther && s.b == 0) {
		// SPECIAL 49: buttons for levels c low byte to c high byte
		_special = index;
		_ask = kAskButton;
		_state = kAsk;
		redraw();
		return true;
	} else if (s.type == BlockMaze::kSpecialPool) {
		// SPECIAL 28: its text, then who wades in
		_special = index;
		if (s.a > 0) {
			showText(s.a);
			_textNext = kTextPool;
		} else {
			startWade();
		}
		return true;
	} else if (s.type == BlockMaze::kSpecialChoice) {
		// SPECIAL 45: text a + b first, if b is given
		_special = index;
		if (s.b > 0) {
			showText(s.a + s.b);
			_textNext = kTextChoice;
		} else {
			startChoice();
		}
		return true;
	} else if (s.type == BlockMaze::kSpecialPit) {
		const MessageData &messages = _G(messages);
		if (state.levitate > 0 && (s.c & 0x1000)) {
			say(fillIn(messages.get(kMsgFloat), '$', messages.get(s.a)));
			return true;
		}
		EngineDice dice;
		BlockWalk::pit(_G(party), _level, state, index, dice);
		if (s.a > 0)
			say(messages.get(s.a), kAfterPit);
		else
			pitDone();
		return true;
	} else if (s.type != BlockMaze::kSpecialMessage || s.a <= 0) {
		return false;
	}
	showText(s.a);
	return true;
}

void BlockMazeView::pitDone() {
	if (!BlockWalk::partyOut(_G(party))) {
		redraw();
		commandDone();
		return;
	}
	// SPECIAL 24, then SHOPS 33 as after a fight
	const BlockMazeState &state = _G(blockMazeState);
	EngineDice dice;
	BlockBattle::wipeOut(_G(party), _level, state, _G(scenario).levelCount(), dice);
	g_events->replaceView("Town.Castle", true);
}

void BlockMazeView::showText(uint first, bool wait) {
	_text = BlockText::build(_G(messages), first, wait);
	_textRows = BlockText::windowLines(_G(messages), first);
	_textScreen = 0;
	_state = kText;
	textPicture();
	if (!_text[0].waitKey)
		delayFrames(kPauseFrames);
	redraw();
}

void BlockMazeView::nextTextScreen() {
	// SPECIAL 8: then back to the maze
	if (++_textScreen >= _text.size()) {
		_text.clear();
		const TextNext next = _textNext;
		_textNext = kTextLeave;
		if (next == kTextRiddle || next == kTextFee) {
			startAsk();
		} else if (next == kTextChoice) {
			startChoice();
		} else if (next == kTextPool) {
			startWade();
		} else if (next == kTextSay) {
			_state = kWalking;
			say(_textSaid, kAfterLeave);
		} else {
			leave();
		}
		return;
	}
	textPicture();
	if (!_text[_textScreen].waitKey)
		delayFrames(kPauseFrames);
	redraw();
}

void BlockMazeView::textPicture() {
	const int id = _text[_textScreen].picture;
	if (id < 0 || id == _pictureId)
		return;
	_pictureId = id;
	_picture = TileImage();
	if (id > 0)
		_G(pictures).load(id, _picture);
}

void BlockMazeView::startAsk() {
	const BlockMaze::Square &s = _level.square(_special);
	const MessageData &messages = _G(messages);
	_typed.clear();
	if (s.type == BlockMaze::kSpecialRiddle) {
		_ask = kAskAnswer;
		_state = kAsk;
		redraw();
		return;
	}

	_feeText = s.c & 0xff;
	if ((s.c & 0x2000) && _feeText > 0) {
		// The fee's digits, then what is said once paid if there is more
		const Common::String &digits = messages.get(s.a + _feeText);
		_fee = 0;
		for (uint i = 0; i < digits.size(); ++i) {
			if (Common::isDigit(digits[i]))
				_fee = _fee * 10 + digits[i] - '0';
		}
		++_feeText;
		if (!messages.contains(s.a + _feeText))
			_feeText = 0;
		_ask = kAskPay;
	} else if (s.c & 0x200) {
		_ask = kAskSearch;
	} else {
		_ask = kAskSearch;
		feeDone();
		return;
	}
	_state = kAsk;
	redraw();
}

void BlockMazeView::answer() {
	BlockMazeState &state = _G(blockMazeState);
	const MessageData &messages = _G(messages);
	const BlockMaze::Square &s = _level.square(_special);

	// Answers follow from a + c low byte; one starting $ need only be in it
	bool right = false;
	for (uint id = s.a + (s.c & 0xff); messages.contains(id); ++id) {
		const Common::String &answer = messages.get(id);
		if (answer.hasPrefix("$")) {
			if (answer.size() > 1 && _typed.contains(answer.c_str() + 1))
				right = true;
		} else if (answer == _typed) {
			right = true;
		}
	}

	// SPECIAL 22: the outcome of each is a flag set and the other cleared
	const uint whenRight = s.b;
	const uint whenWrong = (s.c >> 8) & 0xff;
	_state = kWalking;
	if (!right && whenRight > kMaxOutcomeFlag) {
		_pushBack = true;
		say(messages.get(kMsgWrong), kAfterLeave);
		return;
	}
	if (right && whenWrong > kMaxOutcomeFlag) {
		say(messages.get(kMsgRight), kAfterLeave);
	} else {
		state.setFlag(right ? whenRight : whenWrong, true);
		state.setFlag(right ? whenWrong : whenRight, false);
	}
	if (right && s.flag > 0)
		state.setFlag(s.flag, true);
	if (_state != kSaid)
		leave();
}

void BlockMazeView::feeDone() {
	BlockMazeState &state = _G(blockMazeState);
	Party &party = _G(party);
	const MessageData &messages = _G(messages);
	const BlockMaze::Square &s = _level.square(_special);
	_state = kWalking;

	if (_ask == kAskPay && _fee > 0) {
		// The first who can pay; else all the gold to the first member
		int payer = -1;
		for (int i = party.size() - 1; i >= 0; --i) {
			if (party.member(i).gold >= _fee)
				payer = i;
		}
		if (payer < 0) {
			payer = 0;
			party.poolGold(0);
		}
		if (party.member(payer).gold < _fee) {
			say(messages.get(kMsgNoGold), kAfterLeave);
			return;
		}
		party.member(payer).gold -= _fee;
	}
	_fee = 0;

	// c bit 8 clears flag b; else item b is found (SPECIAL 27)
	_textSaid.clear();
	if (s.c & 0x100) {
		state.setFlag(s.b, false);
	} else {
		EngineDice dice;
		const int got = BlockWalk::giveItem(party, s.b, s.c & 0x1000, dice);
		if (got >= 0)
			_textSaid = fillIn(messages.get(kMsgGotItem), '^', party.member(got).name);
		else
			_textSaid = messages.get(kMsgFoundNothing);
	}
	const uint off = (s.c >> 10) & 3;
	if (off > 0)
		_G(blockLevels).setFlag(state, s.flag, off > 1);

	if (_feeText > 0) {
		showText(s.a + _feeText, false);
		_textNext = _textSaid.empty() ? kTextLeave : kTextSay;
	} else if (!_textSaid.empty()) {
		say(_textSaid, kAfterLeave);
	} else {
		leave();
	}
}

void BlockMazeView::askKey(uint16 ascii) {
	if (_ask == kAskDepth) {
		const int depths = _level.square(_special).b;
		const int letter = toupper(ascii);
		if (ascii == kKeyReturn)
			startWade();
		else if (letter >= 'A' && letter < 'A' + depths)
			dive(letter - 'A' + 1);
		return;
	}
	if (_ask == kAskButton) {
		const BlockMaze::Square &s = _level.square(_special);
		const int first = s.c & 0xff;
		const int last = (s.c >> 8) & 0xff;
		const int letter = toupper(ascii);
		if (ascii == kKeyReturn)
			leave();
		else if (letter >= 'A' && letter <= 'A' + last - first)
			ride(first + letter - 'A');
		return;
	}
	if (_ask != kAskAnswer) {
		if (isKey(ascii, kMsgAskYes))
			feeDone();
		else if (isKey(ascii, kMsgAskNo))
			leave();
		return;
	}

	if (ascii == kKeyReturn) {
		answer();
		return;
	}
	if (ascii == kKeyBackspace) {
		if (!_typed.empty())
			_typed.deleteLastChar();
	} else if (ascii >= ' ' && ascii < 127 && _typed.size() < kMaxAnswer) {
		_typed += (char)toupper(ascii);
	}
	redraw();
}

void BlockMazeView::ride(int level) {
	BlockMazeState &state = _G(blockMazeState);
	if (level == state.level || level < 1 || level > BlockMaze::kLevels) {
		leave();
		return;
	}
	// The same x and y on the other level
	state.level = level;
	loadLevel();
	_G(blockLevels).enterLevel(state);
	memset(state.locks, 0, sizeof(state.locks));
	BlockWalk::darkness(state, _level, _areas);
	leave();
}

void BlockMazeView::startWade() {
	_deed = kDeedWade;
	_state = kWho;
	redraw();
}

void BlockMazeView::dive(uint depth) {
	const BlockMaze::Square &s = _level.square(_special);
	EngineDice dice;
	Common::Array<Common::String> lines;
	int monster;
	BlockWalk::dive(_G(party), _doer, s.c, depth, _G(messages), dice, lines, monster);

	_state = kWalking;
	for (uint i = 0; i < lines.size(); ++i)
		say(lines[i], kAfterPool);
	if (monster >= 0) {
		// SPECIAL 35: a fight in a guarded room
		fight(monster);
		_fightKind = BlockBattle::kGuardedRoom;
	} else if (lines.empty()) {
		startWade();
	}
}

void BlockMazeView::startChoice() {
	enum {
		kMsgThereAre = 950,   // '^' stands for how many, '$' for what
		kMsgPress = 951,      // '^' stands for the last letter
		kMsgToLeave = 952,
		kMaxOptions = 15
	};

	const MessageData &messages = _G(messages);
	const BlockMaze::Square &s = _level.square(_special);
	const uint count = MIN<uint>(s.c & 15, kMaxOptions);

	uint id = s.a;
	Common::String rest = messages.get(id);
	const Common::String name = nextToken(messages, id, rest);
	const Common::String verb = nextToken(messages, id, rest);
	_options.clear();
	for (uint i = 0; i < count; ++i)
		_options.push_back(nextToken(messages, id, rest));
	_sequence = nextToken(messages, id, rest);

	_choiceLines.clear();
	_choiceLines.push_back(fillIn(fillIn(messages.get(kMsgThereAre), '^', Common::String((char)('0' + count))),
		'$', name));
	_choiceLines.push_back(fillIn(messages.get(kMsgPress), '^', Common::String((char)('A' + count - 1))));
	_choiceLines.push_back(verb + messages.get(kMsgToLeave));
	_chosen = 0;
	_chosenCount = 0;
	_choiceWrong = false;
	_state = kChoice;
	redraw();
}

void BlockMazeView::choiceKey(uint16 ascii) {
	const BlockMaze::Square &s = _level.square(_special);
	const char letter = (char)toupper(ascii);
	if (ascii == kKeyReturn) {
		// Leaving after a letter counts as wrong
		if (_chosenCount == 0)
			leave();
		else
			choiceDone(true);
		return;
	}
	if (letter < 'A' || letter >= (char)('A' + _options.size()))
		return;
	const uint option = letter - 'A';
	if ((_chosen >> option) & 1)
		return;

	_chosen |= 1 << option;
	if (s.c & 0x4000) {
		if (!_sequence.contains(letter))
			_choiceWrong = true;
	} else if (_chosenCount >= _sequence.size() || _sequence[_chosenCount] != letter) {
		_choiceWrong = true;
	}
	++_chosenCount;
	if (_chosenCount >= _sequence.size()) {
		choiceDone(_choiceWrong);
		return;
	}
	redraw();
}

void BlockMazeView::choiceDone(bool wrong) {
	BlockMazeState &state = _G(blockMazeState);
	const BlockMaze::Square &s = _level.square(_special);
	const uint whenRight = (s.c >> 9) & 31;
	const uint whenWrong = (s.c >> 4) & 31;
	state.setFlag(wrong ? whenWrong : whenRight, true);
	state.setFlag(wrong ? whenRight : whenWrong, false);
	leave();
}

void BlockMazeView::inspect(int result) {
	enum {
		kSecretDoors,
		kHiddenItems,
		kDeadBodies,
		kLeave
	};

	const BlockMazeState &state = _G(blockMazeState);
	if (result < 0)
		return;
	if (result == kSecretDoors) {
		// REWARDS 23: not where it is open ahead
		if (BlockWalk::wall(_level, state.x, state.y, state.facing) == kOpen) {
			_state = kWalking;
			say(_G(messages).get(kMsgWhat));
		} else {
			_state = kSecretMenu;
			redraw();
		}
		return;
	}
	if (result == kLeave) {
		leave();
		return;
	}

	byte reached[BlockMaze::kBlockSize];
	_dots = BlockWalk::search(_level, state, reached);
	_dotsShown = 0;
	_found = BlockWalk::bodiesFound(_G(party), _level, state, reached);
	_search = (result == kHiddenItems) ? kSearchItem : kSearchBodies;
	_state = kSearching;
	delayFrames(1);
	redraw();
}

void BlockMazeView::secretDoor(int result) {
	enum {
		kSearch,
		kCalific,
		kLeave
	};

	if (result == kSearch) {
		byte reached[BlockMaze::kBlockSize];
		_dots = BlockWalk::search(_level, _G(blockMazeState), reached);
		_dotsShown = 0;
		_search = kSearchDoor;
		_state = kSearching;
		delayFrames(1);
		redraw();
	} else if (result == kCalific) {
		_deed = kDeedCalific;
		_state = kWho;
		redraw();
	} else if (result == kLeave) {
		leave();
	}
}

void BlockMazeView::pickLock() {
	const BlockMazeState &state = _G(blockMazeState);
	const uint lock = state.locks[state.facing & 3];
	if (lock == 0 || lock == 3 || BlockWalk::wall(_level, state.x, state.y, state.facing) != kDoor) {
		say(_G(messages).get(kMsgWhat));
		return;
	}

	// A lock of 2 is not opened this way
	_lockSquare = BlockWalk::lockedSquare(_level, state);
	_canOpen = lock == 1 && _lockSquare >= 0;
	_state = kPickMenu;
	redraw();
}

void BlockMazeView::pickChoice(int result) {
	enum {
		kPick,
		kDesto,
		kLeave
	};

	if (result == kPick || result == kDesto) {
		_deed = (result == kPick) ? kDeedPick : kDeedDesto;
		_state = kWho;
		redraw();
	} else if (result == kLeave) {
		leave();
	}
}

void BlockMazeView::doerChosen(uint member) {
	BlockMazeState &state = _G(blockMazeState);
	Character &c = _G(party).member(member);
	const MessageData &messages = _G(messages);
	EngineDice dice;

	switch (_deed) {
	case kDeedWade:
		_doer = member;
		_ask = kAskDepth;
		_state = kAsk;
		redraw();
		return;

	case kDeedCalific:
		// REWARDS 28
		if (!castMageSpell(c, BlockSpells::kCalific, 3)) {
			_state = kSecretMenu;
			redraw();
			return;
		}
		_state = kWalking;
		say(messages.get(kMsgDone));
		if (BlockWalk::secretDoorAhead(_level, state)) {
			BlockWalk::openSecretDoor(_level, state);
			keepLevel();
			say(messages.get(kMsgSecretDoor));
		} else {
			say(messages.get(kMsgNothing));
		}
		return;

	case kDeedDesto: {
		// REWARDS 33
		if (!castMageSpell(c, BlockSpells::kDesto, 2)) {
			_state = kPickMenu;
			redraw();
			return;
		}
		_state = kWalking;
		say(messages.get(kMsgDone));
		const int chance = BlockWalk::lockChance(_level, state, _lockSquare, c, true);
		if (((int)dice.roll(100) < chance) && _canOpen) {
			BlockWalk::unlock(_level, state, _lockSquare);
			keepLevel();
			say(messages.get(kMsgUnlocks));
		} else {
			say(messages.get(kMsgNotOpened));
		}
		return;
	}

	default:
		// REWARDS 32: no picking while a lock that did not open is fresh
		if (c.status != kStatusOk) {
			_state = kPickMenu;
			redraw();
			return;
		}
		if (state.timers[2] > 0)
			_canOpen = false;
		_doer = member;
		_dots = kPickTime + dice.roll(kPickTime);
		_dotsShown = 0;
		_search = kSearchPick;
		_state = kSearching;
		delayFrames(1);
		redraw();
		return;
	}
}

void BlockMazeView::searchDone() {
	BlockMazeState &state = _G(blockMazeState);
	const MessageData &messages = _G(messages);
	Party &party = _G(party);
	EngineDice dice;

	switch (_search) {
	case kSearchDoor: {
		// REWARDS 27, 20: someone may find it
		_state = kWalking;
		const int who = BlockWalk::secretDoorAhead(_level, state) ? BlockWalk::searchRoll(party, 0, dice) : -1;
		if (who >= 0) {
			BlockWalk::openSecretDoor(_level, state);
			keepLevel();
			say(fillIn(messages.get(kMsgFoundDoor), '^', party.member(who).name));
		} else {
			say(messages.get(kMsgNothing));
		}
		return;
	}

	case kSearchItem: {
		// REWARDS 21, 20: what is found acts as a special
		_state = kWalking;
		const int square = BlockWalk::hiddenItem(_level, state);
		const int who = (square >= 0) ? BlockWalk::searchRoll(party, kItemChance, dice) : -1;
		if (who < 0) {
			say(messages.get(kMsgNothing));
			return;
		}
		BlockWalk::reveal(_level, _G(blockLevels), state, square);
		_special = square;
		say(fillIn(messages.get(kMsgSeesSomething), '^', party.member(who).name), kAfterSpecial);
		return;
	}

	case kSearchPick: {
		_state = kWalking;
		const Character &c = party.member(_doer);
		const int chance = BlockWalk::lockChance(_level, state, _lockSquare, c, false);
		if (((int)dice.roll(100) < chance) && _canOpen) {
			BlockWalk::unlock(_level, state, _lockSquare);
			keepLevel();
			say(fillIn(messages.get(kMsgPicked), '^', c.name));
		} else {
			if (state.timers[2] == 0)
				state.timers[2] = kPickTime + dice.roll(kPickTime);
			say(messages.get(kMsgNotOpened));
		}
		return;
	}

	default:
		_state = kInspect;
		redraw();
		return;
	}
}

void BlockMazeView::keepLevel() {
	const BlockMazeState &state = _G(blockMazeState);
	_G(blockLevels).keep(_level, state.level, state);
}

void BlockMazeView::leave() {
	_state = kWalking;
	if (_pushBack) {
		_pushBack = false;
		BlockWalk::stepBack(_G(blockMazeState), _level);
		BlockWalk::darkness(_G(blockMazeState), _level, _areas);
	}
	commandDone();
}

void BlockMazeView::setDelay(uint16 ascii) {
	if (ascii == kKeyBackspace) {
		if (!_typed.empty())
			_typed.deleteLastChar();
	} else if (ascii != kKeyReturn) {
		if (Common::isDigit(ascii) && _typed.size() < 2)
			_typed += (char)ascii;
	} else {
		const int delay = _typed.empty() ? 0 : atoi(_typed.c_str());
		if (delay > 0 && delay < 100)
			_G(messageDelay) = delay;
		_state = kWalking;
		commandDone();
		return;
	}
	redraw();
}

void BlockMazeView::drawBackground(Screens &screens) {
	// Everything is drawn in drawTown()
}

void BlockMazeView::drawTown(Screens &screens) {
	MazeScreens mazeScreens(screens);

	const BlockMazeState &state = _G(blockMazeState);
	const BlockMazeState &shown = (_state == kArrow) ? _arrowFrom : state;
	mazeScreens.drawBlockMaze(_level, _areas, shown, state.partyShown, (_state == kArrow) ? _arrow : 0);

	// SPECIAL 8: the picture goes when the square is left
	if (_state == kWalking && _pictureId) {
		_pictureId = 0;
		_picture = TileImage();
	}
	if (!_picture.empty())
		mazeScreens.drawBlockPicture(_picture, state.partyShown);

	switch (_state) {
	case kSaid:
		if (!_said.empty())
			mazeScreens.drawMazePopup(_said[0]);
		break;
	case kPassage:
		mazeScreens.drawBlockPassage(_passageLines[0], _passageLines[1]);
		break;
	case kInspectMenu:
		mazeScreens.drawBlockMenu(_G(messages).get(kMsgInspect), _G(messages).get(kMsgInspectMenu), _menu);
		break;
	case kSecretMenu:
		mazeScreens.drawBlockMenu(_G(messages).get(kMsgSecretTitle), _G(messages).get(kMsgSecretMenu), _menu);
		break;
	case kPickMenu:
		mazeScreens.drawBlockMenu(_G(messages).get(kMsgPickTitle), _G(messages).get(kMsgPickMenu), _menu);
		break;
	case kWho: {
		static const uint ACTIONS[] = { kMsgPickTheLock, kMsgCastDesto, kMsgCastCalific, kMsgWade };
		mazeScreens.drawBlockWho(_G(messages).get(ACTIONS[_deed]));
		break;
	}
	case kText:
		if (_textScreen < _text.size())
			mazeScreens.drawBlockText(_textRows, _text[_textScreen].lines, _text[_textScreen].waitKey);
		break;
	case kSearching:
		mazeScreens.drawBlockSearch(_G(messages).get(_search == kSearchPick ? kMsgPicking : kMsgSearching), _dotsShown);
		break;
	case kInspect:
		mazeScreens.drawInspect(_found, _found.empty() ? nullptr : &_menu);
		break;
	case kInspectWho:
		mazeScreens.drawInspect(_found, nullptr);
		break;
	case kQuit:
		mazeScreens.drawMazePopup(_G(messages).get(kMsgQuit));
		break;
	case kDelay:
		mazeScreens.drawDelay(_typed);
		break;
	case kChoice:
		mazeScreens.drawBlockChoice(_choiceLines, _options, _chosen);
		break;
	case kAsk: {
		const MessageData &messages = _G(messages);
		Common::Array<Common::String> lines;
		if (_ask == kAskAnswer) {
			lines.push_back(messages.get(kMsgAnswer));
			mazeScreens.drawBlockAsk(lines, &_typed);
			break;
		}
		if (_ask == kAskDepth) {
			enum {
				kMsgDepths = 782,   // '$' stands for the last letter
				kMsgDive = 783,
				kMsgLeave = 781,
				kDepthTop = 8
			};
			const int depths = _level.square(_special).b;
			lines.push_back(fillIn(messages.get(kMsgDepths), '$', Common::String((char)('A' + depths - 1))));
			lines.push_back(messages.get(kMsgDive));
			lines.push_back(messages.get(kMsgLeave));
			mazeScreens.drawBlockAsk(lines, nullptr, kDepthTop);
			break;
		}
		if (_ask == kAskButton) {
			enum {
				kMsgButtons = 710,
				kMsgMarked = 711,   // '^' stands for the last letter
				kMsgPressOne = 712,
				kButtonsTop = 10
			};
			const BlockMaze::Square &s = _level.square(_special);
			const int count = ((s.c >> 8) & 0xff) - (s.c & 0xff);
			lines.push_back(messages.get(kMsgButtons));
			lines.push_back(fillIn(messages.get(kMsgMarked), '^', Common::String((char)('A' + count))));
			lines.push_back(messages.get(kMsgPressOne));
			mazeScreens.drawBlockAsk(lines, nullptr, kButtonsTop);
			break;
		}
		if (_ask == kAskPay) {
			lines.push_back(fillIn(messages.get(kMsgFee), '^', Common::String::format("%lld", (long long)_fee)));
			lines.push_back(messages.get(kMsgPay) + messages.get(kMsgYesNo));
		} else {
			lines.push_back(messages.get(kMsgSearchAsk) + messages.get(kMsgYesNo));
		}
		mazeScreens.drawBlockAsk(lines, nullptr);
		break;
	}
	default:
		break;
	}
}

void BlockMazeView::choose(int result, uint16 ascii) {
	BlockMazeState &state = _G(blockMazeState);
	Party &party = _G(party);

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

	case kInspectMenu:
		inspect(result);
		return;

	case kSecretMenu:
		secretDoor(result);
		return;

	case kPickMenu:
		pickChoice(result);
		return;

	case kWho:
		// REWARDS 5: RETURN goes back to the menu; at the pool it leaves
		if (ascii == kKeyReturn && _deed == kDeedWade) {
			leave();
		} else if (ascii == kKeyReturn) {
			_state = (_deed == kDeedCalific) ? kSecretMenu : kPickMenu;
			redraw();
		} else if (ascii >= '1' && ascii < '1' + (int)party.size()) {
			doerChosen(ascii - '1');
		}
		return;

	case kSearching:
		return;

	case kText:
		// SPECIAL 13: RETURN; a pause ends at any key
		if (_textScreen < _text.size() && _text[_textScreen].waitKey) {
			if (ascii == kKeyReturn)
				nextTextScreen();
		} else {
			cancelDelay();
			nextTextScreen();
		}
		return;

	case kInspect:
		// REWARDS 2: no one found, any key leaves; G)ET while there is room
		if (_found.empty() || result == 1) {
			_state = kWalking;
			commandDone();
		} else if (result == 0 && !party.isFull()) {
			_state = kInspectWho;
			redraw();
		}
		return;

	case kInspectWho:
		chooseInspectWho(ascii);
		return;

	case kQuit:
		// UTILITIE 13
		if (isKey(ascii, kMsgQuitYes)) {
			BlockWalk::quit(party, _level, state);
			g_events->replaceView("Town.Castle", true);
		} else if (isKey(ascii, kMsgQuitNo)) {
			// The party is written back where it stands, which a save does here
			_state = kWalking;
			say(_G(messages).get(kMsgQuickSave));
		}
		return;

	case kDelay:
		setDelay(ascii);
		return;

	case kAsk:
		askKey(ascii);
		return;

	case kChoice:
		choiceKey(ascii);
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

	chooseCommand(ascii);
}

void BlockMazeView::chooseInspectWho(uint16 ascii) {
	Party &party = _G(party);

	// REWARDS 15: RETURN or one already got goes back
	if (ascii == kKeyReturn) {
		_state = kInspect;
	} else if (ascii >= 'A' && ascii < 'A' + _found.size()) {
		const uint index = ascii - 'A';
		if (_found[index] != Screens::kNobody && BlockWalk::pickUp(party, _found[index]))
			_found[index] = Screens::kNobody;
		_state = kInspect;
	} else {
		return;
	}
	redraw();
}

void BlockMazeView::chooseCommand(uint16 ascii) {
	BlockMazeState &state = _G(blockMazeState);

	// RUNNER 63: the keys of table 722
	_commandTaken = true;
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
	case 'I':
		_state = kInspectMenu;
		redraw();
		break;
	case 'Q':
		_state = kQuit;
		redraw();
		break;
	case 'P':
		pickLock();
		break;
	case 'T':
		_typed.clear();
		_state = kDelay;
		redraw();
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
		if (_alarm) {
			_alarm = false;
			encounter();
			return;
		}
		if (_scanAfter >= 0) {
			// The specials go on with the squares after it
			const BlockMazeState &state = _G(blockMazeState);
			uint indices[BlockMaze::kSquares];
			const uint count = _level.squaresAt(state.x, state.y, indices, BlockMaze::kSquares, state.levelFlags());
			uint first = 0;
			while (first < count && (int)indices[first] <= _scanAfter)
				++first;
			_scanAfter = -1;
			if (squareSpecials(first))
				return;
		}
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
	case kText:
		nextTextScreen();
		break;
	case kSearching:
		// REWARDS 13 once every square has its dot
		if (_dotsShown < _dots) {
			++_dotsShown;
			delayFrames(1);
			redraw();
		} else {
			searchDone();
		}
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

void BlockMazeView::resume(int scanAfter) {
	Party &party = _G(party);
	for (uint i = 0; i < party.size(); ++i)
		Equip::recalcWizardry5(party.member(i), _G(items));

	BlockMazeView *view = static_cast<BlockMazeView *>(g_events->findView("BlockMaze"));
	view->_loadedLevel = -1;
	view->_campFirst = false;
	view->_scanAfter = scanAfter;
	g_events->replaceView("BlockMaze", true);
}

void BlockMazeView::alarm() {
	BlockMazeView *view = static_cast<BlockMazeView *>(g_events->findView("BlockMaze"));
	view->_alarm = true;
}

void BlockMazeView::drawMaze(Screens &screens) {
	MazeScreens mazeScreens(screens);

	const BlockMazeState &state = _G(blockMazeState);
	mazeScreens.drawBlockMaze(_level, _areas, state, state.partyShown, 0);
}

bool BlockMazeView::msgFocus(const FocusMessage &msg) {
	_state = kWalking;
	_said.clear();
	_after = kAfterNone;
	loadLevel();

	// REWARDS 82: the level's flags afresh; REWARDS 83: no locks
	BlockMazeState &state = _G(blockMazeState);
	_G(blockLevels).enterLevel(state);
	memset(state.locks, 0, sizeof(state.locks));

	// The original went in by way of the camp; it opens once the view
	// has its focus. Back from camp or a fight, REWARDS 82 lays out the
	// rooms afresh and RUNNER 63 looks for a fight before the next command.
	if (_campFirst) {
		delayFrames(1);
	} else if (_G(party).size()) {
		EngineDice dice;
		_areas.build(_level, dice);
		_stalkers.clear();
		_focusCheck = true;
		delayFrames(1);
	}
	BlockWalk::darkness(_G(blockMazeState), _level, _areas);

	return TownView::msgFocus(msg);
}

} // End of namespace InMaze
} // End of namespace Wizardry
