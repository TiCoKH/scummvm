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

#ifndef WIZARDRY_VIEWS_MAZE_BLOCK_MAZE_VIEW_H
#define WIZARDRY_VIEWS_MAZE_BLOCK_MAZE_VIEW_H

#include "wizardry/game/block_text.h"
#include "wizardry/game/block_walk.h"
#include "wizardry/resources/tile_image.h"
#include "wizardry/views/town/town_view.h"

namespace Wizardry {
namespace InMaze {

/**
 * Walking in the maze of Wizardry V (RUNNER 63): the view, moves, kicking
 * doors, the camp, and stairs and other ways between levels
 */
class BlockMazeView : public Town::TownView {
private:
	enum State {
		kWalking,
		kArrow,      ///< the arrow of a move over the view left, for a moment
		kSaid,       ///< a box with a message for a moment, then on
		kPassage,    ///< stairs and the like: take them, yes or no
		kInspectMenu,   ///< I)NSPECT: what to look for
		kSecretMenu,    ///< I)NSPECT S)ECRET DOORS: search, CALIFIC or leave
		kPickMenu,      ///< P)ICK: pick, DESTO or leave
		kWho,           ///< who picks or casts
		kText,          ///< a special's text, a window at a time
		kSearching,     ///< the dots of a search or of picking, one a frame
		kInspect,       ///< who was found: G)ET or leave
		kInspectWho,    ///< who to get
		kQuit,          ///< Q)UIT, yes or no
		kAsk,           ///< a special's question: _ask
		kChoice,        ///< SPECIAL 47: letters pressed in some order
		kDelay          ///< T)IME: the delay typed
	};

	/** What comes once the messages are said */
	enum After {
		kAfterNone,
		kAfterPassage,   ///< the passage _passage is taken
		kAfterUpkeep,    ///< the rest of a step
		kAfterLost,      ///< in rock: back to the castle without the party
		kAfterFight,     ///< the fight that was announced
		kAfterSpecial,   ///< the special square _special acts
		kAfterPit,       ///< a pit fallen in: is anyone left awake
		kAfterLeave,     ///< back to the maze, as after a special
		kAfterConveyor,  ///< the conveyor _special carries the party
		kAfterPool       ///< a dive done: the next one, unless all are out
	};

	/** What the dots are for */
	enum Search {
		kSearchBodies,
		kSearchDoor,
		kSearchItem,
		kSearchPick
	};

	/** What the one chosen does */
	/** A special's question */
	enum Ask {
		kAskAnswer,   ///< SPECIAL 42: the answer typed
		kAskPay,      ///< SPECIAL 40: pay the fee, yes or no
		kAskSearch,   ///< SPECIAL 40: search, yes or no
		kAskButton,   ///< SPECIAL 49: the level to go to
		kAskDepth     ///< SPECIAL 28: how deep to dive
	};

	/** What comes once a special's text is read */
	enum TextNext {
		kTextLeave,
		kTextRiddle,   ///< the riddle's question
		kTextFee,      ///< the fee or the search
		kTextChoice,   ///< the choice
		kTextPool,     ///< who wades into the pool
		kTextSay       ///< _textSaid in a box
	};

	enum Deed {
		kDeedPick,
		kDeedDesto,
		kDeedCalific,
		kDeedWade      ///< SPECIAL 28: who goes into the pool
	};

	enum {
		kArrowFrames = 3    ///< how long the arrow shows, unless a key comes first
	};

	class EngineDice : public Dice {
	public:
		uint roll(uint count) override;
	};

	State _state = kWalking;
	BlockMaze _level;
	BlockAreas _areas;
	int _loadedLevel = -1;
	bool _campFirst = false;     ///< camp opens as soon as the party is in
	bool _focusCheck = false;    ///< back from camp or a fight: a fight may come at once
	bool _alarm = false;         ///< global 45: a chest's SIRENS bring a fight at once
	bool _kicked = false;        ///< the last command kicked a door in
	bool _pushBack = false;      ///< global 37: a step back once the special is done
	bool _commandTaken = false;  ///< a command was typed: the stalkers move once it is done
	bool _stepped = false;       ///< the command was a step
	uint _scanNext = 0;          ///< the place in the square's list after the conveyor
	int _scanAfter = -1;         ///< resume(): the square the specials go on after
	Common::Array<BlockStalker> _stalkers;
	int _fightMonster = -1;
	int _fightKind = 0;
	BlockMazeState _arrowFrom;   ///< where the party was, shown under the arrow
	uint16 _arrow = 0;
	bool _arrowStep = false;     ///< a step, whose square acts once the arrow is gone
	Common::Array<Common::String> _said;   ///< messages still to show, the first on screen
	After _after = kAfterNone;
	uint _passage = 0;           ///< the special square of the passage
	Common::String _passageLines[2];
	Common::Array<uint> _found;   ///< roster numbers of those found, kNobody once got
	uint _dots = 0;               ///< squares searched
	uint _dotsShown = 0;
	Search _search = kSearchBodies;
	Deed _deed = kDeedPick;
	uint _doer = 0;               ///< the member who picks
	bool _canOpen = false;        ///< REWARDS 29: the lock ahead can be opened
	int _lockSquare = -1;
	uint _special = 0;            ///< the square of kAfterSpecial
	Common::Array<BlockText::Screen> _text;
	uint _textScreen = 0;
	int _textRows = 1;
	int _pictureId = 0;           ///< SPECIAL 12: shown until & or the square is left
	TileImage _picture;
	Common::String _typed;
	Ask _ask = kAskAnswer;
	TextNext _textNext = kTextLeave;
	Common::String _textSaid;
	uint _feeText = 0;            ///< the message after a, 0 for none
	int64 _fee = 0;
	Common::Array<Common::String> _choiceLines;
	Common::Array<Common::String> _options;
	Common::String _sequence;     ///< the letters in the right order
	uint32 _chosen = 0;           ///< a bit for each option pressed
	uint _chosenCount = 0;
	bool _choiceWrong = false;

