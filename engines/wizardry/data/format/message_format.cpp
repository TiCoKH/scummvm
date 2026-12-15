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

#include "wizardry/data/format/message_format.h"
#include "common/endian.h"
#include "common/util.h"
#include "wizardry/resources/files.h"
#include "wizardry/resources/huffman.h"

namespace Wizardry {

enum {
	kHeaderSize = 16,     // of the files of Wizardry I to V
	kHuffmanTableSize = 768
};

bool MessageFormat::open(const char *name, MessageData &messages) const {
	Common::Array<byte> data;
	messages.clear();
	if (!name || !readFile(name, data))
		return false;

	load(data, messages);
	messages.sort();
	return messages.size() > 0;
}

bool MessageFormat::openOriginal(const char *name, const char *huffmanTable, MessageData &messages) {
	if (!huffmanTable)
		return PascalMessageFormat().open(name, messages);

	Common::Array<byte> table;
	messages.clear();
	if (!readFile(huffmanTable, table))
		return false;
	return HuffmanMessageFormat(table).open(name, messages);
}

/**
 * Header: block and byte count of the index, block and byte count of the
 * range table. A range is five words: first id, last id, index of the first
 * id, and two links the game uses for searching. An index entry is the
 * position of a string in words. A string is a length byte and then its
 * bytes, which are scrambled with the message number and the position in
 * the string.
 */
void PascalMessageFormat::load(const Common::Array<byte> &data, MessageData &messages) const {
	if (data.size() < kHeaderSize)
		return;

	const uint indexPos = READ_LE_UINT16(&data[0]) * kFileBlockSize;
	const uint indexCount = READ_LE_UINT16(&data[2]) / 2;
	const uint rangePos = READ_LE_UINT16(&data[4]) * kFileBlockSize;
	const uint rangeBytes = READ_LE_UINT16(&data[6]);

	if (!indexPos || indexPos >= rangePos || rangePos + rangeBytes > data.size() ||
			indexPos + indexCount * 2 > rangePos || !rangeBytes || (rangeBytes % 10))
		return;

	for (uint r = 0; r < rangeBytes / 10; ++r) {
		const byte *range = &data[rangePos + r * 10];
		const uint first = READ_LE_UINT16(range);
		const uint last = READ_LE_UINT16(range + 2);
		const uint base = READ_LE_UINT16(range + 4);
		if (first > last || last - first > 4000)
			continue;

		for (uint id = first; id <= last; ++id) {
			const uint k = base + id - first;
			if (k >= indexCount)
				continue;

			const uint offset = READ_LE_UINT16(&data[indexPos + k * 2]) * 2;
			if (offset >= data.size())
				continue;

			const uint length = MIN<uint>(data[offset], data.size() - offset - 1);
			const uint key = 67 * (id % 51);

			// Built in one go: some messages hold data with zero bytes
			char text[256];
			for (uint j = 0; j < length; ++j)
				text[j] = (char)(data[offset + 1 + j] - key - 23 * (j + 1));
			messages.add(id, Common::String(text, length));
		}
	}
}

/**
 * Header: block and byte count of the index, which has one word per data
 * block: the number of its first message. Messages are packed from the
 * start of each block, each starting on a byte boundary; the first decoded
 * byte is the length. A directory is read backwards from the last byte of
 * the block: the number of runs, then for each run the number of messages
 * and one byte length for each. Between two runs is the gap in message
 * numbers, in one byte, or in two when bit 7 of the first is set. The next
 * run starts at: first id of this run + count - 1 + gap.
 */
void HuffmanMessageFormat::load(const Common::Array<byte> &data, MessageData &messages) const {
	if (data.size() < kHeaderSize || _table.size() < kHuffmanTableSize)
		return;

	const uint indexBlock = READ_LE_UINT16(&data[0]);
	const uint indexCount = READ_LE_UINT16(&data[2]) / 2;
	const uint indexPos = indexBlock * kFileBlockSize;

	if (indexPos + indexCount * 2 > data.size())
		return;

	for (uint block = 0; block < MIN(indexBlock, indexCount); ++block) {
		uint dir = (block + 1) * kFileBlockSize - 1;
		uint pos = block * kFileBlockSize + (block == 0 ? 4 : 0);
		uint id = READ_LE_UINT16(&data[indexPos + block * 2]);

		const uint runs = data[dir--];
		for (uint r = 0; r < runs; ++r) {
			const uint count = data[dir--];

			for (uint i = 0; i < count; ++i) {
				const uint length = data[dir--];

				HuffmanReader reader(&_table[0], &data[0], data.size(), pos);
				// Built in one go: some messages hold data with zero bytes
				char text[256];
				const uint size = reader.symbol();
				for (uint n = 0; n < size && !reader.failed(); ++n)
					text[n] = (char)reader.symbol();
				messages.add(id + i, reader.failed() ? Common::String("?") : Common::String(text, size));

				pos += length;
			}

			if (r + 1 < runs) {
				uint gap = data[dir--];
				if (gap >= 0x80)
					gap = ((gap - 0x80) << 8) | data[dir--];
				id += count - 1 + gap;
			}
		}
	}
}

} // End of namespace Wizardry
