#!/usr/bin/env python3
"""
Build poolrad98english.dat: the English text of the PC-98 Pool of Radiance
scripts, for the ScummVM goldbox engine's "English translation" option.

The PC-98 scripts are the DOS v1.3 ones with the text replaced: the same
instructions, with each inline string (tag 0x80) as plain Shift-JIS instead of
6-bit packed English. This walks both versions' ECL blocks from their five
entry points, following the jumps, aligns the two instruction sequences and
pairs the strings of matching instructions.

Usage: create_pc98_english.py <DOS game folder> <PC-98 game folder> [out.dat]

File layout (little endian):
  'GB9E' u16 version(1) u16 count
  count x { u8 block, u16 offset of the 0x80 tag in the block data (the
            script is loaded at 0x9900), u16 length, ASCII text }
"""

import difflib
import os
import struct
import sys

# Pool of Radiance opcodes: (arguments, index of the argument that counts the
# extra arguments or -1) - from ssi-engine's EclOpCode and its Pool of
# Radiance opcode set.
OPS = {
    0x00: (0, -1), 0x01: (1, -1), 0x02: (1, -1), 0x03: (2, -1), 0x04: (3, -1), 0x05: (3, -1),
    0x06: (3, -1), 0x07: (3, -1), 0x08: (2, -1), 0x09: (2, -1), 0x0A: (1, -1), 0x0B: (3, -1),
    0x0C: (3, -1), 0x0D: (0, -1), 0x0E: (1, -1), 0x0F: (2, -1), 0x10: (2, -1), 0x11: (1, -1),
    0x12: (1, -1), 0x13: (0, -1), 0x14: (4, -1), 0x15: (3, 2), 0x16: (0, -1), 0x17: (0, -1),
    0x18: (0, -1), 0x19: (0, -1), 0x1A: (0, -1), 0x1B: (0, -1), 0x1C: (0, -1), 0x1D: (1, -1),
    0x1E: (6, -1), 0x1F: (0, -1), 0x20: (1, -1), 0x21: (3, -1), 0x22: (2, -1), 0x23: (4, -1),
    0x24: (0, -1), 0x25: (2, 1), 0x26: (2, 1), 0x27: (8, -1), 0x28: (3, -1), 0x29: (14, -1),
    0x2A: (3, -1), 0x2B: (2, 1), 0x2C: (6, -1), 0x2D: (1, -1), 0x2E: (5, -1), 0x2F: (3, -1),
    0x30: (3, -1), 0x31: (0, -1), 0x32: (1, -1), 0x33: (0, -1), 0x34: (1, -1), 0x35: (3, -1),
    0x36: (2, -1), 0x37: (3, -1), 0x38: (1, -1), 0x39: (1, -1), 0x3A: (0, -1), 0x3B: (3, -1),
    0x3C: (1, -1), 0x3D: (0, -1), 0x3E: (0, -1), 0x3F: (1, -1), 0x40: (1, -1), 0x41: (2, -1),
    0x42: (0, -1), 0x43: (1, -1), 0x44: (0, -1), 0x45: (2, -1),
}
SCRIPT_START = 0x9900


