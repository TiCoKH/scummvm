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

#ifndef GOLDBOX_ECL_GAME_CONFIG_H
#define GOLDBOX_ECL_GAME_CONFIG_H

#include "common/scummsys.h"
#include "common/str.h"
#include "common/array.h"
#include "goldbox/core/vm_layout.h"
#include "goldbox/ecl/operand_roles.h"
#include "goldbox/ecl/runtime_layout.h"

namespace Goldbox {
namespace ECL {

class AddressSpace;
class SyscallHandler;

struct MemoryRegionRange {
    uint16 _startAddr;
    uint16 _endAddr;
};

/**
 * Legacy ECL constants retained for configuration compatibility.
 * New code should use VmLayout, VmGlobalLayout, and EclRuntimeLayout.
 */
namespace ECLMemoryLayout {
    // VM decode limits
    constexpr uint16 MAX_OPERANDS = 16;

    // String Compression Markers (6-bit packed text)
    constexpr uint8 STRING_COMPRESSED = 0x80;            // Marker: <0x80> <length> <data>
    constexpr uint8 STRING_FROM_MEMORY = 0x81;           // Marker: string pointer

}

/** Game-specific ECL configuration. */
class GameConfig {
public:
    virtual ~GameConfig() = default;

    /**
     * Register this game's ECL dialect metadata and handlers.
     *
     * This keeps game-specific opcode sets out of generic VM control flow.
     */
    virtual void registerDialect() const = 0;

    /**
     * Get the maximum opcode byte for this game's ECL dialect.
     *
     * The baseline (Pool of Radiance) uses 0x00-0x3D.
     * Future games may extend this range by overriding this method.
     */
    virtual uint8 getMaxOpcodeTableByte() const { return 0x3D; }

    /**
     * Operands a failed IF steps over (SkipEclCmd), or -1 for the opcode byte
     * alone. Each game has its own list; it need not agree with the handlers.
     */
    virtual int getSkipOperandCount(uint8 opcode) const {
        return getConditionalSkipOperandCount(opcode);
    }

    /**
     * Whether the saved script id keeps the previous script while a
     * script's on-load entry runs, and takes the current one only after it
     * (Curse's GameLoop and NewEclDone). Scripts compare it to tell where
     * the party came from.
     */
    virtual bool previousScriptDuringInit() const { return false; }

    // Concrete VM/global/runtime layout tables for this game profile.
    virtual const Goldbox::VmLayout &getVmLayout() const = 0;
    virtual const Goldbox::VmGlobalLayout &getVmGlobalLayout() const = 0;
    virtual const EclRuntimeLayout &getEclRuntimeLayout() const = 0;

    EclLayoutAccess getLayoutAccess() const {
        return EclLayoutAccess(getVmLayout(), getVmGlobalLayout(),
            getEclRuntimeLayout());
    }

    // VM address layout
    virtual uint16 getScriptVmStart() const = 0;
    virtual bool getVmBankRange(Goldbox::VmBankId bankId, uint16 &firstAddr,
        uint16 &lastAddr) const = 0;

    // Script flags cleared when a script is loaded
    virtual uint16 getFlagBase() const = 0;
    virtual uint16 getTransientFlagCount() const = 0;
    /** The ten party flags cleared with them; right behind them by default. */
    virtual uint16 getPartyFlagBase() const {
        return static_cast<uint16>(getFlagBase() + getTransientFlagCount());
    }

    // Character data (loaded by LOAD CHARACTER)
    virtual uint16 getCharacterBase() const = 0;
    virtual uint16 getCharacterSize() const = 0;

    /**
     * Memory-region table used by opcode handler write routing.
     *
     * Regions are checked in-order. The first matching inclusive range
     * [start, end] determines the region ID (its index in the array).
     * Addresses not matching any range map to fallback region ID
     * `ranges.size()`.
     */
    virtual Common::Array<MemoryRegionRange> getMemoryRegions() const {
        Common::Array<MemoryRegionRange> ranges;

        const Goldbox::VmBankId banks[] = {
            Goldbox::kVmBankWorld,
            Goldbox::kVmBankDat,
            Goldbox::kVmBankHeap,
            Goldbox::kVmBankEcl
        };

        for (uint i = 0; i < ARRAYSIZE(banks); ++i) {
            uint16 firstAddr = 0;
            uint16 lastAddr = 0;
            if (!getVmBankRange(banks[i], firstAddr, lastAddr)) {
                continue;
            }
            if (firstAddr > lastAddr) {
                continue;
            }
            ranges.push_back({firstAddr, lastAddr});
        }

        return ranges;
    }

    /**
     * Optional game-specific VM read interception.
     * Return true if handled and set outValue; false to use base behavior.
     */
    virtual bool onReadVmMemory(const AddressSpace & /*memory*/,
            uint16 /*vmAddr*/, uint16 & /*outValue*/) const {
        return false;
    }

    /**
     * Optional game-specific VM write interception.
     * Return true if handled; false to use base behavior.
     */
    virtual bool onWriteVmMemory(AddressSpace & /*memory*/, uint16 /*vmAddr*/,
            uint16 & /*ioValue*/, uint8 /*region*/,
            SyscallHandler * /*syscalls*/) const {
        return false;
    }

    // String encoding (Pool of Radiance uses 6-bit encoding for strings)
    virtual bool usesSixBitStringEncoding() const { return true; }

    /**
     * Optional opcode-variant override for operand count.
     *
     * Multi-variant opcode bytes (for example 0x0C, 0x22, 0x29, 0x42) can
     * represent different logical instructions in different game profiles.
     * Return true when this config defines an explicit operand count for
     * the given opcode byte.
     */
    virtual bool getOpcodeOperandCount(uint8 /*opcode*/, int & /*count*/) const {
        return false;
    }

    /**
     * Get a human-readable name for this config (for debugging).
     */
    virtual Common::String getGameName() const { return "Unknown"; }
};

} // namespace ECL
} // namespace Goldbox

#endif // GOLDBOX_ECL_GAME_CONFIG_H
