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
#include "goldbox/secret/ecl/secret_gbvm.h"
#include "goldbox/classic/ecl/character_cells.h"
#include "goldbox/data/daxfilemanager.h"
#include "goldbox/ecl/ecl_memory.h"
#include "goldbox/ecl/opcode_handlers.h"
#include "goldbox/secret/data/secret_character.h"
#include "goldbox/vm_interface.h"

namespace Goldbox {
namespace Secret {

using namespace Data;

namespace {

bool g_characterNotFound = false;

SecretCharacter *selectedCharacter() {
	return dynamic_cast<SecretCharacter *>(VmInterface::getSelectedCharacter());
}

/** A class's level, with the levels given up once they count again. */
uint16 classLevel(const SecretCharacter &pc, ClassADnD cls) {
	return pc.levels.levels[cls]
		+ (pc.earlierClassActive() ? pc.oldClassLevels[cls] : 0);
}

uint16 statusCell(uint8 status) {
	switch (status) {
	case S_OKAY:
		return 1;
	case S_RUNNING:
		return 6;
	case S_UNCONSCIOUS:
		return 5;
	case S_DYING:
		return 4;
	case S_DEAD:
		return 3;
	case S_STONED:
		return 7;
	case S_GONE:
		return 2;
	default:
		return 0;
	}
}

} // namespace

void setCharacterNotFound(bool notFound) {
	g_characterNotFound = notFound;
}

bool readSpecialCell(const ECL::AddressSpace &memory, uint16 offset, uint16 &value) {
	switch (offset) {
	case 0x2B1:
	case 0x2B4:
		value = Classic::selectedCharacterIndex();
		return true;
	case 0x312:
		value = VmInterface::getDaxManager().getGameArea();
		return true;
	case 0x33E:
		value = memory.read8(ECL::getOpcodeLayout().vmGlobalField(
			kVmGlobalFieldPartyCount).vmAddr);
		return true;
	default:
		break;
	}

	const SecretCharacter *pc = selectedCharacter();
	if (!pc)
		return false;

	if (offset >= 0xA5 && offset <= 0xAC) {
		value = Classic::thiefSkillCell(*pc, offset - 0xA5);
		return true;
	}

	switch (offset) {
	case 0x15:
		value = pc->abilities.intelligence.current;
		return true;
	case 0x18:
		value = pc->abilities.constitution.current;
		return true;
	case 0x19:
		value = pc->abilities.charisma.current;
		return true;
	case 0x72:
		value = SecretCharacter::raceToRecord(pc->race);
		return true;
	case 0x73:
		value = pc->classType;
		return true;
	case 0x76:
		value = pc->hitPoints.max;
		return true;
	case 0x9B:
		value = pc->savingThrows.vsPetrification;
		return true;
	case 0xA0:
		value = pc->highestLevel;
		return true;
	case 0xC5:
		value = pc->valuableItems.values[VAL_GEMS];
		return true;
	case 0xC9:
		value = classLevel(*pc, C_MAGICUSER);
		return true;
	case 0xCA:
		value = classLevel(*pc, C_CLERIC);
		return true;
	case 0xCB:
		value = classLevel(*pc, C_THIEF);
		return true;
	case 0xCC:
		value = classLevel(*pc, C_FIGHTER);
		return true;
	case 0xCF:
		value = classLevel(*pc, C_PALADIN);
		return true;
	case 0xD0:
		value = classLevel(*pc, C_RANGER);
		return true;
	case 0xD6:
		value = static_cast<uint16>(pc->gender);
		return true;
	case 0xD8:
		value = pc->alignment;
		return true;
	case 0xF7:
		value = static_cast<uint16>(pc->xpForDefeating);
		return true;
	case 0xF9:
		value = pc->hitPointsRolled;
		return true;
	case 0x100:
		value = g_characterNotFound ? 0 : statusCell(pc->healthStatus);
		return true;
	case 0x10C:
		if (pc->combatSide == CS_ENEMY)
			value = 0x81;
		else
			value = pc->ai_control ? 0x80 : 0;
		return true;
	case 0x119:
		value = pc->hitPoints.current;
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

bool writeSpecialCell(uint16 offset, uint16 value) {
	if (offset == 0x312) {
		// DaxIo.PushState: areas 1-6 share files 1-3 two by two.
		VmInterface::getDaxManager().setGameArea(static_cast<uint8>((value + 1) / 2));
		return true;
	}

	SecretCharacter *pc = selectedCharacter();
	if (!pc)
		return false;

	if (offset >= 0x1B && offset <= 0x65) {
		const uint slot = offset - 0x1B;
		if (slot < pc->spells.memorizedSpells.size())
			pc->spells.memorizedSpells[slot] = static_cast<uint8>(value);
		return true;
	}

	switch (offset) {
	case 0xC5:
		pc->valuableItems.values[VAL_GEMS] = value;
		return true;
	case 0xF7:
		pc->xpForDefeating = value;
		return true;
	case 0xF9:
		pc->hitPointsRolled = static_cast<uint8>(value);
		return true;
	case 0x100:
		if (value == 1) {
			pc->healthStatus = S_OKAY;
			pc->enabled = true;
		}
		return true;
	case 0x119:
		pc->hitPoints.current = static_cast<uint8>(value);
		return true;
	default:
		return false;
	}
}

} // namespace Secret
} // namespace Goldbox
