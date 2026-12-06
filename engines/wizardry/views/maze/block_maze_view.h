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

#include "wizardry/game/block_walk.h"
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
		kPassage     ///< stairs and the like: take them, yes or no
	};

	/** What comes once the messages are said */
	enum After {
		kAfterNone,
		kAfterPassage,   ///< the passage _passage is taken
		kAfterUpkeep,    ///< the rest of a step
		kAfterLost,      ///< in rock: back to the castle without the party
		kAfterFight      ///< the fight that was announced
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
	bool _kicked = false;        ///< the last command kicked a door in
	int _fightMonster = -1;
	int _fightKind = 0;
	BlockMazeState _arrowFrom;   ///< where the party was, shown under the arrow
	uint16 _arrow = 0;
	bool _arrowStep = false;     ///< a step, whose square acts once the arrow is gone
	Common::Array<Common::String> _said;   ///< messages still to show, the first on screen
	After _after = kAfterNone;
	uint _passage = 0;           ///< the special square of the passage
	Common::String _passageLines[2];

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

protected:
	void drawBackground(TownScreens &screens) override;
	void drawTown(TownScreens &screens) override;
	void choose(int result, uint16 ascii) override;
	void timeout() override;

public:
	BlockMazeView() : TownView("BlockMaze") {}

	/** SHOPS 36: the party goes in, into camp at the stairs of level 1 */
	static void enter();

	bool msgFocus(const FocusMessage &msg) override;
};

} // End of namespace InMaze
} // End of namespace Wizardry

#endif
