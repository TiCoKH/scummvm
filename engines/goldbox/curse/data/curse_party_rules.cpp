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

#include "goldbox/curse/data/curse_party_rules.h"
#include "goldbox/curse/data/curse_character.h"
#include "goldbox/data/adnd_character.h"
#include "goldbox/data/player_character.h"

namespace Goldbox {
namespace Curse {

using namespace Goldbox::Data;

namespace {

uint8 randomIdOf(const PlayerCharacter *pc) {
	const CurseCharacter *curse = dynamic_cast<const CurseCharacter *>(pc);
	return curse ? curse->randomId : 0;
}

uint8 classLevel(const PlayerCharacter *pc, ClassADnD cls) {
	const ADnDCharacter *adnd = dynamic_cast<const ADnDCharacter *>(pc);
	return adnd ? adnd->levels[cls] : 0;
}

bool isNpcMember(const PlayerCharacter *pc) {
	return ((uint8)pc->npc & 0x80) != 0;
}

} // namespace

bool isEvilAlignment(uint8 alignment) {
	return (alignment + 1) % 3 == 0;
}

JoinResult checkPartyJoin(const Common::List<PlayerCharacter *> &party,
		const ADnDCharacter &pc, PartyJoinState &state) {
	state.playerCount = 0;
	if (party.empty())
		return kJoinAccepted;

	// The scan stops at a duplicate: same name and identity byte.
	const uint8 id = randomIdOf(&pc);
	uint rangers = 0;
	bool duplicate = false;
	for (const PlayerCharacter *member : party) {
		if (member->name == pc.name && randomIdOf(member) == id) {
			duplicate = true;
			break;
		}
		if (!isNpcMember(member))
			++state.playerCount;
		if (classLevel(member, C_RANGER) > 0)
			++rangers;
		if (isEvilAlignment(member->alignment))
			state.evilMember = true;
		if (classLevel(member, C_PALADIN) > 0) {
			state.paladinMember = true;
			state.paladinName = member->name;
		}
	}

	const bool paladin = pc.levels[C_PALADIN] > 0;
	const bool ranger = pc.levels[C_RANGER] > 0;
	const bool evil = isEvilAlignment(pc.alignment);
	const bool room = pc.isNpc() ? party.size() < kMaxPartyMembers
		: state.playerCount < kMaxPlayerCharacters;
	if (!duplicate && room && !(paladin && state.evilMember)
			&& !(ranger && rangers >= 3) && !(evil && state.paladinMember)) {
		if (!pc.isNpc())
			++state.playerCount;
		return kJoinAccepted;
	}

	if (paladin && state.evilMember)
		return kJoinPaladinRefusesEvil;
	if (ranger && rangers > 2)
		return kJoinTooManyRangers;
	if (evil && state.paladinMember)
		return kJoinPaladinIntolerant;
	return kJoinRefused;
}

bool isPartyComplete(const Common::List<PlayerCharacter *> &party,
		const PartyJoinState &state) {
	return state.playerCount >= kMaxPlayerCharacters
		|| party.size() >= kMaxPartyMembers;
}

} // namespace Curse
} // namespace Goldbox
