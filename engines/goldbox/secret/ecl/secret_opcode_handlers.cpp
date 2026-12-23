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
#include "goldbox/secret/ecl/secret_opcode_handlers.h"
#include "common/list.h"
#include "common/util.h"
#include "goldbox/classic/ecl/character_cells.h"
#include "goldbox/core/vm_layout.h"
#include "goldbox/data/effects/character_effects.h"
#include "goldbox/ecl/ecl_engine_host.h"
#include "goldbox/ecl/ecl_vm.h"
#include "goldbox/ecl/opcode_handlers.h"
#include "goldbox/ecl/opcode_table.h"
#include "goldbox/secret/data/secret_character.h"
#include "goldbox/secret/ecl/secret_gbvm.h"
#include "goldbox/vm_interface.h"

namespace Goldbox {
namespace Secret {

using namespace ECL;

namespace {

const uint16 kSeparateWallSetsAddr = 0x4BE9;
const uint16 kEnterVaultAddr = 0x4CFC;

typedef Common::List<Data::PlayerCharacter *> Party;

EclEngineHost *engineHost(SyscallHandler *syscalls) {
	return syscalls ? syscalls->engineHost() : nullptr;
}

OpcodeHandler g_baselineLoadCharacter = nullptr;
OpcodeHandler g_baselineCombat = nullptr;
OpcodeHandler g_baselineWho = nullptr;

// 0x0A LOAD CHARACTER <index>: a number past the list keeps the selection
// and makes its status cell read 0.
int handleLoadCharacter(EclVM &vm, AddressSpace &mem, uint16 &nextPc,
		Common::Array<uint16> &callStack, SyscallHandler *syscalls) {
	vm.getOperand(1);
	if (vm.decodeFailed())
		return VM_ERROR;
	const uint index = vm.readVar(1) & 0x7F;
	const Party *party = VmInterface::getParty();
	setCharacterNotFound(!party || index >= party->size());
	return g_baselineLoadCharacter
		? g_baselineLoadCharacter(vm, mem, nextPc, callStack, syscalls) : VM_ERROR;
}

// 0x39 WHO <message>
int handleWho(EclVM &vm, AddressSpace &mem, uint16 &nextPc,
		Common::Array<uint16> &callStack, SyscallHandler *syscalls) {
	setCharacterNotFound(false);
	return g_baselineWho
		? g_baselineWho(vm, mem, nextPc, callStack, syscalls) : VM_ERROR;
}

// The cells CHECKPARTY knows, by their offset in the character's record.
enum CheckField {
	kCheckCharisma = 0x19,
	kCheckRace = 0x72,
	kCheckMovement = 0x9F,
	kCheckFirstThiefSkill = 0xA5,
	kCheckLastThiefSkill = 0xAC
};

/** The class of a class level cell, or -1. */
int levelClass(int field) {
	switch (field) {
	case 0xC9:
		return Data::C_MAGICUSER;
	case 0xCA:
		return Data::C_CLERIC;
	case 0xCB:
		return Data::C_THIEF;
	case 0xCC:
		return Data::C_FIGHTER;
	case 0xCF:
		return Data::C_PALADIN;
	case 0xD0:
		return Data::C_RANGER;
	default:
		return -1;
	}
}

bool partyHasEffect(const Party &party, uint8 effectId) {
	for (Data::PlayerCharacter *member : party) {
		const Data::Effects::CharacterEffects *effects =
			member ? member->getEffects() : nullptr;
		if (!effects)
			continue;
		for (const Data::Effects::Effect &effect : effects->effects()) {
			if (effect.id == effectId)
				return true;
		}
	}
	return false;
}

bool partyHasRace(const Party &party, uint8 recordRace) {
	for (const Data::PlayerCharacter *member : party) {
		const SecretCharacter *pc = dynamic_cast<const SecretCharacter *>(member);
		if (pc && SecretCharacter::raceToRecord(pc->race) == recordRace)
			return true;
	}
	return false;
}

/** The value CHECKPARTY compares; false for a cell it doesn't know. */
bool checkValue(const SecretCharacter &pc, int field, int &value) {
	const int cls = levelClass(field);
	if (cls >= 0) {
		value = pc.levels.levels[cls];
		if (pc.oldClassLevels[cls] > value && pc.earlierClassActive())
			value = pc.oldClassLevels[cls];
		return true;
	}
	if (field >= kCheckFirstThiefSkill && field <= kCheckLastThiefSkill) {
		value = Classic::thiefSkillCell(pc, field - kCheckFirstThiefSkill);
		return true;
	}
	if (field == kCheckCharisma) {
		value = pc.abilities.charisma.current;
		return true;
	}
	if (field == kCheckMovement) {
		value = pc.movement.current;
		return true;
	}
	return false;
}

// 0x1E CHECKPARTY <cell> <id> <min> <max> <average> <found>: search the
// party for an effect (cell 0) or a race, or compare a character cell. For a
// class level the id is the lowest level that counts.
int handleCheckParty(EclVM &vm, AddressSpace &mem, uint16 &nextPc,
		Common::Array<uint16> &callStack, SyscallHandler *syscalls) {
	(void)mem;
	(void)nextPc;
	(void)callStack;
	vm.getOperand(6);
	if (vm.decodeFailed())
		return VM_ERROR;
	const uint16 selector = vm.getOpType(1) == 0x01 ? vm.getOpWord(1) : vm.readVar(1);
	const uint8 id = static_cast<uint8>(vm.readVar(2));
	const Party *party = VmInterface::getParty();
	if (!party)
		return VM_OK;

	int lowest = 255;
	int highest = 0;
	int average = 0;
	bool found = false;
	const int field = selector - getOpcodeCharacterBase();
	if (selector == 0) {
		lowest = 0;
		found = partyHasEffect(*party, id);
	} else if (field == kCheckRace) {
		found = partyHasRace(*party, id);
	} else {
		const int floor = levelClass(field) >= 0 ? static_cast<int8>(id) : 0;
		int total = 0;
		int count = 0;
		for (const Data::PlayerCharacter *member : *party) {
			const SecretCharacter *pc = dynamic_cast<const SecretCharacter *>(member);
			int value = 0;
			if (!pc)
				continue;
			if (!checkValue(*pc, field, value))
				return VM_OK;
			++count;
			total += value;
			if (value >= floor) {
				lowest = MIN(lowest, value);
				highest = MAX(highest, value);
			}
		}
		if (count)
			average = total / count;
	}

	vm.writeVmMemory(vm.getOpWord(3), static_cast<uint8>(lowest), syscalls);
	vm.writeVmMemory(vm.getOpWord(4), static_cast<uint8>(highest), syscalls);
	vm.writeVmMemory(vm.getOpWord(5), static_cast<uint8>(average), syscalls);
	vm.writeVmMemory(vm.getOpWord(6), found ? 1 : 0, syscalls);
	return VM_OK;
}

// 0x24 COMBAT: without monsters it can also open the party's vault.
int handleCombat(EclVM &vm, AddressSpace &mem, uint16 &nextPc,
		Common::Array<uint16> &callStack, SyscallHandler *syscalls) {
	const EclLayoutAccess layout = getOpcodeLayout();
	EclEngineHost *host = engineHost(syscalls);
	const bool combat =
		mem.read8(layout.runtimeField(kEclRuntimeMonsterLoadReady)) != 0
		|| mem.read8(layout.runtimeField(kEclRuntimeMenuCombatState)) != 0;
	if (!combat && host && mem.read8(kEnterVaultAddr) == 1) {
		mem.write8(kEnterVaultAddr, 0);
		const VmResult result = host->enterVault();
		if (result == VM_OK)
			runEncounterCleanupTail(mem);
		return result;
	}
	return g_baselineCombat
		? g_baselineCombat(vm, mem, nextPc, callStack, syscalls) : VM_ERROR;
}

// 0x37 LOAD PIECES <set1> <set2> <set3>: 127 in slots 2 and 3 empties the
// slot like 255 does; in slot 1 it stands for set 0.
int handleLoadPieces(EclVM &vm, AddressSpace &mem, uint16 &nextPc,
		Common::Array<uint16> &callStack, SyscallHandler *syscalls) {
	(void)nextPc;
	(void)callStack;
	const uint8 kNoSet = 0xFF;
	const uint8 kDefaultSet = 0x7F;
	if (!syscalls)
		return VM_ERROR;
	vm.getOperand(3);
	if (vm.decodeFailed())
		return VM_ERROR;

	uint8 sets[3];
	for (uint i = 0; i < ARRAYSIZE(sets); ++i)
		sets[i] = static_cast<uint8>(vm.readVar(i + 1));
	const bool paired =
		mem.read8(getOpcodeLayout().vmField(kVmFieldWallSetPrimary).vmAddr) != 0
		&& mem.read8(getOpcodeLayout().vmField(kVmFieldWallSetSecondary).vmAddr) != 0;
	const bool separate = mem.read8(kSeparateWallSetsAddr) != 0;

	const uint count = sets[0] == kDefaultSet ? 1 : ARRAYSIZE(sets);
	for (uint i = 0; i < count; ++i) {
		uint8 set = sets[i];
		if (set == kDefaultSet)
			set = i == 0 ? 0 : kNoSet;
		// A set of two pieces in slot 1 fills slot 2 as well.
		if (paired && i > 0 && (separate ? set == kNoSet : i == 1))
			continue;
		const VmResult result = syscalls->loadWallSet(set, static_cast<uint8>(i + 1));
		if (result != VM_OK)
			return result;
	}

	vm.wallsetReady = true;
	return vm.checkMapDataReady();
}

// 0x3C: takes no operands and does nothing.
int handleNothing(EclVM &vm, AddressSpace &mem, uint16 &nextPc,
		Common::Array<uint16> &callStack, SyscallHandler *syscalls) {
	(void)vm;
	(void)mem;
	(void)nextPc;
	(void)callStack;
	(void)syscalls;
	return VM_OK;
}

void awardExperience(Data::PlayerCharacter *member, uint16 total) {
	SecretCharacter *pc = dynamic_cast<SecretCharacter *>(member);
	if (!pc || !pc->enabled)
		return;
	uint classes = 0;
	for (uint cls = Data::C_CLERIC; cls <= Data::C_THIEF; ++cls) {
		if (pc->levels.levels[cls] > 0)
			++classes;
	}
	if (classes)
		pc->experiencePoints += total / classes;
}

// 0x41 AWARD EXPERIENCE <whole party> <points>: split between a character's
// classes.
int handleAwardExperience(EclVM &vm, AddressSpace &mem, uint16 &nextPc,
		Common::Array<uint16> &callStack, SyscallHandler *syscalls) {
	(void)mem;
	(void)nextPc;
	(void)callStack;
	vm.getOperand(2);
	if (vm.decodeFailed())
		return VM_ERROR;
	const bool wholeParty = static_cast<uint8>(vm.readVar(1)) != 0;
	const uint16 points = vm.readVar(2);

	Common::String message;
	if (wholeParty) {
		Party *party = VmInterface::getParty();
		if (party) {
			for (Data::PlayerCharacter *member : *party)
				awardExperience(member, points);
		}
		message = VmInterface::getString("experience.party");
	} else {
		Data::PlayerCharacter *member = VmInterface::getSelectedCharacter();
		if (!member)
			return VM_OK;
		awardExperience(member, points);
		message = Common::String::format(
			VmInterface::getString("experience.member").c_str(), member->name.c_str());
	}
	EclEngineHost *host = engineHost(syscalls);
	return host ? host->beginDamageReport(message, false) : VM_OK;
}

OperandType kNoOps[] = { OperandType::NONE };
OperandType kValueOps[] = { OperandType::VAL8, OperandType::NONE };
OperandType kStringOps[] = { OperandType::STRING, OperandType::NONE };
OperandType kSetsOps[] = {
	OperandType::VAL8, OperandType::VAL8, OperandType::VAL8, OperandType::NONE
};
OperandType kCheckOps[] = {
	OperandType::ADDR16, OperandType::VAL8, OperandType::ADDR16,
	OperandType::ADDR16, OperandType::ADDR16, OperandType::ADDR16, OperandType::NONE
};
OperandType kExperienceOps[] = {
	OperandType::VAL8, OperandType::VAL16, OperandType::NONE
};

const OpcodeOverride kSecretOpcodes[] = {
	{ { 0x0A, "LOAD CHARACTER", kValueOps, "Select a creature of the list" },
		handleLoadCharacter },
	{ { 0x1E, "CHECKPARTY", kCheckOps, "Search or compare the party" },
		handleCheckParty },
	{ { 0x24, "COMBAT", kNoOps, "Fight, or open a service" }, handleCombat },
	{ { 0x37, "LOAD PIECES", kSetsOps, "Load the wall sets" }, handleLoadPieces },
	{ { 0x39, "WHO", kStringOps, "Ask for a party member" }, handleWho },
	{ { 0x3C, "NOTHING", kNoOps, "Does nothing" }, handleNothing },
	{ { 0x41, "AWARD EXPERIENCE", kExperienceOps,
		"Give the party or the selected member experience" }, handleAwardExperience }
};

} // namespace

void registerSecretOpcodes() {
	g_baselineLoadCharacter = getOpcodeHandler(0x0A);
	g_baselineCombat = getOpcodeHandler(0x24);
	g_baselineWho = getOpcodeHandler(0x39);
	registerOpcodeOverrides(kSecretOpcodes, ARRAYSIZE(kSecretOpcodes));
}

} // namespace Secret
} // namespace Goldbox
