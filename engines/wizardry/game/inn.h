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

#ifndef WIZARDRY_GAME_INN_H
#define WIZARDRY_GAME_INN_H

#include "common/array.h"
#include "wizardry/game/character.h"
#include "wizardry/data/message_data.h"

namespace Wizardry {

struct ScenarioData;

/** Rules of the Adventurer's Inn of Wizardry I */
class Inn {
public:
	enum {
		kRoomCount = 5
	};

	struct Room {
		int16 heal;   ///< hit points a week
		int16 cost;   ///< gold a week; the stables are free and heal nothing
	};

	static const Room kRooms[kRoomCount];

private:
	const ScenarioData &_scenario;
	const MessageData &_messages;
	bool _wizardry5;

	int rollHitDie(const Character &c);
	void learnSpells(Character &c, Common::Array<Common::String> &lines);
	bool learnSpellLevel(Character &c, uint first, uint last, int attribute);
	bool changeAttributes(Character &c, Common::Array<Common::String> &lines);
	/** Wizardry V (CASTLE 70): a fall needs more luck, a rise is rarer */
	bool changeAttributesWizardry5(Character &c, Common::Array<Common::String> &lines);
	void setSlots(Character &c) const;
	void gainLevel(Character &c, Common::Array<Common::String> &lines);

public:
	/** @param wizardry5  Wizardry V's rules (CASTLE 55-74) */
	Inn(const ScenarioData &scenario, const MessageData &messages, bool wizardry5 = false) :
		_scenario(scenario), _messages(messages), _wizardry5(wizardry5) {}

	static bool canRest(const Character &c, const Room &room);

	/** One week; returns true on a birthday */
	static bool restOneWeek(Character &c, const Room &room, bool ages = true);

	int64 experienceForLevel(int classType, int level) const {
		return experienceForLevel(_scenario, classType, level);
	}
	static int64 experienceForLevel(const ScenarioData &scenario, int classType, int level);

	static bool canGainLevel(const ScenarioData &scenario, const Character &c);

	int64 experienceForNextLevel(const Character &c) const {
		return experienceForLevel(c.classType, c.level + 1);
	}

	/** One new level at most, or word of how much is missing */
	void checkLevel(Character &c, bool birthday, Common::Array<Common::String> &lines);

	static void setSpellSlots(Character &c);
	/** Wizardry V (CASTLE 58): the same, with its own spell levels */
	static void setSpellSlotsWizardry5(Character &c);
};

extern Common::String substCaret(const Common::String &message, const Common::String &text);

} // End of namespace Wizardry

#endif
