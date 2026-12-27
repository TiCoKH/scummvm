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

	bool unpack(const char *huffmanTable);

public:
	/** @p huffmanTable is nullptr where the records are not compressed */
	bool open(const char *name, const char *huffmanTable = nullptr, bool wizardry5 = false);

	const Common::String &title() const { return _title; }

	const Type &type(RecordType t) const { return _types[t]; }

	const byte *record(RecordType t, uint index) const;

	/** Bytes of the file as it is, or nullptr past its end */
	const byte *bytes(uint offset, uint size) const;
};

} // End of namespace Wizardry

#endif
