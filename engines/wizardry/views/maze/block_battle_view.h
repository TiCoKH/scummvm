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

#ifndef WIZARDRY_VIEWS_MAZE_BLOCK_BATTLE_VIEW_H
#define WIZARDRY_VIEWS_MAZE_BLOCK_BATTLE_VIEW_H

#include "wizardry/game/block_battle.h"
#include "wizardry/views/town/town_view.h"

namespace Wizardry {
namespace InMaze {

/**
 * A fight of Wizardry V (COMBAT 1): orders member by member, then the
 * round told line by line
 */
class BlockBattleView : public Town::TownView {
private:
	enum State {
		kFriendly,     ///< friendly monsters: fight or leave
		kAnnounce,     ///< who surprised whom, for a moment
		kOptions,      ///< a member's choices
		kWhichGroup,   ///< which group to fight or ambush
		kConfirm,      ///< fight, or take the orders back
		kTelling,      ///< the round, a line at a time
		kOver          ///< what was won, or the party's end, until RETURN
	};

	class EngineDice : public Dice {
	public:
		uint roll(uint count) override;
	};

	EngineDice _dice;
	BlockBattle *_battle = nullptr;
	TileImage _picture;
	State _state = kAnnounce;
	uint _member = 0;
	bool _ambush = false;
	int _reachable = 1;
	Common::String _options;
	Common::Array<Common::String> _lines;
	uint _line = 0;
	Common::Array<Common::String> _ending;
	bool _wiped = false;   ///< nobody is left standing
	uint _page = 0;        ///< of the lines of the ending, a window full at a time

	void nextRound();
	void askMember(uint member);
	void fightOrder(bool ambush);
	void playRound();
	void tellRound();
	uint lineFrames() const;
	void finish();
	/** REWARDS 86: back to the square the party came from */
	void ranAway();
	void victory();

protected:
	void drawBackground(TownScreens &screens) override;
	void drawTown(TownScreens &screens) override;
	void choose(int result, uint16 ascii) override;
	void timeout() override;

public:
	BlockBattleView() : TownView("BlockBattle") {}
	~BlockBattleView() override;

	/** RUNNER 51: a fight over the maze view */
	static void start(int monsterId, int roomKind);
};

} // End of namespace InMaze
} // End of namespace Wizardry

#endif
