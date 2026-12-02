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

#include "goldbox/ecl/ecl_string_writer.h"

namespace Goldbox {
namespace ECL {

NumberInputResult validateNumberInput(const Common::String &typed,
        uint8 maxDigits) {
    NumberInputResult result;

    if (typed.empty() || maxDigits == 0)
        return result;
    if (typed.size() > maxDigits)
        return result;

    // Accumulate in a 32-bit intermediate so overflow past 65535 is detected
    // before narrowing (no C++ unsigned wrap is relied on). Only decimal
    // digits are accepted; anything else invalidates the whole entry.
    uint32 acc = 0;
    for (uint i = 0; i < typed.size(); ++i) {
        const char c = typed[i];
        if (c < '0' || c > '9')
            return result;
        acc = acc * 10 + static_cast<uint32>(c - '0');
        if (acc > 0xFFFF)
            return result;
    }

    result.valid = true;
    result.value = static_cast<uint16>(acc);
    return result;
}

Common::String inputStringValue(const Common::String &typed, uint8 maxChars) {
    const Common::String value = typed.empty() ? Common::String(" ") : typed;
    return value.size() > maxChars ? Common::String(value.c_str(), maxChars)
        : value;
}

void writeVmString(AddressSpace &mem, uint16 destAddr,
        const Common::String &text) {
    // One character per cell in every bank: the VM addresses cells, not
    // bytes, so a word bank's characters sit at consecutive addresses too.
    for (uint i = 0; i < text.size(); ++i)
        mem.write8(static_cast<uint16>(destAddr + i), static_cast<uint8>(text[i]));
    mem.write8(static_cast<uint16>(destAddr + text.size()), 0);
}

} // namespace ECL
} // namespace Goldbox