	void loadLevel();
	void say(const Common::String &text, After after = kAfterNone);
	void saidDone();
	/** RUNNER 87: forward, or through a door with K)ICK */
	void forward(bool kick);
	/** RUNNER 88 */
	void turn(int by, uint16 arrow);
	void showArrow(const BlockMazeState &from, uint16 glyph, bool step);
	void arrowDone();
	/** RUNNER 63 after a step: the square, then upkeep */
	void afterStep();
	/** The rest of a step: the specials from @p first, a passage, upkeep */
	void stepOn(uint first);
	/** RUNNER 56 */
	void upkeep();
	/**
	 * RUNNER 64, 68: a passage on the square
	 * @returns true if it acts
	 */
	bool passage();
	/** RUNNER 67: to the place of square @p index, perhaps on another level */
	void takePassage(uint index);
	void backToTown();
	/** RUNNER 63: once a command is done, a fight may come */
	void commandDone();
	/** RUNNER 58 and 51 */
	void encounter();
	/** RUNNER 51: a fight with @p monster announced */
	void fight(int monster);
	/**
	 * RUNNER 64 for the squares of kinds 7 and 8 where the party is
	 * @returns true if one acts as a special, which ends the step
	 */
	bool squareSpecials(uint first = 0);
	/** RUNNER 65 once its text is read; then the squares from the next one, or afresh */
	void conveyorDone();
	/**
	 * SPECIAL 1 for the kinds done: 6 (SPECIAL 41), 7 (SPECIAL 39), 8, 9
	 * (SPECIAL 43) and 15 b = 1 (SPECIAL 44)
	 * @returns false if nothing is shown
	 */
	bool runSpecial(uint index);
	/** SPECIAL 24: the party wiped out, or on */
	void pitDone();
	/** SPECIAL 9: a text from message @p first */
	void showText(uint first, bool wait = true);
	void nextTextScreen();
	/** SPECIAL 12, 7: the picture of the text screen shown */
	void textPicture();
	/** SPECIAL 40, 42: the question, once the text is read */
	void startAsk();
	/** SPECIAL 42, 22: the answer judged */
	void answer();
	/** SPECIAL 40: paid, or searched */
	void feeDone();
	void askKey(uint16 ascii);
	/** SPECIAL 49: to level @p level, where the party stands */
	void ride(int level);
	/** SPECIAL 28, 20: who wades in */
	void startWade();
	/** SPECIAL 28: _doer dives to @p depth */
	void dive(uint depth);
	/** SPECIAL 45, 48: the choice set out */
	void startChoice();
	/** SPECIAL 47 */
	void choiceKey(uint16 ascii);
	/** SPECIAL 22, 23: flag c bits 9-13 set and 4-8 cleared, or the other way when wrong */
	void choiceDone(bool wrong);
	/** REWARDS 2: the choice of the I)NSPECT menu */
	void inspect(int result);
	/** REWARDS 23: S)EARCH or C)ALIFIC */
	void secretDoor(int result);
	/** REWARDS 29: P)ICK, the lock ahead */
	void pickLock();
	/** REWARDS 29: P)ICK or D)ESTO */
	void pickChoice(int result);
	/** REWARDS 28, 32, 33: the member chosen */
	void doerChosen(uint member);
	/** REWARDS 20, 27, 32: what the dots found */
	void searchDone();
	/** The level kept as it now is (REWARDS 11, 12) */
	void keepLevel();
	/** Leaves the menus and lets the maze go on */
	void leave();
	/** RUNNER 89: T)IME, the delay of the lines of a fight */
	void setDelay(uint16 ascii);

	void chooseInspectWho(uint16 ascii);
	void chooseCommand(uint16 ascii);

protected:
	void drawBackground(Screens &screens) override;
	void drawTown(Screens &screens) override;
	void choose(int result, uint16 ascii) override;
	void timeout() override;

public:
	BlockMazeView() : TownView("BlockMaze") {}

	/** SHOPS 36: the party goes in, into camp at the stairs of level 1 */
	static void enter();

	/**
	 * Back into the maze where the party now is, not by way of the camp
	 * @param scanAfter  CAMP 37: the squares after this one act (RUNNER 1
	 *                   as after a special), or -1
	 */
	static void resume(int scanAfter = -1);

	/** The party waits for a command, with nothing else on screen */
	bool waitsForCommand() const { return _state == kWalking; }

	/** REWARDS 50: SIRENS; RUNNER 1 sees global 45 and a fight comes (RUNNER 58) */
	static void alarm();

	/** The view, the commands and the party, under a meeting */
	void drawMaze(Screens &screens);

	bool msgFocus(const FocusMessage &msg) override;
};

} // End of namespace InMaze
} // End of namespace Wizardry

#endif
