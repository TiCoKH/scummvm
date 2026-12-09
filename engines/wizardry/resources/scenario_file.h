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

#ifndef WIZARDRY_RESOURCES_SCENARIO_FILE_H
#define WIZARDRY_RESOURCES_SCENARIO_FILE_H

#include "common/array.h"
#include "common/str.h"

namespace Wizardry {

enum RecordType {
	kRecordHeader,
	kRecordMaze,
	kRecordMonster,
	kRecordReward,
	kRecordItem,
	kRecordCharacter,   ///< Wizardry V: in PLAYER.DATA, not in this file
	kRecordPerson,      ///< Wizardry V: the people met, 20 records of 512 bytes
	kRecordExperience,
	kRecordMazeExtra,   ///< Wizardry V only: the second part of a level
	kRecordTypeCount
};

/**
 * A table of contents and records of eight types, nine in Wizardry V.
 * I to III pack records into pairs of blocks. IV and V store them one after the
 * other and compress monsters, items and IV's characters
 */
class ScenarioFile {
public:
	/** The records of the Llylgamyn Saga */
	enum {
		kSagaLevelSize = 928,
		kSagaMonsterSize = 78,
		kSagaRewardSize = 148,
		kSagaItemSize = 30,
		kSagaCharacterSize = 176,
		kSagaExperienceSize = 624
	};

	/** The records of New Age of Llylgamyn */
	enum {
		kNewAgeLevelSize = 1620,
		kNewAgeMonsterSize = 78,
		kNewAgeItemSize = 40,
		kNewAgeCharacterSize = 144,
		kNewAgeExperienceSize = 624,
		kNewAgeLevel5Size = 1624,
		kNewAgeSquares5Size = 768,
		kNewAgeReward5Size = 128,
		kNewAgeItem5Size = 44,
		kNewAgePerson5Size = 382,
		kNewAgeCharacter5Size = 212,
		kNewAgeSpell5Size = 4
	};

	struct Type {
		uint16 perPair;      ///< records in two blocks
		uint16 count;        ///< number of records
		uint16 third;        ///< IBM-PC: record size. Japanese releases: blocks used.
		uint16 firstBlock;
		uint16 recordSize;   ///< bytes from one record to the next, or of a decoded one
	};

private:
	Common::Array<byte> _data;
	Common::String _title;
	Type _types[kRecordTypeCount];
	Common::Array<byte> _unpacked[kRecordTypeCount];
	bool _contiguous = false;   ///< records may cross from one pair into the next
	struct Section {
		uint start;
		uint size;
	};
	Common::Array<Section> _sections;   ///< Saga and New Age
	Common::Array<uint16> _monsterHistory, _itemHistory;
	Common::Array<byte> _monsterPictures, _itemPictures;

	bool unpack(const char *huffmanTable);
	void setUnpackedType(RecordType type, uint count, uint recordSize);

public:
	/** @p huffmanTable is nullptr where the records are not compressed */
	bool open(const char *name, const char *huffmanTable = nullptr, bool wizardry5 = false);

	/** WIZ.DAT of the PlayStation Llylgamyn Saga */
	bool openSaga(const char *name);

	/** WIZ.DAT of New Age of Llylgamyn */
	bool openNewAge(const char *name, bool wizardry5);

	const Common::String &title() const { return _title; }

	const Type &type(RecordType t) const { return _types[t]; }

	/** Llylgamyn Saga: the museum's counts a new game starts with */
	const Common::Array<uint16> &monsterHistory() const { return _monsterHistory; }
	const Common::Array<uint16> &itemHistory() const { return _itemHistory; }

	/** Llylgamyn Saga: the number of a colour picture, -1 for none */
	int monsterPicture(uint id) const { return id < _monsterPictures.size() ? _monsterPictures[id] : -1; }
	int itemPicture(uint id) const { return id < _itemPictures.size() ? _itemPictures[id] : -1; }

	const byte *record(RecordType t, uint index) const;

	/** Bytes of the file as it is, or nullptr past its end */
	const byte *bytes(uint offset, uint size) const;

	/**
	 * Saga and New Age: the payload of a section after its count, or
	 * nullptr if there is no such section
	 * @param size  Bytes after the count
	 */
	const byte *section(uint index, uint &count, uint &size) const;
};

} // End of namespace Wizardry

#endif
