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

#ifndef GOLDBOX_GEN2_GEN2_GAME_CONFIG_H
#define GOLDBOX_GEN2_GEN2_GAME_CONFIG_H

#include "goldbox/ecl/game_config.h"
#include "goldbox/gen2/gen2_vm_layout.h"

namespace Goldbox {
namespace Gen2 {

/**
 * The script memory the second generation of games has in common. Opcodes and
 * character fields are each game's own.
 */
class Gen2GameConfig : public ECL::GameConfig {
public:
	const VmLayout &getVmLayout() const override { return gen2VmLayout(); }
	const VmGlobalLayout &getVmGlobalLayout() const override {
		return gen2GlobalVmLayout();
	}
	const ECL::EclRuntimeLayout &getEclRuntimeLayout() const override {
		return gen2EclRuntimeLayout();
	}

	uint16 getScriptVmStart() const override { return kScriptStart; }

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
	uint16 getPartyFlagBase() const override { return kDatBankStart + 0x379; }
	uint16 getCharacterBase() const override { return kDatBankStart; }
};

} // namespace Gen2
} // namespace Goldbox

#endif // GOLDBOX_GEN2_GEN2_GAME_CONFIG_H
