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

#ifndef WIZARDRY_VIEWS_MAZE_BLOCK_MEETING_VIEW_H
#define WIZARDRY_VIEWS_MAZE_BLOCK_MEETING_VIEW_H

#include "common/ptr.h"
#include "wizardry/game/block_meeting.h"
#include "wizardry/resources/tile_image.h"
#include "wizardry/views/town/town_view.h"

namespace Wizardry {
namespace InMaze {

/**
 * Wizardry V: a person met in the maze (ROLLER 1), over the maze view:
 * who it is, the party's options and what is said
 */
class BlockMeetingView : public Town::TownView {
private:
	enum State {
		kApproach,   ///< SOMEONE APPROACHES, for a moment
		kShow,       ///< a line or two for a moment
		kWait,       ///< lines until RETURN
		kOptions,    ///< PARTY OPTIONS
		kWho,        ///< who of the party does it
		kTalk,       ///< a line typed for T)ALK
		kKey,        ///< G)OLD or I)TEM, B)UYING or S)ELLING, Y or N
		kGold,       ///< the gold typed
		kPick        ///< which of a list
	};

	enum {
		/** WIZARDRY 16: 20 timer ticks of the PC */
		kTickFrames = FRAME_RATE * 20 / 18,
		kGoldDigits = 12
	};

	class EngineDice : public Dice {
	public:
		uint roll(uint count) override;
	};

	EngineDice _dice;
	Common::ScopedPtr<BlockMeeting> _meeting;
	TileImage _picture;
	State _state = kApproach;
	BlockMeeting::Output _shown;
	uint _pausesLeft = 0;
	int _option = 0;
	Common::String _typed;

	/** What comes next, until the options are asked again or it is over */
	void run();
	void finish();
	/** The window of what is said with @p typed in row @p row */
	void drawTyped(TownScreens &screens, uint row);

protected:
	void drawBackground(TownScreens &screens) override;
	void drawTown(TownScreens &screens) override;
	void choose(int result, uint16 ascii) override;
	void timeout() override;

public:
	BlockMeetingView() : TownView("BlockMeeting") {}

	/**
	 * RUNNER 51: the person of record @p person is met
	 * @returns false if there is no such person
	 */
	static bool start(uint person);
};

} // End of namespace InMaze
} // End of namespace Wizardry

#endif
