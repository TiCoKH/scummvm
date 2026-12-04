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

#include "common/savefile.h"
#include "common/system.h"
#include "wizardry/game/transfer.h"

namespace Wizardry {

const char *const TransferFile::FILE_NAME = "wizardry-tomove.dat";

namespace {

enum {
	kVersion = 1
};

const char MAGIC[4] = { 'W', 'Z', 'M', 'V' };

} // End of anonymous namespace

bool TransferFile::load() {
	_entries.clear();

	Common::SaveFileManager *saves = g_system->getSavefileManager();
	if (!saves->exists(FILE_NAME))
		return true;

	Common::InSaveFile *in = saves->openForLoading(FILE_NAME);
	if (!in)
		return false;

	char magic[4];
	bool ok = in->read(magic, 4) == 4 && !memcmp(magic, MAGIC, 4);
	const uint version = ok ? in->readUint16LE() : 0;
	const uint count = ok ? in->readUint16LE() : 0;
	ok = ok && version == kVersion && count <= kMaxEntries;

	for (uint i = 0; ok && i < count; ++i) {
		Entry e;
		e.game = in->readByte();
		in->readByte();
		byte record[Character::kRecordSize];
		ok = in->read(record, sizeof(record)) == sizeof(record);
		e.character.load(record);
		_entries.push_back(e);
	}

	ok = ok && !in->err();
	delete in;
	if (!ok)
		_entries.clear();
	return ok;
}

bool TransferFile::save() const {
	Common::SaveFileManager *saves = g_system->getSavefileManager();
	if (_entries.empty())
		return !saves->exists(FILE_NAME) || saves->removeSavefile(FILE_NAME);

	// Not compressed, so that it can be copied by hand between save folders
	Common::OutSaveFile *out = saves->openForSaving(FILE_NAME, false);
	if (!out)
		return false;

	out->write(MAGIC, 4);
	out->writeUint16LE(kVersion);
	out->writeUint16LE(_entries.size());
	for (const Entry &e : _entries) {
		Character c = e.character;
		byte record[Character::kRecordSize];
		c.save(record);
		out->writeByte(e.game);
		out->writeByte(0);
		out->write(record, sizeof(record));
	}

	out->finalize();
	const bool ok = !out->err();
	delete out;
	return ok;
}

} // End of namespace Wizardry
