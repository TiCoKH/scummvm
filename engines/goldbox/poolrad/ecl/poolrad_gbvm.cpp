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

#include "goldbox/poolrad/ecl/poolrad_gbvm.h"
#include "goldbox/classic/ecl/character_cells.h"
#include "goldbox/data/adnd_character.h"
#include "goldbox/data/daxfilemanager.h"
#include "goldbox/vm_interface.h"

namespace Goldbox {
namespace Poolrad {

bool readSpecialDatCell(uint16 offset, uint16 &value) {
	switch (offset) {
	case 0x2B1:
	case 0x2B4:
		value = Classic::selectedCharacterIndex();
		return true;
	case 0x312:
		value = VmInterface::getDaxManager().getGameArea();
		return true;
	default:
		break;
	}

	const ::Goldbox::Data::ADnDCharacter *pc = dynamic_cast<const ::Goldbox::Data::ADnDCharacter *>(
		VmInterface::getSelectedCharacter());
	if (!pc)
		return false;

	if (offset >= 0xA5 && offset <= 0xAC) {
		value = Classic::thiefSkillCell(*pc, offset - 0xA5);
		return true;
	}

	switch (offset) {
	case 0x18:
		value = pc->abilities.constitution.current;
		return true;
	case 0x9B:
		value = pc->savingThrows.vsPetrification;
		return true;
	case 0xA0:
		value = pc->highestLevel;
		return true;
	case 0xD8:
		// A ShortInt, sign-extended.
		value = static_cast<uint16>(static_cast<int16>(static_cast<int8>(pc->alignment)));
		return true;
	case 0xF7:
		value = static_cast<uint16>(pc->xpForDefeating);
		return true;
	case 0xF9:
		value = pc->bonusXpPerHp;
		return true;
	case 0x100:
		value = pc->enabled ? 1 : 0x80;
		return true;
	case 0x10C:
		if (pc->combatSide == ::Goldbox::Data::CS_ENEMY)
			value = 0x81;
		else
			value = pc->ai_control ? 0x80 : 0;
		return true;
	case 0x11B:
		value = pc->movement.current;
		return true;
	case 0x2CF:
		value = Classic::loyaltyBase(pc->abilities.charisma.current);
		return true;
	default:
		return false;
	}
}

void writeSpecialDatCell(uint16 offset, uint16 value) {
	if (offset == 0x312) {
		// DaxIo.PushState: the disk the numbered DAX files come from.
		VmInterface::getDaxManager().setGameArea(static_cast<uint8>(value));
		return;
	}

	::Goldbox::Data::ADnDCharacter *pc = dynamic_cast<::Goldbox::Data::ADnDCharacter *>(
		VmInterface::getSelectedCharacter());
	if (!pc)
		return;

	if (offset >= 0x20 && offset <= 0x70) {
		// A window into the record from memorizedSpells[1]; only the
		// memorized slots are kept.
		const uint slot = offset - 0x20;
		if (slot < pc->spells.memorizedSpells.size())
			pc->spells.memorizedSpells[slot] = static_cast<uint8>(value);
		return;
	}

	switch (offset) {
	case 0xF7:
		pc->xpForDefeating = value;
		break;
	case 0xF9:
		pc->bonusXpPerHp = static_cast<uint8>(value);
		break;
	default:
		break;
	}
}

} // namespace Poolrad
} // namespace Goldbox
