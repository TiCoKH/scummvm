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

#include "common/endian.h"
#include "wizardry/resources/files.h"
#include "wizardry/resources/mtm_file.h"

namespace Wizardry {

namespace {

/**
 * The packing methods. Each flag bit says whether the next output byte is
 * a new one from the input or the last one again.
 */
class Unpacker {
private:
	const byte *_src;
	const byte *_end;
	Common::Array<byte> &_out;
	byte _last = 0;
	bool _failed = false;

	byte next() {
		if (_src >= _end) {
			_failed = true;
			return 0;
		}
		return *_src++;
	}

public:
	Unpacker(const byte *src, uint size, Common::Array<byte> &out) :
		_src(src), _end(src + size), _out(out) {}

	bool failed() const { return _failed; }

	/** Method 1: a flag byte for every eight bytes */
	void method1(uint count) {
		while (count && !_failed) {
			byte flags = next();
			for (uint i = 0; i < 8 && count; ++i, --count, flags <<= 1) {
				if (flags & 0x80)
					_last = next();
				_out.push_back(_last);
			}
		}
	}

	/**
	 * Method 2: a group byte for every 64 bytes; each of its bits says
	 * whether eight bytes have a flag byte or all repeat the last one
	 */
	void method2(uint count) {
		while (count && !_failed) {
			byte groups = next();
			for (uint g = 0; g < 8 && count; ++g, groups <<= 1) {
				const uint n = MIN<uint>(8, count);
				count -= n;
				if (groups & 0x80) {
					byte flags = next();
					for (uint i = 0; i < n; ++i, flags <<= 1) {
						if (flags & 0x80)
							_last = next();
						_out.push_back(_last);
					}
				} else {
					for (uint i = 0; i < n; ++i)
						_out.push_back(_last);
				}
			}
		}
	}

	/**
	 * Method 3: method 2 on two 64-byte halves, interleaved byte by byte;
	 * plain method 2 when fewer than 128 bytes remain
	 */
	void method3(uint count) {
		Common::Array<byte> halves;
		while (count && !_failed) {
			if (count < 128) {
				method2(count);
				return;
			}
			const uint start = _out.size();
			method2(64);
			method2(64);
			if (_failed)
				return;
			halves.resize(128);
			for (uint i = 0; i < 64; ++i) {
				halves[2 * i] = _out[start + i];
				halves[2 * i + 1] = _out[start + 64 + i];
			}
			for (uint i = 0; i < 128; ++i)
				_out[start + i] = halves[i];
			count -= 128;
		}
	}
};

} // End of anonymous namespace

bool MtmFile::open(const char *name) {
	_entries.clear();
	if (!readFile(name, _data))
		return false;

	// A dword of size (24 bits) and method; then, for a packed entry, the
	// packed size. An entry of size 0 ends the pack.
	uint pos = 0;
	while (pos + 8 <= _data.size()) {
		Entry e;
		e.size = READ_LE_UINT32(&_data[pos]) & 0xffffff;
		e.method = _data[pos + 3];
		if (e.method == 0) {
			e.offset = pos + 4;
			e.packed = e.size;
		} else {
			e.offset = pos + 8;
			e.packed = READ_LE_UINT32(&_data[pos + 4]);
		}
		if (!e.size || !e.packed || e.offset + e.packed > _data.size())
			break;

		_entries.push_back(e);
		pos = (e.offset + e.packed + 3) & ~3;
	}

	return !_entries.empty();
}

bool MtmFile::entry(uint index, Common::Array<byte> &out) const {
	out.clear();
	if (index >= _entries.size())
		return false;

	const Entry &e = _entries[index];
	const byte *src = &_data[e.offset];
	if (e.method == 0) {
		out.resize(e.size);
		memcpy(&out[0], src, e.size);
		return true;
	}

	out.reserve(e.size);
	Unpacker unpacker(src, e.packed, out);
	switch (e.method) {
	case 1:
		unpacker.method1(e.size);
		break;
	case 2:
		unpacker.method2(e.size);
		break;
	case 3:
		unpacker.method3(e.size);
		break;
	default:
		return false;
	}

	return !unpacker.failed() && out.size() == e.size;
}

} // End of namespace Wizardry
