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

#ifndef WIZARDRY_VIEWS_TOWN_UTILITIES_H
#define WIZARDRY_VIEWS_TOWN_UTILITIES_H

#include "wizardry/game/transfer.h"
#include "wizardry/views/town/town_view.h"

namespace Wizardry {
namespace Town {

/**
 * The Wizardry utilities, from the edge of town: changing a name, moving
 * characters to another scenario (through the transfer file), and
 * restarting a party left in the maze.
 * The party is sent home on the way here.
 */
class Utilities : public TownView {
private:
	enum State {
		kMenu,
		kRestart,      ///< choosing whom to restart with
		kRestartMark,  ///< Wizardry V: marking who comes along
		kRenameWho,    ///< choosing whose name to change
		kRenameTyping, ///< typing the new name
		kRenameSaid,   ///< what came of it, for a moment
		kMoveWarning,  ///< Wizardry V: those moved in begin at level 1
		kMoveMenu,     ///< send characters away, or receive those waiting
		kMoveSend,     ///< marking characters of this roster to send
		kMoveReceive,  ///< marking characters of the transfer file to take in
		kMoveSaid      ///< what came of each, one after the other
	};

	State _state = kMenu;
	TransferFile _transfer;
	bool _transferRead = true;      ///< false if the file is there but cannot be read
	bool _moved = false;            ///< characters came or went: worth an autosave
	Common::Array<uint> _movable;   ///< roster places, or places in the transfer file
	Common::Array<bool> _marked;
	Common::Array<Common::String> _moveSaid;
	Common::Array<uint> _out;
	uint _restartFirst = 0;           ///< Wizardry V: roster place of the first
	Common::Array<uint> _restartOrder;   ///< Wizardry V: 0, or the place in the party after the first
	Common::Array<uint> _named;   ///< the characters whose names can be changed
	uint _renamed = 0;            ///< roster place of the one chosen
	Common::String _typed, _said;

protected:
	void drawBackground(TownScreens &screens) override;
	void drawTown(TownScreens &screens) override;
	void choose(int result, uint16 ascii) override;
	void timeout() override;

private:
	/** GAMEUTIL 25, 29: Wizardry V's restart */
	void chooseRestart5(uint16 ascii);
	void startRestart5();
	void chooseMove(uint16 ascii);
	void startMarking(State state);
	void sendMarked();
	void receiveMarked();
	void sayMoved(const Common::String &name);
	void sayNotMoved(const Common::String &name, const Common::String &why);
	void nextMoveSaid();

public:
	Utilities() : TownView("Town.Utilities") {}

	bool msgFocus(const FocusMessage &msg) override;
};

} // End of namespace Town
} // End of namespace Wizardry

#endif
