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

#include "ultima/shared/fmt/towns_text_file.h"

#include "common/config-manager.h"
#include "common/file.h"
#include "common/savefile.h"
#include "common/system.h"
#include "common/textconsole.h"

namespace Ultima {
namespace Shared {

bool TownsTextFile::exists(const Common::String &fileName) {
	return g_system->getSavefileManager()->exists(getSaveName(fileName)) ||
		Common::File::exists(Common::Path(fileName));
}

TownsLoadResult TownsTextFile::open(const Common::String &fileName,
		Common::ScopedPtr<Common::SeekableReadStream> &input) {
	Common::SaveFileManager *saves = g_system->getSavefileManager();
	const Common::String saveName = getSaveName(fileName);
	if (saves->exists(saveName)) {
		input.reset(saves->openForLoading(saveName));
		return input ? TLOAD_OK : TLOAD_DAMAGED;
	}

	Common::File *f = new Common::File();
	if (!f->open(Common::Path(fileName))) {
		delete f;
		return TLOAD_MISSING;
	}
	input.reset(f);
	return TLOAD_OK;
}

Common::String TownsTextFile::getSaveName(const Common::String &fileName) {
	Common::String name = fileName;
	name.toLowercase();
	return ConfMan.getActiveDomainName() + "-" + name;
}

bool TownsTextFile::backUp(const Common::String &fileName) {
	const Common::String name = getSaveName(fileName);
	Common::SaveFileManager *saves = g_system->getSavefileManager();
	if (!saves->exists(name) || saves->copySavefile(name, name + ".bak", false))
		return true;

	warning("TownsTextFile: Could not copy '%s'", fileName.c_str());
	return false;
}

TownsLoadResult TownsTextFile::load(const char *fileName, const char *title) {
	_isDamaged = false;
	const TownsLoadResult result = open(fileName, _input);
	if (result == TLOAD_MISSING)
		return result;

	// The original compares the first two letters
	if (result != TLOAD_OK || _input->readByte() != (byte)title[0] ||
			_input->readByte() != (byte)title[1]) {
		warning("TownsTextFile: '%s' is damaged", fileName);
		_isDamaged = true;
		return TLOAD_DAMAGED;
	}
	_input->readLine();
	return TLOAD_OK;
}

void TownsTextFile::create(const char *title, bool isNulForEmpty) {
	_input.reset();
	_isDamaged = false;
	_isNulForEmpty = isNulForEmpty;
	_output = Common::String(title) + "\r\n";
}

bool TownsTextFile::save(const char *fileName) const {
	// Uncompressed, so that the original can use the file
	Common::ScopedPtr<Common::OutSaveFile> f(
		g_system->getSavefileManager()->openForSaving(getSaveName(fileName), false));
	if (!f)
		return false;

	f->write(_output.c_str(), _output.size());
	f->finalize();
	return !f->err();
}

void TownsTextFile::syncText(const Common::String &name, Common::String &value) {
	if (isSaving())
		writeLine(name, value);
	else
		value = readValue();
}

void TownsTextFile::syncName(const Common::String &name, Common::String &value, uint maxLength) {
	syncText(name, value);
	if (value.size() > maxLength)
		value = Common::String(value.c_str(), maxLength);
}

void TownsTextFile::syncNumber(const Common::String &name, int &value, int digits) {
	if (isSaving())
		writeLine(name, Common::String::format("%0*d", digits, value));
	else
		value = atoi(readValue().c_str());
}

void TownsTextFile::syncLetter(const Common::String &name, int &value) {
	if (isSaving()) {
		const char letter = (char)value;
		writeLine(name, value ? Common::String(&letter, 1) : Common::String());
	} else {
		value = readValue().firstChar();
	}
}

void TownsTextFile::syncIndex(const Common::String &name, int &value) {
	int letter = 'A' + value;
	syncLetter(name, letter);
	value = letter - 'A';
}

void TownsTextFile::syncFlag(const Common::String &name, int &value) {
	if (isSaving())
		writeLine(name, value ? "YES" : "NO");
	else
		value = readValue().firstChar() == 'Y' ? 1 : 0;
}

void TownsTextFile::writeLine(const Common::String &name, const Common::String &value) {
	_output += name + "=";
	if (value.empty() && _isNulForEmpty)
		_output += Common::String("\0", 1);
	_output += value + "\r\n";
}

Common::String TownsTextFile::readValue() {
	// The stream's own readLine() can't handle the NULs of the unused slots
	Common::String value;
	bool isValue = false;
	bool isEnded = false;
	for (;;) {
		const char c = _input->readByte();
		if (_input->eos() || _input->err() || c == '\n')
			break;
		if (c == '\0')
			isEnded = true;
		else if (isValue && !isEnded && c != '\r')
			value += c;
		else if (c == '=')
			isValue = true;
	}
	if (!isValue)
		_isDamaged = true;
	return value;
}

} // namespace Shared
} // namespace Ultima
