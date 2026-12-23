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

#ifndef GOLDBOX_SECRET_ECL_SECRET_GAME_CONFIG_H
#define GOLDBOX_SECRET_ECL_SECRET_GAME_CONFIG_H

#include "goldbox/ecl/opcode_handlers.h"
#include "goldbox/ecl/opcode_table.h"
#include "goldbox/engine.h"
#include "goldbox/gen2/gen2_game_config.h"
#include "goldbox/gen2/gen2_opcode_handlers.h"
#include "goldbox/secret/ecl/secret_gbvm.h"
#include "goldbox/secret/ecl/secret_opcode_handlers.h"

namespace Goldbox {
namespace Secret {

/**
 * Silver Blades' ECL setup: what a failed IF skips, the opcodes that differ
 * from the core (secret_opcode_handlers.cpp) and the cells that read or
 * change the selected character (secret_gbvm.cpp).
 */
class SecretGameConfig : public Gen2::Gen2GameConfig {
public:
	/** DispatchEclCommand runs up to AWARD EXPERIENCE. */
	uint8 getMaxOpcodeTableByte() const override { return 0x41; }
	/** SkipEclCmd. */
	int getSkipOperandCount(uint8 opcode) const override {
		switch (opcode) {
		case 0x0C:
			return 3;
		case 0x3F:
		case 0x40:
			return 1;
		case 0x41:
			return 2;
		default:
			return ECL::GameConfig::getSkipOperandCount(opcode);
		}
	}
	bool previousScriptDuringInit() const override { return true; }

	/** SpecialReadZ1: the last character field is the movement at 0x11B. */
	uint16 getCharacterSize() const override { return 0x11C; }

	Common::String getGameName() const override { return "Secret of the Silver Blades"; }

	void registerDialect() const override {
		ECL::setOpcodeLayout(getVmLayout(), getVmGlobalLayout(),
			getEclRuntimeLayout(), getCharacterBase(), getCharacterSize());
		ECL::registerBaselineOpcodeTable(*this);
		ECL::registerBaselineOpcodeHandlers(*this);
		static const Gen2::CallAddresses kCalls = { 0x2DCB, 0xB203 };
		Gen2::registerGen2Opcodes(kCalls);
		registerSecretOpcodes();
	}

	bool onReadVmMemory(const ECL::AddressSpace &memory, uint16 vmAddr,
			uint16 &outValue) const override {
		return inDatBank(vmAddr)
			&& readSpecialCell(memory, vmAddr - getCharacterBase(), outValue);
	}

	bool onWriteVmMemory(ECL::AddressSpace &memory, uint16 vmAddr,
			uint16 &ioValue, uint8 region, ECL::SyscallHandler *syscalls) const override {
		(void)region;
		(void)syscalls;
		if (vmAddr == kSoundAddr && g_engine)
			g_engine->setEclSoundEffect(ioValue);
		if (!inDatBank(vmAddr)
				|| !writeSpecialCell(vmAddr - getCharacterBase(), ioValue))
			return false;
		memory.writeCell(vmAddr, ioValue);
		return true;
	}

private:
	static const uint16 kSoundAddr = 0x3DE;

	bool inDatBank(uint16 vmAddr) const {
		return vmAddr >= getCharacterBase() && vmAddr < getCharacterBase() + 0x400;
	}
};

} // namespace Secret
} // namespace Goldbox

#endif // GOLDBOX_SECRET_ECL_SECRET_GAME_CONFIG_H
