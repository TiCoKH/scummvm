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

#include "goldbox/ecl/ecl_decoder.h"
#include "goldbox/ecl/ecl_memory.h"
#include "common/array.h"
#include "common/util.h"

namespace Goldbox {
namespace ECL {

Common::String decompress6BitString(const uint8 *compressedData,
        uint8 packedSize, uint8 maxChars) {
    Common::String result;
    if (!compressedData || packedSize == 0 || maxChars == 0) {
        return result;
    }

    // 6-bit decompression: 4 chars packed into 3 bytes
    // 3-state decoder matching ECL specification.
    // A 6-bit value of 0 is the string terminator (padding at end of
    // packed data); it must NOT be inflated to '@' (0x40).
    int state = 1;
    uint8 lastByte = 0;
    uint32 byteIndex = 0;
    uint8 outputCount = 0;

    while (outputCount < maxChars) {
        if (byteIndex >= packedSize) {
            break;
        }

        uint8 thisByte = compressedData[byteIndex++];
        uint8 curr = 0;

        switch (state) {
        case 1:
            curr = (thisByte >> 2) & 0x3F;
            break;
        case 2:
            curr = ((lastByte << 4) | (thisByte >> 4)) & 0x3F;
            break;
        case 3:
            curr = ((lastByte << 2) | (thisByte >> 6)) & 0x3F;
            break;
        }

        if (curr == 0)
            break;
        if (curr <= 0x1F)
            curr += 0x40;

        result += (char)curr;
        outputCount++;

        lastByte = thisByte;
        state = (state % 3) + 1;

        if (state == 1 && outputCount < maxChars) {
            curr = thisByte & 0x3F;
            if (curr == 0)
                break;
            if (curr <= 0x1F)
                curr += 0x40;
            result += (char)curr;
            outputCount++;
        }
    }

    return result;
}

static bool g_plainInlineStrings = false;
static InlineStringTranslator g_inlineStringTranslator = nullptr;

void setInlineStringTranslator(InlineStringTranslator translator) {
    g_inlineStringTranslator = translator;
}

void setPlainInlineStrings(bool plain) {
    g_plainInlineStrings = plain;
}

bool plainInlineStrings() {
    return g_plainInlineStrings;
}

uint16 inlineStringEnd(const AddressSpace &memory, uint16 pos, uint8 lo,
        bool *overrun) {
    const uint32 end = memory.scriptEnd();
    if (overrun)
        *overrun = false;
    if (!g_plainInlineStrings) {
        if (static_cast<uint32>(pos) + lo > end && overrun)
            *overrun = true;
        return static_cast<uint16>(pos + lo);
    }
    // lo was the first character; an empty string is the terminator alone.
    if (lo == 0)
        return pos;
    uint32 p = pos;
    while (p < end) {
        if (memory.read8(static_cast<uint16>(p++)) == 0)
            return static_cast<uint16>(p);
    }
    if (overrun)
        *overrun = true;
    return static_cast<uint16>(p);
}

Common::String readInlineString(const AddressSpace &memory, uint16 pos, uint8 lo) {
    const uint32 end = memory.scriptEnd();
    if (g_plainInlineStrings) {
        Common::String text;
        // pos is past the tag and the first character.
        if (g_inlineStringTranslator && lo != 0
                && g_inlineStringTranslator(static_cast<uint16>(pos - 2), text))
            return text;
        uint8 ch = lo;
        uint32 p = pos;
        while (ch != 0) {
            text += static_cast<char>(ch);
            if (p >= end)
                break;
            ch = memory.read8(static_cast<uint16>(p++));
        }
        return text;
    }
    const uint8 maxChars = static_cast<uint8>((static_cast<uint32>(lo) * 4) / 3);
    const uint32 avail = pos < end ? end - pos : 0;
    const uint8 size = static_cast<uint8>(MIN<uint32>(lo, avail));
    Common::Array<uint8> packed;
    packed.resize(size);
    for (uint32 b = 0; b < size; ++b)
        packed[b] = memory.read8(static_cast<uint16>(pos + b));
    return decompress6BitString(packed.data(), size, maxChars);
}

} // namespace ECL
} // namespace Goldbox
