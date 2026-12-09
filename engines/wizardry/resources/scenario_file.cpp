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
	const uint ARRAYS = 0x2A;
	const uint types = wizardry5 ? kRecordTypeCount : kRecordMazeExtra;

	_title.clear();
	for (Type &t : _types)
		t = Type();
	for (Common::Array<byte> &u : _unpacked)
		u.clear();
	_contiguous = wizardry5;

	if (!name || !readFile(name, _data) || _data.size() < ARRAYS + 4 * 2 * types)
		return false;
	if (_data[0] < 5 || _data[0] > 40)
		return false;

	for (uint i = 0; i < types; ++i) {
		Type &t = _types[i];
		t.perPair = READ_LE_UINT16(&_data[ARRAYS + i * 2]);
		t.count = READ_LE_UINT16(&_data[ARRAYS + types * 2 + i * 2]);
		t.third = READ_LE_UINT16(&_data[ARRAYS + types * 4 + i * 2]);
		t.firstBlock = READ_LE_UINT16(&_data[ARRAYS + types * 6 + i * 2]);

		if (!t.perPair || t.perPair > 64)
			return false;

		if (wizardry5) {
			// The size is given; the characters lie outside the file
			// (their first block is negative), in PLAYER.DATA
			if (!t.third || (uint)t.third * t.perPair > 2 * BLOCK_SIZE)
				return false;
			t.recordSize = t.third;
			continue;
		}
		if (t.firstBlock * BLOCK_SIZE > _data.size())
			return false;

		// The IBM-PC releases, and II and III everywhere, store the record
		// size in the third word. In Wizardry I on the Japanese machines it
		// is a number of blocks, and the records are those of the Apple II
		// original, where items and monsters carry their names in front;
		// their sizes are known.
		static const uint16 APPLE_SIZES[kRecordTypeCount] = { 0, 894, 158, 168, 78, 208, 0, 0 };
		t.recordSize = 2 * BLOCK_SIZE / t.perPair;
		if (t.third && t.third <= t.recordSize && (uint)t.third * t.perPair > 2 * BLOCK_SIZE - t.third)
			t.recordSize = t.third;
		else if (i < ARRAYSIZE(APPLE_SIZES) && APPLE_SIZES[i] && APPLE_SIZES[i] * t.perPair <= 2 * BLOCK_SIZE)
			t.recordSize = APPLE_SIZES[i];
	}

	if (huffmanTable && !unpack(huffmanTable))
		return false;

	_title = Common::String((const char *)&_data[1], _data[0]);
	return true;
}

