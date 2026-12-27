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

#ifndef WIZARDRY_GAME_TREASURE_H
#define WIZARDRY_GAME_TREASURE_H

#include "wizardry/game/items.h"
#include "wizardry/game/maze.h"
#include "wizardry/data/message_data.h"

namespace Wizardry {

struct ScenarioData;

/** Record type 3 of the scenario file: up to nine entries (six in Wizardry V) */
struct Reward {
	enum {
		kMaxEntries = 9
	};

	struct Entry {
		int16 chance;     ///< percent
		int16 isItem;
		int16 values[7];  ///< gold: dice, factor, dice. Item: first, step, most steps, range, chance of a step.
	};

	bool hasChest = false;
	uint16 traps = 0;     ///< a bit for each kind of trap the chest may have
	int16 count = 0;
	Entry entries[kMaxEntries] = {};
};

class RewardList {
private:
	Common::Array<Reward> _rewards;

public:
	/** @returns false if the reward records are of no layout known */
	bool load(const ScenarioData &scenario);

	uint size() const { return _rewards.size(); }
	const Reward &operator[](uint index) const { return _rewards[index]; }
};

class Chest {
public:
	enum Trap {
		kNoTrap, kPoisonNeedle, kGasBomb, kMechanical, kTeleporter,
		kMageBlaster, kPriestBlaster, kAlarm
	};

	/** The three traps that count as one kind */
	enum Variant {
		kCrossbowBolt, kExplodingBox, kStunner
	};

	enum DisarmResult {
		kDisarmed,
		kTryAgain,   ///< "you could not disarm it"
		kSetOff
	};

private:
	int _trap = kNoTrap;
	int _variant = 0;
	bool _inspected[Party::kMaxMembers];
	bool _alarm = false;

	void damage(Character &c, int amount, const MessageData &messages, Common::Array<Common::String> &lines);
	void classCurse(Party &party, int classType);

public:
	Chest();

	void pickTrap(const Reward &reward, int mazeLevel);

	int trap() const { return _trap; }

	static uint trapNameMessage(int trap, int variant);
	uint trapNameMessage() const { return trapNameMessage(_trap, _variant); }

	/** After it was set off: true if the alarm rang, which brings a fight and no treasure */
	bool alarmRang() const { return _alarm; }

	/** Returns true if the trap went off */
	bool open(Party &party, uint member, MazeState &maze, const MessageData &messages,
		Common::Array<Common::String> &lines);

	/** A clumsy look may set the trap off; 0 if this member has looked already */
	uint inspect(Party &party, uint member, MazeState &maze, const MessageData &messages,
		bool &sprung, Common::Array<Common::String> &lines);

	/** Right 19 times in 20; 0 if the member cannot cast it */
	uint calfo(Character &c);

	/** The wrong name sets it off */
	DisarmResult disarm(Party &party, uint member, const Common::String &name, MazeState &maze,
		const MessageData &messages, Common::Array<Common::String> &lines);

	void spring(Party &party, uint member, MazeState &maze, const MessageData &messages,
		Common::Array<Common::String> &lines);
};

class Treasure {
public:
	/** @p goldFactor is 2 for a fight in a room already cleared */
	static int64 collect(Party &party, const Reward &reward, const ItemList &items, int goldFactor,
		MazeState &maze, const MessageData &messages, Common::Array<Common::String> &lines);
};

} // End of namespace Wizardry

#endif
