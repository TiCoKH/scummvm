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
#include "common/hashmap.h"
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

	const uint indexPos = READ_LE_UINT16(&data[0]) * BLOCK_SIZE;
	const uint indexCount = READ_LE_UINT16(&data[2]) / 2;
	const uint rangePos = READ_LE_UINT16(&data[4]) * BLOCK_SIZE;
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
	const uint indexPos = indexBlock * BLOCK_SIZE;

	if (indexPos + indexCount * 2 > data.size())
		return;

	for (uint block = 0; block < MIN(indexBlock, indexCount); ++block) {
		uint dir = (block + 1) * BLOCK_SIZE - 1;
		uint pos = block * BLOCK_SIZE + (block == 0 ? 4 : 0);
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

namespace {

enum {
	kDbsBlocks = 12,
	kDbsChains = 9,
	kDbsHeader = 28,   // length, first and last id, eight chain offsets
	kDbsKey = 0xaa,    // every byte is XORed with it; it also marks a copy
	kDbsEnd = 0xff
};

/**
 * An entry: a length byte, its id word and its bytes. 0xAA and a word copy
 * (bits 0-4) + 4 bytes from (bits 5-15) bytes before the entry. The result
 * is XORed with 0xAA.
 */
bool decodeDbs(const Common::Array<byte> &data, uint pos, Common::Array<byte> &out) {
	out.clear();
	const uint length = data[pos];
	uint src = pos + 3;
	for (uint k = 0; k < length;) {
		if (src >= data.size())
			return false;
		if (data[src] != kDbsKey) {
			out.push_back(data[src++] ^ kDbsKey);
			++k;
			continue;
		}
		if (src + 2 >= data.size())
			return false;
		const uint v = READ_LE_UINT16(&data[src + 1]);
		const uint count = (v & 0x1f) + 4, back = v >> 5;
		if (back > pos || pos - back + count > data.size())
			return false;
		for (uint i = 0; i < count; ++i)
			out.push_back(data[pos - back + i] ^ kDbsKey);
		src += 3;
		k += 3;
	}
	return true;
}

/**
 * Drops what the engine has no use for: colour changes (@ and a digit),
 * the pause mark @@, and the page ($) and centring (<) marks in front
 */
Common::String cleanDbs(const Common::Array<byte> &text) {
	Common::String out;
	for (uint i = 0; i < text.size(); ++i) {
		const byte b = text[i];
		if (b >= 0x80 && i + 1 < text.size()) {
			out += (char)b;
			out += (char)text[++i];
		} else if (b == '@' && i + 1 < text.size() && (text[i + 1] == '@' || Common::isDigit(text[i + 1]))) {
			++i;
		} else if (out.empty() && (b == '$' || b == '<')) {
			continue;
		} else {
			out += (char)b;
		}
	}
	return out;
}

bool isJapanese(const Common::Array<byte> &text) {
	for (uint i = 0; i < text.size(); ++i) {
		if (text[i] >= 0x80)
			return true;
	}
	return false;
}

} // End of anonymous namespace

/**
 * Twelve blocks, each a dword length and a header, then entries in chains
 * that end with 0xFF. The English blocks repeat the ids of Japanese ones:
 * names of monsters, items and spells, and the signs in the maze.
 */
void DbsMessageFormat::load(const Common::Array<byte> &data, MessageData &messages) const {
	struct Text {
		uint id;
		uint block;
		Common::String text;
	};
	Common::Array<Text> texts;
	Common::HashMap<uint, bool> seen;
	bool englishBlock[kDbsBlocks] = {};

	uint blockPos = 0;
	for (uint block = 0; block < kDbsBlocks && blockPos + kDbsHeader <= data.size(); ++block) {
		const uint blockEnd = MIN<uint>(data.size(), blockPos + 4 + READ_LE_UINT32(&data[blockPos]));
		uint ascii = 0, japanese = 0;
		Common::Array<byte> text;

		for (uint chain = 0; chain < kDbsChains; ++chain) {
			uint pos = blockPos + kDbsHeader;
			if (chain > 0)
				pos += READ_LE_UINT16(&data[blockPos + 12 + (chain - 1) * 2]);
			// Chains may share their ends; a seen entry ends this one
			while (pos + 3 <= blockEnd && data[pos] != kDbsEnd) {
				if (seen.contains(pos) || !decodeDbs(data, pos, text))
					break;
				seen[pos] = true;

				Text t;
				t.id = READ_LE_UINT16(&data[pos + 1]);
				t.block = block;
				t.text = cleanDbs(text);
				texts.push_back(t);
				if (isJapanese(text))
					++japanese;
				else if (!t.text.empty())
					++ascii;
				pos += 3 + data[pos];
			}
		}

		englishBlock[block] = ascii > 0 && japanese * 20 <= ascii;
		blockPos = blockEnd;
	}

	// The first text of the wanted language for each id, else the first
	Common::HashMap<uint, uint> index;
	Common::Array<Text> chosen;
	Common::Array<bool> wanted;
	for (uint i = 0; i < texts.size(); ++i) {
		const Text &t = texts[i];
		const bool isWanted = englishBlock[t.block] == _english;
		if (!index.contains(t.id)) {
			index[t.id] = chosen.size();
			chosen.push_back(t);
			wanted.push_back(isWanted);
		} else if (isWanted && !wanted[index[t.id]] && !t.text.empty()) {
			chosen[index[t.id]].text = t.text;
			wanted[index[t.id]] = true;
		}
	}
	for (uint i = 0; i < chosen.size(); ++i)
		messages.add(chosen[i].id, chosen[i].text);
}

} // End of namespace Wizardry