bool ScenarioFile::openSaga(const char *name) {
	enum {
		kSectionLevels,
		kSectionMonsters,
		kSectionRewards,
		kSectionItems,
		kSectionRoster,
		kSectionExperience,
		kSectionItemPictures,
		kSectionMonsterPictures,
		kSectionUnknown,
		kSectionMonsterHistory,
		kSectionItemHistory,
		kSectionsUsed
	};

	_title.clear();
	_monsterHistory.clear();
	_itemHistory.clear();
	_monsterPictures.clear();
	_itemPictures.clear();
	_sections.clear();
	for (Type &t : _types)
		t = Type();
	for (Common::Array<byte> &u : _unpacked)
		u.clear();
	_contiguous = false;

	if (!name || !readFile(name, _data))
		return false;

	// Sections: a dword length, then the payload, which starts with a count
	uint start[kSectionsUsed], size[kSectionsUsed];
	uint pos = 0;
	for (uint i = 0; i < kSectionsUsed; ++i) {
		if (pos + 8 > _data.size())
			return false;
		size[i] = READ_LE_UINT32(&_data[pos]);
		start[i] = pos + 4;
		if (size[i] < 4 || start[i] + size[i] > _data.size())
			return false;
		pos = start[i] + size[i];
	}

	// The records are kept as they are; SagaFormat reads them
	struct Section {
		RecordType type;
		uint section;
		uint recordSize;
	};
	static const Section SECTIONS[] = {
		{ kRecordMaze, kSectionLevels, kSagaLevelSize },
		{ kRecordMonster, kSectionMonsters, kSagaMonsterSize },
		{ kRecordReward, kSectionRewards, kSagaRewardSize },
		{ kRecordItem, kSectionItems, kSagaItemSize },
		{ kRecordCharacter, kSectionRoster, kSagaCharacterSize }
	};

	for (const Section &s : SECTIONS) {
		const uint count = READ_LE_UINT32(&_data[start[s.section]]);
		if (!count || 4 + count * s.recordSize > size[s.section])
			return false;
		const byte *first = &_data[start[s.section] + 4];
		_unpacked[s.type] = Common::Array<byte>(first, count * s.recordSize);
		setUnpackedType(s.type, count, s.recordSize);
	}

	// The experience table is as in the original, after its count of classes
	if (size[kSectionExperience] < 4 + kSagaExperienceSize)
		return false;
	_unpacked[kRecordExperience] = Common::Array<byte>(&_data[start[kSectionExperience] + 4], kSagaExperienceSize);
	setUnpackedType(kRecordExperience, 1, kSagaExperienceSize);

	// The pictures of the items, then of the monsters, a byte each after a
	// count. The monsters' list has more at its start, for others.
	for (int p = 0; p < 2; ++p) {
		const uint section = p ? kSectionMonsterPictures : kSectionItemPictures;
		const uint wanted = _types[p ? kRecordMonster : kRecordItem].count;
		const uint count = READ_LE_UINT32(&_data[start[section]]);
		if (count < wanted || 4 + count > size[section])
			return false;
		Common::Array<byte> &pictures = p ? _monsterPictures : _itemPictures;
		pictures.resize(wanted);
		memcpy(&pictures[0], &_data[start[section] + 4 + count - wanted], wanted);
	}

	// What the museum starts with: a count, then a word for each
	for (int h = 0; h < 2; ++h) {
		const uint section = h ? kSectionItemHistory : kSectionMonsterHistory;
		Common::Array<uint16> &history = h ? _itemHistory : _monsterHistory;
		const uint count = READ_LE_UINT32(&_data[start[section]]);
		if (4 + count * 2 > size[section])
			return false;
		history.resize(count);
		for (uint i = 0; i < count; ++i)
			history[i] = READ_LE_UINT16(&_data[start[section] + 4 + i * 2]);
	}

	return true;
}

