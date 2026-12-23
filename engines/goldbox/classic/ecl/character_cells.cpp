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
#include "goldbox/classic/ecl/character_cells.h"
#include "common/list.h"
#include "common/util.h"
#include "goldbox/data/adnd_character.h"
#include "goldbox/vm_interface.h"

namespace Goldbox {
namespace Classic {

uint16 selectedCharacterIndex() {
	const Common::List<Data::PlayerCharacter *> *party = VmInterface::getParty();
	const Data::PlayerCharacter *selected = VmInterface::getSelectedCharacter();
	uint16 idx = 0;
	if (party) {
		for (const Data::PlayerCharacter *pc : *party) {
			if (pc == selected)
				break;
			++idx;
		}
	}
	return idx;
}

uint16 loyaltyBase(uint8 charisma) {
	if (charisma < 3 || charisma > 25)
		return 0;
	if (charisma >= 18)
		return 60;
	if (charisma >= 8 && charisma <= 12)
		return 25;
	static const uint8 kBase[] = {
		0, 5, 10, 15, 20,     // 3-7
		0, 0, 0, 0, 0,        // 8-12 (above)
		30, 35, 40, 50, 55    // 13-17
	};
	return kBase[charisma - 3];
}

uint16 thiefSkillCell(const Data::ADnDCharacter &character, uint index) {
	static const Data::ThiefSkill kSkills[] = {
		Data::SK_PICK_POCKETS, Data::SK_OPEN_LOCKS,
		Data::SK_FIND_REMOVE_TRAPS, Data::SK_MOVE_SILENTLY,
		Data::SK_HIDE_IN_SHADOWS, Data::SK_HEAR_NOISE,
		Data::SK_CLIMB_WALLS, Data::SK_READ_LANGUAGES
	};
	return index < ARRAYSIZE(kSkills) ? character.thiefSkills.get(kSkills[index]) : 0;
}

} // namespace Classic
} // namespace Goldbox
