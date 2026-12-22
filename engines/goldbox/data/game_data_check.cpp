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

#include "goldbox/data/game_data_check.h"
#include "common/algorithm.h"
#include "common/array.h"
#include "common/platform.h"
#include "common/ptr.h"
#include "common/stream.h"
#include "common/util.h"
#include "goldbox/data/daxblock.h"
#include "goldbox/data/daxheadercontainer.h"
#include "goldbox/data/format/dax_format.h"
#include "goldbox/data/picture_format.h"
#include "goldbox/ecl/script_format.h"

namespace Goldbox {
namespace Data {

namespace {

const uint kGeoSize = 1026;
const uint kEffectSize = 9;
const uint8 kFontBlock = 201;

// Families without pictures whose layout is not checked.
const char *const kDataFamilies[] = {
	"ITEM", "LUCK", "MIDI", "MONITM", "MONWIZ", "MUSIC", "SOUND", "ZOUNDS"
};

// Picture families that also hold other records.
const char *const kMixedFamilies[] = { "BORD", "SHIPS" };

template<uint N>
bool contains(const char *const (&names)[N], const Common::String &name) {
	for (uint i = 0; i < N; ++i) {
		if (name == names[i])
			return true;
	}
	return false;
}

/** "MON1CHA.DAX" -> "MONCHA", "8X8D5.DAX" -> "8X8D". */
Common::String familyOf(const Common::String &fileName) {
	if (fileName.hasPrefix("8X8D"))
		return "8X8D";
	Common::String family;
	for (uint i = 0; i < fileName.size() && fileName[i] != '.'; ++i) {
		if (!Common::isDigit(fileName[i]))
			family += fileName[i];
	}
	return family;
}

bool byName(const Common::FSNode &a, const Common::FSNode &b) {
	return a.getFileName().compareToIgnoreCase(b.getFileName()) < 0;
}

class GameDataCheck {
public:
	explicit GameDataCheck(const Common::String &gameId) :
		_format(DaxFormat::create(Common::kPlatformDOS)),
		_hasScripts(ECL::getScriptFormat(gameId, _scriptFormat)) {}

	void checkFile(const Common::FSNode &node);
	bool finish(Common::StringArray &report) const;

private:
	struct Kind {
		Common::String name;
		uint count;
	};

	struct Family {
		Common::String name;
		uint files;
		uint blocks;
		Common::Array<Kind> kinds;
	};

	Common::ScopedPtr<DaxFormat> _format;
	ECL::ScriptFormat _scriptFormat;
	bool _hasScripts;
	Common::Array<Family> _families;
	Common::StringArray _problems;
	uint _blocks = 0;
	uint _scripts = 0;
	uint _instructions = 0;
	uint _dataTables = 0;
	uint _characterSize = 0;

	Common::String _fileName;
	uint _blockId = 0;