bool ScenarioFile::openNewAge(const char *name, bool wizardry5) {
	enum {
		kSectionLevels = 0,
		kSectionMonsters = 1,
		kSectionRewards = 2,
		kSectionItems = 3,
		kSectionAdventurers = 4,
		kSectionExperience = 5,
		kSectionSpells = 13,
		kSectionPeople = 15,
		kSectionSquares = 16,
		kMostSections = 17
	};

	_title.clear();
	_monsterHistory.clear();
	_itemHistory.clear();
	_monsterPictures.clear();
	_itemPictures.clear();
	_sections.clear();
	for (Type &t : _types)
		t = Type();
	for (Common::Array<byte> &u : _unpacked)
		u.clear();
	_contiguous = false;

	if (!name || !readFile(name, _data))
		return false;

	// Sections as in the Saga: a dword length, then the payload, which
	// starts with a count. Wizardry IV has no rewards.
	const uint sections = wizardry5 ? (uint)kMostSections : (uint)kSectionExperience + 1;
	uint pos = 0;
	for (uint i = 0; i < sections; ++i) {
		if (pos + 8 > _data.size())
			return false;
		Section s;
		s.size = READ_LE_UINT32(&_data[pos]);
		s.start = pos + 4;
		if (s.size < 4 || s.start + s.size > _data.size())
			return false;
		_sections.push_back(s);
		pos = s.start + s.size;
	}

	// The records are kept as they are; NewAgeFormat reads them
	struct Records {
		RecordType type;
		uint section;
		uint recordSize;
	};
	static const Records RECORDS_IV[] = {
		{ kRecordMaze, kSectionLevels, kNewAgeLevelSize },
		{ kRecordMonster, kSectionMonsters, kNewAgeMonsterSize },
		{ kRecordItem, kSectionItems, kNewAgeItemSize },
		{ kRecordCharacter, kSectionAdventurers, kNewAgeCharacterSize },
		{ kRecordExperience, kSectionExperience, kNewAgeExperienceSize }
	};
	static const Records RECORDS_V[] = {
		{ kRecordMaze, kSectionLevels, kNewAgeLevel5Size },
		{ kRecordMazeExtra, kSectionSquares, kNewAgeSquares5Size },
		{ kRecordMonster, kSectionMonsters, kNewAgeMonsterSize },
		{ kRecordReward, kSectionRewards, kNewAgeReward5Size },
		{ kRecordItem, kSectionItems, kNewAgeItem5Size },
		{ kRecordCharacter, kSectionAdventurers, kNewAgeCharacter5Size },
		{ kRecordPerson, kSectionPeople, kNewAgePerson5Size },
		{ kRecordHeader, kSectionSpells, kNewAgeSpell5Size },
		{ kRecordExperience, kSectionExperience, kNewAgeExperienceSize }
	};

	const Records *list = wizardry5 ? RECORDS_V : RECORDS_IV;
	const uint listSize = wizardry5 ? ARRAYSIZE(RECORDS_V) : ARRAYSIZE(RECORDS_IV);
	for (uint n = 0; n < listSize; ++n) {
		const Records &r = list[n];
		// The experience table is one record after its count of classes
		const uint count = (r.type == kRecordExperience) ? 1 : READ_LE_UINT32(&_data[_sections[r.section].start]);
		if (!count || 4 + count * r.recordSize > _sections[r.section].size)
			return false;
		_unpacked[r.type] = Common::Array<byte>(&_data[_sections[r.section].start + 4], count * r.recordSize);
		setUnpackedType(r.type, count, r.recordSize);
	}

	// A level is two records, as in DRAGON.DATA
	if (wizardry5 && _types[kRecordMaze].count != _types[kRecordMazeExtra].count)
		return false;

	return true;
}

void ScenarioFile::setUnpackedType(RecordType type, uint count, uint recordSize) {
	Type &t = _types[type];
	t.perPair = 1;
	t.count = count;
	t.recordSize = recordSize;
}

bool ScenarioFile::unpack(const char *huffmanTable) {
	Common::Array<byte> table;
	if (!readFile(huffmanTable, table) || table.size() < 768)
		return false;

	// The maze levels and the experience table are not compressed
	static const RecordType PACKED[] = { kRecordMonster, kRecordReward, kRecordItem, kRecordCharacter };
	for (RecordType t : PACKED) {
		Type &type = _types[t];
		Common::Array<byte> &out = _unpacked[t];
		uint unpackedSize = 0;

		// Wizardry V's characters are in another file
		if (_contiguous && (uint)type.firstBlock * BLOCK_SIZE >= _data.size())
			continue;

		// Each record starts with its decoded length
		for (uint i = 0; i < type.count; ++i) {
			const uint offset = type.firstBlock * BLOCK_SIZE + i * type.recordSize;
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

	const uint offset = _contiguous ? type.firstBlock * BLOCK_SIZE + index * type.recordSize :
		(type.firstBlock + 2 * (index / type.perPair)) * BLOCK_SIZE + (index % type.perPair) * type.recordSize;
	if (offset + type.recordSize > _data.size())
		return nullptr;

	return &_data[offset];
}

const byte *ScenarioFile::bytes(uint offset, uint size) const {
	return offset + size <= _data.size() ? &_data[offset] : nullptr;
}

const byte *ScenarioFile::section(uint index, uint &count, uint &size) const {
	if (index >= _sections.size())
		return nullptr;
	const Section &s = _sections[index];
	count = READ_LE_UINT32(&_data[s.start]);
	size = s.size - 4;
	return &_data[s.start + 4];
}

} // End of namespace Wizardry
