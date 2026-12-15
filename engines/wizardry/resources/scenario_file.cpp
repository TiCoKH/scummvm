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
#include "wizardry/resources/huffman.h"
#include "wizardry/resources/scenario_file.h"

namespace Wizardry {

bool ScenarioFile::open(const char *name, const char *huffmanTable, bool wizardry5) {
	// The title is a Pascal string of up to 40 characters. Then come four
	// arrays with one word for each record type.
	const uint kArrays = 0x2A;
	const uint types = wizardry5 ? kRecordTypeCount : kRecordMazeExtra;

	_title.clear();
	for (Type &t : _types)
		t = Type();
	for (Common::Array<byte> &u : _unpacked)
		u.clear();
	_contiguous = wizardry5;

	if (!name || !readFile(name, _data) || _data.size() < kArrays + 4 * 2 * types)
		return false;
	if (_data[0] < 5 || _data[0] > 40)
		return false;

	for (uint i = 0; i < types; ++i) {
		Type &t = _types[i];
		t.perPair = READ_LE_UINT16(&_data[kArrays + i * 2]);
		t.count = READ_LE_UINT16(&_data[kArrays + types * 2 + i * 2]);
		t.third = READ_LE_UINT16(&_data[kArrays + types * 4 + i * 2]);
		t.firstBlock = READ_LE_UINT16(&_data[kArrays + types * 6 + i * 2]);

		if (!t.perPair || t.perPair > 64)
			return false;

		if (wizardry5) {
			// The size is given; the characters lie outside the file
			// (their first block is negative), in PLAYER.DATA
			if (!t.third || (uint)t.third * t.perPair > 2 * kFileBlockSize)
				return false;
			t.recordSize = t.third;
			continue;
		}
		if (t.firstBlock * kFileBlockSize > _data.size())
			return false;

		// The IBM-PC releases, and II and III everywhere, store the record
		// size in the third word. In Wizardry I on the Japanese machines it
		// is a number of blocks, and the records are those of the Apple II
		// original, where items and monsters carry their names in front;
		// their sizes are known.
		static const uint16 kAppleSizes[kRecordTypeCount] = { 0, 894, 158, 168, 78, 208, 0, 0 };
		t.recordSize = 2 * kFileBlockSize / t.perPair;
		if (t.third && t.third <= t.recordSize && (uint)t.third * t.perPair > 2 * kFileBlockSize - t.third)
			t.recordSize = t.third;
		else if (i < ARRAYSIZE(kAppleSizes) && kAppleSizes[i] && kAppleSizes[i] * t.perPair <= 2 * kFileBlockSize)
			t.recordSize = kAppleSizes[i];
	}

	if (huffmanTable && !unpack(huffmanTable))
		return false;

	_title = Common::String((const char *)&_data[1], _data[0]);
	return true;
}

bool ScenarioFile::unpack(const char *huffmanTable) {
	Common::Array<byte> table;
	if (!readFile(huffmanTable, table) || table.size() < 768)
		return false;

	// The maze levels and the experience table are not compressed
	static const RecordType kPacked[] = { kRecordMonster, kRecordReward, kRecordItem, kRecordCharacter };
	for (RecordType t : kPacked) {
		Type &type = _types[t];
		Common::Array<byte> &out = _unpacked[t];
		uint unpackedSize = 0;

		// Wizardry V's characters are in another file
		if (_contiguous && (uint)type.firstBlock * kFileBlockSize >= _data.size())
			continue;

		// Each record starts with its decoded length
		for (uint i = 0; i < type.count; ++i) {
			const uint offset = type.firstBlock * kFileBlockSize + i * type.recordSize;
			const uint end = offset + type.recordSize;
			if (end > _data.size())
				return false;

			HuffmanReader reader(&table[0], &_data[0], end, offset);
			const uint size = reader.symbol();
			if (i == 0)
				unpackedSize = size;
			if (reader.failed() || !size || size != unpackedSize)
				return false;
			for (uint n = 0; n < size; ++n)
				out.push_back(reader.symbol());
			if (reader.failed())
				return false;
		}

		if (unpackedSize)
			type.recordSize = unpackedSize;
	}

	return true;
}

const byte *ScenarioFile::record(RecordType t, uint index) const {
	const Type &type = _types[t];
	if (!type.perPair || index >= type.count)
		return nullptr;
	if (!_unpacked[t].empty())
		return &_unpacked[t][index * type.recordSize];

	const uint offset = _contiguous ? type.firstBlock * kFileBlockSize + index * type.recordSize :
		(type.firstBlock + 2 * (index / type.perPair)) * kFileBlockSize + (index % type.perPair) * type.recordSize;
	if (offset + type.recordSize > _data.size())
		return nullptr;

	return &_data[offset];
}

const byte *ScenarioFile::bytes(uint offset, uint size) const {
	return offset + size <= _data.size() ? &_data[offset] : nullptr;
}

} // End of namespace Wizardry