	Family &findFamily(const Common::String &name);
	void problem(const Common::String &text);
	Common::String checkBlock(const Common::String &family,
		const Common::Array<uint8> &data);
	void checkScriptBlock(const Common::Array<uint8> &data);
};

GameDataCheck::Family &GameDataCheck::findFamily(const Common::String &name) {
	for (uint i = 0; i < _families.size(); ++i) {
		if (_families[i].name == name)
			return _families[i];
	}
	Family family;
	family.name = name;
	family.files = 0;
	family.blocks = 0;
	_families.push_back(family);
	return _families.back();
}

void GameDataCheck::problem(const Common::String &text) {
	_problems.push_back(Common::String::format("%s block %u: %s",
		_fileName.c_str(), _blockId, text.c_str()));
}

void GameDataCheck::checkFile(const Common::FSNode &node) {
	_fileName = node.getFileName();
	_fileName.toUppercase();
	Family &family = findFamily(familyOf(_fileName));
	++family.files;

	Common::ScopedPtr<Common::SeekableReadStream> stream(node.createReadStream());
	if (!stream || stream->size() < 2) {
		_problems.push_back(_fileName + ": can't be read");
		return;
	}

	DaxHeaderContainer headers;
	_format->parseHeaders(*stream, headers);
	for (const DaxHeader &header : headers.getHeaders()) {
		_blockId = header.id;
		++family.blocks;
		++_blocks;

		Common::Array<uint8> packed(header.compSize);
		if (!stream->seek(headers.getFileDataOffset() + header.offset)
				|| stream->read(packed.data(), header.compSize) != header.compSize) {
			problem("cut short");
			continue;
		}
		Common::Array<uint8> data;
		if (header.rawSize == 0) {
			data = packed;
		} else {
			data.resize(header.rawSize);
			if (!_format->unpack(packed, data)) {
				problem("does not unpack");
				continue;
			}
		}

		const Common::String name = checkBlock(family.name, data);
		uint kind = 0;
		while (kind < family.kinds.size() && family.kinds[kind].name != name)
			++kind;
		if (kind == family.kinds.size()) {
			const Kind added = { name, 0 };
			family.kinds.push_back(added);
		}
		++family.kinds[kind].count;
	}
}

Common::String GameDataCheck::checkBlock(const Common::String &family,
		const Common::Array<uint8> &data) {
	const uint size = data.size();
	if (family == "ECL") {
		checkScriptBlock(data);
		return "script";
	}
	if (family == "GEO") {
		if (size != kGeoSize)
			problem(Common::String::format("map of %u bytes", size));
		return "map";
	}
	if (family == "WALLDEF") {
		if (size == 0 || size % DaxBlockWalldef::CHUNK_SIZE)
			problem(Common::String::format("wall set of %u bytes", size));
		return "wall set";
	}
	if (family == "MONCHA") {
		if (_characterSize == 0)
			_characterSize = size;
		else if (size != _characterSize)
			problem(Common::String::format("character of %u bytes, not %u",
				size, _characterSize));
		return Common::String::format("character of %u bytes", size);
	}
	if (family == "MONSPC") {
		if (size % kEffectSize)
			problem(Common::String::format("effects of %u bytes", size));
		return "effect list";
	}
	if (contains(kDataFamilies, family))
		return "data";
	if (family == "8X8D" && _blockId == kFontBlock) {
		if (size == 0 || size % 8)
			problem(Common::String::format("font of %u bytes", size));
		return "font";
	}

	const PictureFormat format = identifyPicture(data);
	if (format == PictureFormat::kUnknown) {
		if (contains(kMixedFamilies, family))
			return "data";
		problem(Common::String::format("unknown picture of %u bytes", size));
	}
	return pictureFormatName(format);
}

void GameDataCheck::checkScriptBlock(const Common::Array<uint8> &data) {
	++_scripts;
	if (!_hasScripts)
		return;
	if (data.size() < 2) {
		problem("empty script");
		return;
	}

	const ECL::ScriptCheck check = ECL::checkScript(_scriptFormat,
		data.data() + 2, data.size() - 2);
	_instructions += check.instructions;
	_dataTables += check.dataTables;
	if (!check.problem)
		return;
	Common::String text = Common::String::format("%s at %04X", check.problem,
		check.address);
	if (check.from)
		text += Common::String::format(", reached from %04X", check.from);
	problem(text);
}

bool GameDataCheck::finish(Common::StringArray &report) const {
	uint files = 0;
	for (const Family &family : _families) {
		Common::String line = Common::String::format("%-8s %3u files %4u blocks",
			family.name.c_str(), family.files, family.blocks);
		for (uint i = 0; i < family.kinds.size(); ++i)
			line += Common::String::format("%s %u %s", i ? "," : ":",
				family.kinds[i].count, family.kinds[i].name.c_str());
		report.push_back(line);
		files += family.files;
	}

	for (const Common::String &text : _problems)
		report.push_back(text);
	report.push_back(Common::String::format("%u files, %u blocks", files, _blocks));
	if (_scripts && _hasScripts)
		report.push_back(Common::String::format(
			"%u scripts, %u instructions, %u data tables", _scripts,
			_instructions, _dataTables));
	else if (_scripts)
		report.push_back("Scripts not followed: unknown game id");
	report.push_back(Common::String::format("%u problems", _problems.size()));
	return _problems.empty();
}

} // anonymous namespace

bool checkGameData(const Common::FSNode &folder, const Common::String &gameId,
		Common::StringArray &report) {
	Common::FSList files;
	if (!folder.isDirectory()
			|| !folder.getChildren(files, Common::FSNode::kListFilesOnly)) {
		report.push_back("The folder can't be read");
		return false;
	}
	Common::sort(files.begin(), files.end(), byName);

	GameDataCheck check(gameId);
	bool found = false;
	for (const Common::FSNode &node : files) {
		if (!node.getFileName().hasSuffixIgnoreCase(".dax"))
			continue;
		check.checkFile(node);
		found = true;
	}
	if (!found) {
		report.push_back("No DAX files in this folder");
		return false;
	}
	return check.finish(report);
}

} // namespace Data
} // namespace Goldbox
