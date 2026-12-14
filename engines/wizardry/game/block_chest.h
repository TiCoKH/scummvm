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


#ifndef WIZARDRY_GAME_BLOCK_CHEST_H
#define WIZARDRY_GAME_BLOCK_CHEST_H

#include "common/array.h"
#include "common/str.h"
#include "wizardry/game/party.h"
#include "wizardry/game/random.h"
#include "wizardry/data/message_data.h"

namespace Wizardry {

struct BlockMazeState;

/**
 * Wizardry V: the chest after a fight (REWARDS 44 to 68), with its
 * sixteen traps (messages 850 to 865, 0 for none)
 */
class BlockChest {
public:
	enum Deed {
		kOpen, kInspect, kCalfo, kDisarm, kLeaveAlone
	};

	enum Result {
		kAgain,      ///< back to the chest's options
		kTreasure,   ///< open: the treasure is handed out
		kNoTreasure  ///< SIRENS, or the party is down
	};

	enum Trap {
		kTrapless, kJaxSling, kVaporCoil, kRainbowRay, kDaemonEye, kSirens,
		kPsionics, kMagnetics, kLapisSpine, kTeleporter, kAstralCube,
		kPowderKeg, kFigbyFist, kDragonsAsp, kElectricBolt, kMagicDrain,
		kTrapCount
	};

	BlockChest(Party &party, const MessageData &messages, Dice &dice);

	/** REWARDS 46: the trap, from the reward's word 1 */
	void begin(uint16 traps, BlockMazeState &maze);

	int trap() const { return _trap; }
	/** The name the last inspection or CALFO gave, right or wrong; empty if it gave none */
	const Common::String &lastTold() const { return _told; }
	Common::String trapName(int trap) const;

	/** Only a member in good health deals with the chest */
	bool mayAct(uint member) const;

	/** REWARDS 68 */
	Result open(uint member, Common::Array<Common::String> &lines);
	/** REWARDS 64: once for each member */
	Result inspect(uint member, Common::Array<Common::String> &lines);
	/** REWARDS 65: needs CALFO and a spell of level 2 left */
	Result calfo(uint member, Common::Array<Common::String> &lines);
	/** REWARDS 66, 67: the trap's name must be typed as it is */
	Result disarm(uint member, const Common::String &typed, Common::Array<Common::String> &lines);

	/** SIRENS: a fight comes at once (global 45) */
	bool alarm() const { return _alarm; }
	/** TELEPORTER: where in which block the party ends up */
	bool teleported(uint &block, int &x, int &y) const;

private:
	Party &_party;
	const MessageData &_messages;
	Dice &_dice;
	BlockMazeState *_maze = nullptr;
	int _trap = kTrapless;
	bool _inspected[Party::kMaxMembers];
	bool _alarm = false;
	bool _teleport = false;
	uint _block = 0;
	int _x = 0, _y = 0;
	bool _ashes = false;   ///< ELECTRIC BOLT burns to ashes
	Common::String _told;

	/** REWARDS 62 and 63: the trap's name, or one at random */
	void tellName(bool right, Common::Array<Common::String> &lines);
	/** REWARDS 50 */
	Result setOff(uint member, Common::Array<Common::String> &lines);
	/** REWARDS 57: the saving throw failed */
	bool affected(uint member, uint save);
	/** REWARDS 54: one of those not dead, -1 for nobody */
	int anyoneAlive();
	bool down() const;
	/** REWARDS 51 */
	void say(uint member, uint message, Common::Array<Common::String> &lines);
	/** REWARDS 53: dead, or ashes */
	void kill(uint member, uint message, Common::Array<Common::String> &lines);
	/** REWARDS 55 */
	void damage(uint member, int count, int sides, Common::Array<Common::String> &lines);
	/** REWARDS 56 and 52: "^ IS &" */
	void afflict(uint member, uint word, int status, Common::Array<Common::String> &lines);
	void poison(uint member, Common::Array<Common::String> &lines);
	void rainbowRay(Common::Array<Common::String> &lines);
	/** REWARDS 59 */
	void psionics(uint member, Common::Array<Common::String> &lines);
	/** REWARDS 60 */
	void magnetics(uint member, Common::Array<Common::String> &lines);
	/** REWARDS 61: true if something was taken */
	bool astralDemon(uint member);
};

} // End of namespace Wizardry

#endif
