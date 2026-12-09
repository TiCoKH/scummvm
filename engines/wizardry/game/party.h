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

#ifndef WIZARDRY_GAME_PARTY_H
#define WIZARDRY_GAME_PARTY_H

#include "common/array.h"
#include "common/serializer.h"
#include "wizardry/game/character.h"
#include "wizardry/game/museum.h"

namespace Wizardry {

struct ScenarioData;

/** Wizardry V: the file of the characters, beside the scenario */
const char *const kPlayerFileWizardry5 = "PLAYER.DATA";

/** In a fight, over the status of those who have no order yet */
const char *const kNoOrderYet = "??????";

struct SummonedGroup {
	int16 monster = 0;
	int16 count = 0;   ///< none: the group is gone
	Common::String name;
};

/** The roster of at most 20 characters, and the party of up to six in marching order */
class Party {
public:
	enum {
		kMaxMembers = 6,
		kMaxListed = 20
	};

private:
	Common::Array<Character> _roster;
	Common::Array<uint> _members;   ///< roster numbers
	Common::Array<SummonedGroup> _summoned;
	Museum _museum;

public:
	bool loadRoster(const ScenarioData &scenario);

	void setRoster(const Common::Array<Character> &roster);

	/** The characters are kept as records of the scenario file */
	bool synchronize(Common::Serializer &s, bool wizardry5 = false);

	uint rosterSize() const { return _roster.size(); }
	Character &rosterEntry(uint index) { return _roster[index]; }
	const Character &rosterEntry(uint index) const { return _roster[index]; }

	/** Wizardry IV: Werdna's monsters, three groups once summoned */
	const Common::Array<SummonedGroup> &summoned() const { return _summoned; }
	void setSummoned(const Common::Array<SummonedGroup> &groups) { _summoned = groups; }

	/** Llylgamyn Saga: what the museum shows; kept apart from the roster when saved */
	Museum &museum() { return _museum; }
	const Museum &museum() const { return _museum; }

	uint size() const { return _members.size(); }
	bool isFull() const { return _members.size() >= kMaxMembers; }
	Character &member(uint index) { return _roster[_members[index]]; }
	const Character &member(uint index) const { return _roster[_members[index]]; }

	/** Neutral unless a member is good or evil; the last such member decides */
	int alignment() const;

	/** The dead may join, to be carried to the temple */
	bool isAvailable(uint rosterIndex) const;

	/** @p legaciesOnly: those who passed the Rite of Passage, in Wizardry III */
	Common::Array<uint> available(bool legaciesOnly = false) const;

	bool alignmentClashes(uint rosterIndex) const;

	void add(uint rosterIndex);
	void remove(uint memberIndex);

	/** The last member gets the remainder */
	void divvyGold();

	void poolGold(uint memberIndex);

	void disband();

	Common::Array<uint> namedCharacters() const;

	/** False if another character not lost has the name */
	bool rename(uint rosterIndex, const Common::String &name);

	/** @p order gives the old place for each new one */
	void reorder(const Common::Array<uint> &order);

	int freeSlot() const;

	bool nameInUse(const Common::String &name) const;

	static bool canMove(const Character &c);

	enum ReceiveAnswer {
		kReceived,
		kReceiveNameInUse,
		kReceiveRosterFull
	};

	/** Items stay behind when it comes from another scenario, as in the original */
	ReceiveAnswer receive(const Character &c, bool otherScenario);

	int memberIndexOf(uint rosterIndex) const;

	void deleteCharacter(uint rosterIndex);

	enum TradeAnswer {
		kTradeDone,
		kTradeBadAmount,   ///< not a number of at most twelve digits
		kTradeTooMuch,     ///< more gold than the giver has
		kTradeFull,        ///< the receiver carries eight items
		kTradeCursed,
		kTradeEquipped
	};

	static TradeAnswer giveGold(Character &from, Character &to, const Common::String &amount);

	static TradeAnswer giveItem(Character &from, Character &to, uint item);

	static TradeAnswer dropItem(Character &c, uint item);
};

} // End of namespace Wizardry

#endif
