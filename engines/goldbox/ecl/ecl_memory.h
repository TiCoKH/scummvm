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

#ifndef GOLDBOX_ECL_ECL_MEMORY_H
#define GOLDBOX_ECL_ECL_MEMORY_H

#include "common/scummsys.h"
#include "common/array.h"
#include "common/memstream.h"
#include "common/span.h"
#include "goldbox/core/vm_bank.h"

namespace Goldbox {
namespace ECL {

class GameConfig;

/**
 * Flat 16-bit ECL virtual address space.
 *
 * VM/layout addresses are canonical word-address values used throughout the
 * engine. Bank identity is retained only as debug metadata.
 */
class AddressSpace {
public:
    static const uint32 MEMORY_SIZE = 65536; // 16-bit virtual address space

    explicit AddressSpace(const GameConfig *config = nullptr);

    /**
     * Read 8-bit value at address.
     * @param addr 16-bit address
     * @return 8-bit unsigned value
     */
    uint8 read8(uint16 addr) const;

    /**
     * Write 8-bit value at address.
     * @param addr 16-bit address
     * @param val 8-bit unsigned value
     */
    void write8(uint16 addr, uint8 val);

    /**
     * Read 16-bit little-endian value at address.
     * @param addr 16-bit address
     * @return 16-bit unsigned value
     */
    uint16 read16LE(uint16 addr) const;

    /**
     * Write 16-bit little-endian value at address.
     * @param addr 16-bit address
     * @param val 16-bit unsigned value
     */
    void write16LE(uint16 addr, uint16 val);

    /**
     * Whether the address is a word cell: the world, DAT and heap banks hold
     * one 16-bit value per address (GBVM zones 0-2); the script bank holds
     * bytes.
     */
    bool isWordCell(uint16 addr) const;

    /**
     * Read the value of one VM cell: 16 bits in a word bank, else the byte.
     * The low byte is the one read8() returns.
     */
    uint16 readCell(uint16 addr) const;

    /** Write one VM cell; a byte cell keeps only the low byte. */
    void writeCell(uint16 addr, uint16 val);

    /**
     * Clear all memory (reset to 0).
     */
    void clear();

    /**
     * Clear script flags ($4B00 to $4B3F for persistent flags area).
     * Called when NEWECL loads a new script.
     */
    void clearTransientFlags(uint16 flagBase, uint16 transientCount);

    /**
     * Bulk copy bytes into VM memory at destAddr.
     * Clamps to the 64K address space boundary.
     * @param destAddr  Destination 16-bit VM address.
     * @param src       Source byte span to copy.
     */
    void loadBytes(uint16 destAddr, Common::Span<const uint8> src);

    /**
     * Returns a new seekable read/write stream view over the entire 64K buffer.
     * Caller takes ownership and must delete the returned object.
     * Seek to a VM address then use readUint16LE() / writeUint16LE() etc.
     */
    Common::MemorySeekableReadWriteStream *openReadWriteStream();
    Common::MemoryReadStream *openReadStream() const;

    /**
     * Dump memory region for debugging.
     * @param startAddr Start address
     * @param length Number of bytes to dump
     * @return String representation of memory
     */
    Common::String dumpRegion(uint16 startAddr, uint16 length) const;

    /** Whether the address lies in the byte-addressed script bank. */
    bool isScriptAddr(uint16 addr) const {
        return addr >= _scriptBankStart && addr < _scriptBankEnd;
    }
    /** Zero the whole script bank. */
    void clearScript();
    /** Exclusive end of the loaded script; inline operands must not cross it. */
    uint32 scriptEnd() const { return _scriptEnd; }
    /** Set the loaded script's end, clamped to the script bank. */
    void setScriptEnd(uint32 end);
    /** Bound scripts by the whole script bank (script size unknown). */
    void resetScriptEnd() { _scriptEnd = _scriptBankEnd; }

private:
    static const int kMaxWordBanks = 3;

    void clearHigh(uint16 addr, uint32 length);

    VmFlatMemory _memory;
    // High bytes of the word cells, by address; read8()/write8() see only
    // the low byte, and write8() clears the high one.
    Common::Array<uint8> _wordHigh;
    uint16 _wordFirst[kMaxWordBanks];
    uint16 _wordLast[kMaxWordBanks];
    int _wordBankCount = 0;
    uint16 _scriptBankStart = 0;
    uint32 _scriptBankEnd = MEMORY_SIZE;
    uint32 _scriptEnd = MEMORY_SIZE;
};

} // namespace ECL
} // namespace Goldbox

#endif // GOLDBOX_ECL_ECL_MEMORY_H