def read_dax(path, unpack):
    d = open(path, 'rb').read()
    size = struct.unpack('<H', d[:2])[0]
    blocks = {}
    for k in range(size // 9):
        bid, off, raw, comp = struct.unpack('<BIHH', d[2 + k * 9:11 + k * 9])
        blocks[bid] = unpack(d[2 + size + off:2 + size + off + comp], raw)
    return blocks


def unpack_dos(p, raw):
    o = bytearray()
    i = 0
    while i + 1 < len(p) and len(o) < raw:
        c = p[i] if p[i] < 128 else p[i] - 256
        if c >= 0:
            o += p[i + 1:i + 2 + c]
            i += c + 2
        else:
            o += bytes([p[i + 1]]) * (-c)
            i += 2
    return bytes(o[:raw])


def unpack_pc98(p, raw):
    if p[0] == 0xFF:
        return p[1:1 + raw]
    fill = p[1]
    i = 2
    o = bytearray()
    while i < len(p) and len(o) < raw:
        c = p[i]
        i += 1
        if c < 0x80:
            o += p[i:i + c]
            i += c
        elif not c & 0x40:
            o += bytes([p[i]]) * ((c & 0x3F) + 3)
            i += 1
        else:
            o += bytes([fill]) * ((c & 0x3F) + 2)
    return bytes(o[:raw])


def six_bit(data):
    out = []
    state, last = 1, 0
    for b in data:
        if state == 1:
            c, state = (b >> 2) & 0x3F, 2
        elif state == 2:
            c, state = ((last << 4) | (b >> 4)) & 0x3F, 3
        else:
            c = ((last << 2) | (b >> 6)) & 0x3F
            if c == 0:
                break
            out.append(c)
            c, state = b & 0x3F, 1
        last = b
        if c == 0:
            break
        out.append(c)
    return ''.join(chr(c + 0x40 if c <= 0x1F else c) for c in out)


def operand(d, p, plain):
    t = d[p]
    if t == 0:
        return p + 2, (t, d[p + 1], p)
    if t in (1, 2, 3, 5, 0x81):
        return p + 3, (t, d[p + 1] | d[p + 2] << 8, p)
    if t == 4:
        return p + 5, (t, 0, p)
    if t == 0x80:
        if plain:
            e = d.index(0, p + 1)
            return e + 1, (t, d[p + 1:e], p)
        n = d[p + 1]
        return p + 2 + n, (t, six_bit(d[p + 2:p + 2 + n]), p)
    raise ValueError('operand type %x at %x' % (t, p))


def instruction(d, p, plain):
    op = d[p]
    if op not in OPS:
        return None
    count, dyn = OPS[op]
    q = p + 1
    args = []
    for _ in range(count):
        q, a = operand(d, q, plain)
        args.append(a)
    if dyn >= 0 and args[dyn][0] == 0:
        for _ in range(args[dyn][1]):
            q, a = operand(d, q, plain)
            args.append(a)
    return (p, op, args), q


def code(d, plain):
    """The instructions reachable from the five entry points."""
    seen = {}
    work = [0, 4, 8, 12, 16]
    while work:
        p = work.pop()
        prev = None
        while 0 <= p < len(d) and p not in seen:
            try:
                r = instruction(d, p, plain)
            except (ValueError, IndexError):
                r = None
            if not r:
                break
            ins, q = r
            seen[p] = ins
            op, args = ins[1], ins[2]
            targets = []
            if op in (0x01, 0x02) and args:
                targets.append(args[0][1])
            if op in (0x25, 0x26):
                targets += [a[1] for a in args[2:]]
            for t in targets:
                if isinstance(t, int) and SCRIPT_START <= t < SCRIPT_START + len(d):
                    work.append(t - SCRIPT_START)
            # An IF skips the next instruction: code after a jump that follows
            # an IF is reached too.
            if op in (0x00, 0x01, 0x13, 0x20) and not (prev is not None and 0x16 <= prev <= 0x1B):
                break
            prev = op
            p = q
    return [seen[k] for k in sorted(seen)]


def pair_block(pc98, dos):
    a = code(pc98, True)
    b = code(dos, False)
    sig = lambda ins: (ins[1],) + tuple(x[0] for x in ins[2])
    sm = difflib.SequenceMatcher(None, [sig(x) for x in a], [sig(x) for x in b], autojunk=False)
    out = []
    for tag, i1, i2, j1, j2 in sm.get_opcodes():
        if tag != 'equal':
            continue
        for k in range(i2 - i1):
            for x, y in zip(a[i1 + k][2], b[j1 + k][2]):
                if x[0] == 0x80 and y[1]:
                    out.append((x[2], y[1]))
    total = sum(1 for ins in a for x in ins[2] if x[0] == 0x80 and x[1])
    return out, total


def main():
    if len(sys.argv) < 3:
        print(__doc__)
        sys.exit(1)
    dos_dir, pc98_dir = sys.argv[1], sys.argv[2]
    out_path = sys.argv[3] if len(sys.argv) > 3 else 'poolrad98english.dat'

    dos = {}
    for n in range(1, 9):
        for bid, data in read_dax(os.path.join(dos_dir, 'ECL%d.DAX' % n), unpack_dos).items():
            dos.setdefault(bid, data)
    pc98 = read_dax(os.path.join(pc98_dir, 'ECL.DAX'), unpack_pc98)

    entries = []
    found = total = 0
    for bid in sorted(pc98):
        if bid not in dos:
            continue
        pairs, n = pair_block(pc98[bid][2:], dos[bid][2:])
        found += len(pairs)
        total += n
        entries += [(bid, off, text) for off, text in pairs]

    out = bytearray(b'GB9E' + struct.pack('<HH', 1, len(entries)))
    for bid, off, text in entries:
        raw = text.encode('ascii', 'replace')
        out += struct.pack('<BHH', bid, off, len(raw)) + raw
    open(out_path, 'wb').write(out)
    print('%s: %d of %d script strings (%d bytes)' % (out_path, found, total, len(out)))


if __name__ == '__main__':
    main()
