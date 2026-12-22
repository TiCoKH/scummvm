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

#ifndef GOLDBOX_CURSE_ECL_CURSE_GAME_CONFIG_H
#define GOLDBOX_CURSE_ECL_CURSE_GAME_CONFIG_H

#include "goldbox/curse/data/curse_vm_layout.h"
#include "goldbox/curse/ecl/curse_opcode_handlers.h"
#include "goldbox/ecl/game_config.h"
#include "goldbox/ecl/opcode_handlers.h"
#include "goldbox/ecl/opcode_table.h"

namespace Goldbox {
namespace Curse {

/**
 * Curse's ECL setup: its four banks and fields, what a failed IF skips, and
 * the opcodes that differ from the core (curse_opcode_handlers.cpp).
 */
class CurseGameConfig : public ECL::GameConfig {
public:
	const VmLayout &getVmLayout() const override { return getCurseVmLayout(); }
	const VmGlobalLayout &getVmGlobalLayout() const override {
		return getCurseGlobalVmLayout();
	}
	const ECL::EclRuntimeLayout &getEclRuntimeLayout() const override {
		return getCurseEclRuntimeLayout();
	}

	uint16 getScriptVmStart() const override { return kScriptStart; }
	/** DispatchEclCommand runs up to DESTROY ITEMS. */
	uint8 getMaxOpcodeTableByte() const override { return 0x40; }
	/** SkipEclCmd: Pool's list, but SETUP MONSTER in full and two more. */
	int getSkipOperandCount(uint8 opcode) const override {
		switch (opcode) {
		case 0x0C:
			return 3;
		case 0x3F:
		case 0x40:
			return 1;
		default:
			return ECL::GameConfig::getSkipOperandCount(opcode);
		}
	}
	bool previousScriptDuringInit() const override { return true; }

	bool getVmBankRange(VmBankId bankId, uint16 &firstAddr,
			uint16 &lastAddr) const override {
		switch (bankId) {
		case kVmBankWorld:
			firstAddr = kWorldBankStart;
			lastAddr = kWorldBankStart + 0x3FF;
			return true;
		case kVmBankDat:
			firstAddr = kDatBankStart;
			lastAddr = kDatBankStart + 0x3FF;
			return true;
		case kVmBankHeap:
			firstAddr = kHeapBankStart;
			lastAddr = kHeapBankStart + 0x1FF;
			return true;
		case kVmBankEcl:
			firstAddr = kScriptStart;
			lastAddr = kScriptStart + kScriptSize - 1;
			return true;
		default:
			return false;
		}
	}

	uint16 getFlagBase() const override { return kWorldBankStart + 0x100; }
	uint16 getTransientFlagCount() const override { return 0x20; }
	uint16 getCharacterBase() const override { return kDatBankStart; }
	uint16 getCharacterSize() const override { return 0x11B; }

	Common::String getGameName() const override { return "Curse of the Azure Bonds"; }

	void registerDialect() const override {
		ECL::setOpcodeLayout(getVmLayout(), getVmGlobalLayout(),
			getEclRuntimeLayout(), getCharacterBase(), getCharacterSize());
		ECL::registerBaselineOpcodeTable(*this);
		ECL::registerBaselineOpcodeHandlers(*this);
		registerCurseOpcodes();
	}
};

} // namespace Curse
} // namespace Goldbox

#endif // GOLDBOX_CURSE_ECL_CURSE_GAME_CONFIG_H
