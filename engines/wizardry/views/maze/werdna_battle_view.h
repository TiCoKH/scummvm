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


#ifndef WIZARDRY_VIEWS_MAZE_WERDNA_BATTLE_VIEW_H
#define WIZARDRY_VIEWS_MAZE_WERDNA_BATTLE_VIEW_H

#include "wizardry/game/werdna_battle.h"
#include "wizardry/views/town/town_view.h"

namespace Wizardry {
namespace InMaze {

/**
 * A fight of Wizardry IV: Werdna gives his order, then the round is told
 * line by line.
 */
class WerdnaBattleView : public Town::TownView {
private:
	enum State {
		kAnnounceParty,   ///< who the adventurers are, for a moment
		kAnnounce,        ///< who surprised whom, for a moment
		kOptions,         ///< Werdna's choices
		kWhichEnemy,      ///< which adventurer to fight
		kConfirm,         ///< fight, or take the order back
		kTelling,         ///< the round, a line at a time
		kOver             ///< how it ended, until RETURN
	};

	class EngineDice : public Dice {
	public:
		uint roll(uint count) override;
	};

	EngineDice _dice;
	WerdnaBattle *_battle = nullptr;
	TileImage _picture;
	State _state = kAnnounce;
	Common::Array<Common::String> _partyLines;
	Common::String _options;
	Common::Array<Common::String> _lines;
	uint _line = 0;
	Common::Array<Common::String> _ending;

	/** The picture of the adventurer in front */
	void loadPicture();
	void announce();
	void nextRound();
	void askWerdna();
	void confirm();
	void playRound();
	/** How long a line of the fight stays: the delay set with T in the maze */
	uint lineFrames() const;
	void finish();

protected:
	void drawBackground(TownScreens &screens) override;
	void drawTown(TownScreens &screens) override;
	void choose(int result, uint16 ascii) override;
	void timeout() override;

public:
	WerdnaBattleView() : TownView("WerdnaBattle") {}
	~WerdnaBattleView() override;

	/**
	 * Starts a fight against a party of adventurers over the current view
	 * @param firstAdventurer  The character record of the first of them
	 * @returns false if there is nobody to fight
	 */
	static bool start(int firstAdventurer);
};

} // End of namespace InMaze
} // End of namespace Wizardry

#endif
