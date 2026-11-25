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

#ifndef GOLDBOX_DATA_EFFECTS_EFFECT_H
#define GOLDBOX_DATA_EFFECTS_EFFECT_H

#include "common/str.h"
#include "goldbox/engine.h"
#include "goldbox/data/effects/effect_ids.h"
#include "goldbox/data/record_io.h"

namespace Goldbox {
namespace Data {
namespace Effects {

struct Effect {
    uint8  id;           // Effect ID (original e_id)
    uint16 durationMin;  // Duration in minutes (original duration word)
    uint8  power;        // Power (0xFF = permanent)
    uint8  immediate;

    // Serialization-only compatibility tail (DOS x86 .SPC node bytes 5..8).
    // Runtime effect logic must NOT model a linked list pointer.
    // We still read/write these bytes to preserve on-disk format compatibility.
    enum {
        kLegacySerializedNextAddress = 0
    };

    // Historical layout notes (x86 Pool of Radiance):
    //  Allocation size: 9 bytes
    //    0: e_id
    //    1-2: duration (word, LE)
    //    3: power      (param_2 in Pascal stdcall decompile)
    //    4: unknown    (param_1)
    //    5-8: next_ptr (far pointer, both word & segment zeroed by creator)
    //  The m68k variant reportedly used a 10-byte node (e_id, duration, unknown, power, next_ptr[4]).
    //  Our on-disk representation in .SPC mirrors the x86 layout exactly.

    void load(Common::SeekableReadStream &s) {
        load(s, RecordLayout::dos());
    }

    void save(Common::WriteStream &s) const {
        save(s, RecordLayout::dos());
    }

    /** Read or write one effect node in a platform's layout (9 or 10 bytes). */
    void load(Common::SeekableReadStream &s, const RecordLayout &layout) {
        RecordReader in(s, layout);
        id = in.readByte();
        durationMin = in.readUint16();
        power = in.readByte();
        immediate = in.readByte();
        // Legacy next-pointer field (far ptr) is ignored at runtime.
        in.readUint32();
    }

    void save(Common::WriteStream &s, const RecordLayout &layout) const {
        RecordWriter out(s, layout);
        out.writeByte(id);
        out.writeUint16(durationMin);
        out.writeByte(power);
        out.writeByte(immediate);
        // Keep the save layout compatible: always serialize null next-pointer.
        out.writeUint32(kLegacySerializedNextAddress);
    }

    static uint recordSize(const RecordLayout &layout) {
        return layout.alignWords ? 10 : 9;
    }
};

// Pack str/ext_str into an effect power byte.
// str == 18 : power = ext_str + 1   (values 1-101, ext_str 0-100)
// str != 18 : power = str + 100     (values 102+)
inline uint8 strengthEncode(uint8 str, uint8 extStr) {
    return (str == 18) ? (uint8)(extStr + 1) : (uint8)(str + 100);
}

// Unpack an effect power byte back into str / ext_str.
inline void strengthDecode(uint8 power, uint8 &outStr, uint8 &outExtStr) {
    outExtStr = 0;
    uint8 v = power & 0x7f;
    if (v < 102) {
        outStr    = 18;
        outExtStr = (uint8)(v - 1);
    } else {
        outStr = (uint8)(v + 156); // equivalent to v - 100 in uint8 arithmetic
    }
}

} // namespace Effects
} // namespace Data
} // namespace Goldbox

#endif // GOLDBOX_DATA_EFFECTS_EFFECT_H
