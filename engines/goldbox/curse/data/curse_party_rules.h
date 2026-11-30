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

#ifndef GOLDBOX_CURSE_DATA_CURSE_PARTY_RULES_H
#define GOLDBOX_CURSE_DATA_CURSE_PARTY_RULES_H

#include "common/list.h"
#include "common/str.h"

namespace Goldbox {

namespace Data {
class ADnDCharacter;
class PlayerCharacter;
}

namespace Curse {

const uint kMaxPlayerCharacters = 6;
const uint kMaxPartyMembers = 8;

enum JoinResult {
	kJoinAccepted,
	kJoinRefused,           ///< already in the party, or no room
	kJoinPaladinRefusesEvil,
	kJoinTooManyRangers,
	kJoinPaladinIntolerant  ///< an evil character and a paladin member
};

/**
 * What AddCharacterMenu learns of the party while one menu is open. Its
 * evil and paladin flags are not reset between picks.
 */
struct PartyJoinState {
	bool evilMember = false;
	bool paladinMember = false;
	Common::String paladinName;
	uint playerCount = 0; ///< non-NPC members after the last pick
};

/** Lawful, neutral and chaotic evil. */
bool isEvilAlignment(uint8 alignment);

/**
 * AddCharacterMenu's checks of pc joining party. The first character into
 * an empty party joins unchecked.
 */
JoinResult checkPartyJoin(const Common::List<Data::PlayerCharacter *> &party,
	const Data::ADnDCharacter &pc, PartyJoinState &state);

/** The menu's end: six player characters or eight members. */
bool isPartyComplete(const Common::List<Data::PlayerCharacter *> &party,
	const PartyJoinState &state);

} // namespace Curse
} // namespace Goldbox

#endif // GOLDBOX_CURSE_DATA_CURSE_PARTY_RULES_H
