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

#include "goldbox/ecl/opcode_handlers.h"
#include "goldbox/ecl/opcode_table.h"
#include "goldbox/gen2/gen2_game_config.h"
#include "goldbox/gen2/gen2_opcode_handlers.h"

namespace Goldbox {
namespace Curse {

/**
 * Curse's ECL setup: its four banks and fields, what a failed IF skips, and
 * the opcodes that differ from the core (gen2_opcode_handlers.cpp).
 */
class CurseGameConfig : public Gen2::Gen2GameConfig {
public:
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

	uint16 getCharacterSize() const override { return 0x11B; }

	Common::String getGameName() const override { return "Curse of the Azure Bonds"; }

	void registerDialect() const override {
		ECL::setOpcodeLayout(getVmLayout(), getVmGlobalLayout(),
			getEclRuntimeLayout(), getCharacterBase(), getCharacterSize());
		ECL::registerBaselineOpcodeTable(*this);
		ECL::registerBaselineOpcodeHandlers(*this);
		static const Gen2::CallAddresses kCalls = { 0x2E10, 0xB200 };
		Gen2::registerGen2Opcodes(kCalls);
	}
};

} // namespace Curse
} // namespace Goldbox

#endif // GOLDBOX_CURSE_ECL_CURSE_GAME_CONFIG_H
