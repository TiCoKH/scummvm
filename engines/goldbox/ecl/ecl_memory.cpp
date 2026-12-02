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

#include "goldbox/ecl/ecl_memory.h"
#include "goldbox/ecl/game_config.h"
#include "common/str.h"
#include "common/util.h"

namespace Goldbox {
namespace ECL {

namespace {

static const char *vmBankName(VmBankId bankId) {
    switch (bankId) {
    case kVmBankWorld:
        return "WORLD";
    case kVmBankDat:
        return "DAT";
    case kVmBankHeap:
        return "HEAP";
    case kVmBankEcl:
        return "ECL";
    case kVmBankSystem:
        return "SYSTEM";
    default:
        return "UNKNOWN";
    }
}

} // namespace

AddressSpace::AddressSpace(const GameConfig *config) {
    _wordHigh.resize(MEMORY_SIZE);
    for (int i = 0; i < kMaxWordBanks; ++i) {
        _wordFirst[i] = 0;
        _wordLast[i] = 0;
    }

    // Without a config everything is one untyped range.
    if (!config)
        return;

    for (int i = 0; i < kVmBankCount; ++i) {
        const VmBankId bankId = static_cast<VmBankId>(i);
        if (bankId == kVmBankSystem) {
            continue;
        }

        uint16 firstAddr = 0;
        uint16 lastAddr = 0;
        if (!config->getVmBankRange(bankId, firstAddr, lastAddr)) {
            continue;
        }
        if (firstAddr > lastAddr) {
            continue;
        }

        _memory.setDebugRange(bankId, firstAddr, lastAddr);
        if (bankId == kVmBankEcl) {
            _scriptBankStart = firstAddr;
            _scriptBankEnd = static_cast<uint32>(lastAddr) + 1;
        } else if ((bankId == kVmBankWorld || bankId == kVmBankDat
                || bankId == kVmBankHeap) && _wordBankCount < kMaxWordBanks) {
            _wordFirst[_wordBankCount] = firstAddr;
            _wordLast[_wordBankCount] = lastAddr;
            ++_wordBankCount;
        }
    }
    _scriptEnd = _scriptBankEnd;
}

void AddressSpace::clearScript() {
    for (uint32 addr = _scriptBankStart; addr < _scriptBankEnd; ++addr)
        _memory.writeByte(static_cast<uint16>(addr), 0);
}

void AddressSpace::setScriptEnd(uint32 end) {
    _scriptEnd = MIN<uint32>(end, _scriptBankEnd);
}

uint8 AddressSpace::read8(uint16 addr) const {
    return _memory.readByte(addr);
}

void AddressSpace::write8(uint16 addr, uint8 val) {
    _memory.writeByte(addr, val);
    _wordHigh[addr] = 0;
}

uint16 AddressSpace::read16LE(uint16 addr) const {
    return _memory.readWordLE(addr);
}

void AddressSpace::write16LE(uint16 addr, uint16 val) {
    _memory.writeWordLE(addr, val);
    clearHigh(addr, 2);
}

bool AddressSpace::isWordCell(uint16 addr) const {
    for (int i = 0; i < _wordBankCount; ++i) {
        if (addr >= _wordFirst[i] && addr <= _wordLast[i])
            return true;
    }
    return false;
}

uint16 AddressSpace::readCell(uint16 addr) const {
    return static_cast<uint16>(_memory.readByte(addr) | (_wordHigh[addr] << 8));
}

void AddressSpace::writeCell(uint16 addr, uint16 val) {
    _memory.writeByte(addr, static_cast<uint8>(val & 0xFF));
    _wordHigh[addr] = isWordCell(addr) ? static_cast<uint8>(val >> 8) : 0;
}

void AddressSpace::clearHigh(uint16 addr, uint32 length) {
    const uint32 end = MIN<uint32>(static_cast<uint32>(addr) + length, MEMORY_SIZE);
    for (uint32 a = addr; a < end; ++a)
        _wordHigh[a] = 0;
}

void AddressSpace::clear() {
    _memory.clear(0);
    clearHigh(0, MEMORY_SIZE);
}

void AddressSpace::clearTransientFlags(uint16 flagBase, uint16 transientCount) {
    for (uint16 i = 0; i < transientCount; ++i) {
        _memory.writeWordLE(static_cast<uint16>(flagBase + i * 2), 0);
    }
    clearHigh(flagBase, static_cast<uint32>(transientCount) * 2);
}

void AddressSpace::loadBytes(uint16 destAddr, Common::Span<const uint8> src) {
    if (src.size() == 0)
        return;

    const uint32 available = MEMORY_SIZE - destAddr;
    const uint32 copyLen = MIN<uint32>(static_cast<uint32>(src.size()),
        available);
    memcpy(_memory.getData() + destAddr, src.data(), copyLen);
    clearHigh(destAddr, copyLen);
}

Common::MemorySeekableReadWriteStream *AddressSpace::openReadWriteStream() {
    return _memory.openReadWriteStream();
}

Common::MemoryReadStream *AddressSpace::openReadStream() const {
    return _memory.openReadStream();
}

Common::String AddressSpace::dumpRegion(uint16 startAddr, uint16 length) const {
    Common::String result;
    for (uint16 i = 0; i < length && startAddr + i < MEMORY_SIZE; ++i) {
        if (i % 16 == 0) {
            uint16 lineAddr = static_cast<uint16>(startAddr + i);
            VmBankId bankId = kVmBankHeap;
            uint16 bankOffset = 0;
            _memory.classifyAddr(lineAddr, bankId, bankOffset);
            result += Common::String::format("\n$%04X (%s +0x%03X): ",
                lineAddr, vmBankName(bankId), bankOffset);
        }
        result += Common::String::format("%02X ",
            _memory.readByte(static_cast<uint16>(startAddr + i)));
    }

    return result;
}

} // namespace ECL
} // namespace Goldbox
