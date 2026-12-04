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

#ifndef WIZARDRY_RESOURCES_HUFFMAN_H
#define WIZARDRY_RESOURCES_HUFFMAN_H

#include "common/scummsys.h"

namespace Wizardry {

/**
 * Decoder for the text and the scenario records of Wizardry IV and V, which
 * the original does in the native driver. The table is three arrays of 256
 * bytes: flags, the branch for a 1 bit and the branch for a 0 bit. Bits are
 * taken from the low end of each byte. Flag bit 0 (for a 1 bit) or bit 1
 * (for a 0 bit) says that the value reached is a decoded byte and not the
 * next node.
 */
class HuffmanReader {
public:
	/**
	 * @param size  Where the data ends
	 * @param pos   Where decoding starts
	 */
	HuffmanReader(const byte *table, const byte *data, uint size, uint pos) :
		_table(table), _data(data), _size(size), _pos(pos) {}

	/** The next decoded byte; 0 when the data runs out, which sets failed() */
	byte symbol();

	bool failed() const { return _failed; }

private:
	const byte *_table;
	const byte *_data;
	uint _size, _pos;
	uint _bits = 0, _bitCount = 0;
	bool _failed = false;
};

inline byte HuffmanReader::symbol() {
	uint node = 0;

	for (int depth = 0; depth < 256; ++depth) {
		if (!_bitCount) {
			if (_pos >= _size)
				break;
			_bits = _data[_pos++];
			_bitCount = 8;
		}

		const bool one = (_bits & 1) != 0;
		_bits >>= 1;
		--_bitCount;

		const bool leaf = (_table[node] & (one ? 1 : 2)) != 0;
		node = _table[(one ? 256 : 512) + node];
		if (leaf)
			return node;
	}

	_failed = true;
	return 0;
}

} // End of namespace Wizardry

#endif
