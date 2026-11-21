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

#include "common/fs.h"
#include "common/file.h"
#include "common/debug.h"

#include "goldbox/poolrad/data/legacy_save_utils.h"
#include "goldbox/poolrad/data/poolrad_character.h"
#include "goldbox/engine.h"
#include "goldbox/data/format/amiga_dax_format.h"
#include "goldbox/data/format/dax_format.h"
#include "goldbox/data/format/dos_dax_format.h"
#include "goldbox/data/format/pc98_dax_format.h"
#include "common/tokenizer.h"

namespace Goldbox {
namespace Poolrad {
namespace Data {

namespace {

static char toUpperAscii(char c) {
	if (c >= 'a' && c <= 'z')
		return static_cast<char>(c - ('a' - 'A'));
	return c;
}

static bool containsBaseName(const Common::Array<Common::String> &usedBases,
		const Common::String &candidate) {
	for (uint i = 0; i < usedBases.size(); ++i) {
		if (usedBases[i] == candidate)
			return true;
	}
	return false;
}

static bool hasPrefixNoCase(const Common::String &s,
		const Common::String &prefix) {
	if (s.size() < prefix.size())
		return false;

	for (uint i = 0; i < prefix.size(); ++i) {
		if (toUpperAscii(s[i]) != toUpperAscii(prefix[i]))
			return false;
	}

	return true;
}

} // namespace

const ::Goldbox::Data::SaveFileLayout &legacySaveLayout() {
	return ::Goldbox::g_engine->getDaxManager().getFormat().saveFileLayout();
}

const ::Goldbox::Data::RecordLayout &legacyRecordLayout() {
	return ::Goldbox::g_engine->getDaxManager().getFormat().recordLayout();
}

const ::Goldbox::Data::DaxFormat &legacySaveFormat(Common::Platform platform) {
	static const ::Goldbox::Data::AmigaDaxFormat kAmiga;
	static const ::Goldbox::Data::Pc98DaxFormat kPc98;
	static const ::Goldbox::Data::DosDaxFormat kDos;
	if (platform == Common::kPlatformAmiga)
		return kAmiga;
	if (platform == Common::kPlatformPC98)
		return kPc98;
	return kDos;
}

Common::Path legacyDir(const Common::Path &savePath, const char *dir) {
	return dir ? savePath.join(dir) : savePath;
}

bool makeLegacyDir(const Common::Path &savePath, const char *dir, Common::Path &out) {
	out = savePath;
	if (!dir)
		return true;
	Common::StringTokenizer parts(dir, "/");
	while (!parts.empty()) {
		out.joinInPlace(parts.nextToken());
		Common::FSNode node(out);
		if (!node.isDirectory() && !node.createDirectory()) {
			warning("Failed to create save directory: %s", out.toString().c_str());
			return false;
		}
	}
	return true;
}

Common::String legacyBaseFromName(const Common::String &name) {
	const size_t pos = name.findLastOf("\\/:");
	return pos == Common::String::npos ? name : name.substr(pos + 1);
}

Common::String legacyGameFileName(char slotLetter) {
	return legacyGameFileName(slotLetter, legacySaveLayout());
}

Common::String legacyGameFileName(char slotLetter,
		const ::Goldbox::Data::SaveFileLayout &files) {
	if (slotLetter >= 'a' && slotLetter <= 'z')
		slotLetter -= 'a' - 'A';
	return Common::String::format(files.gameFile, slotLetter);
}

static const uint kSlotCount = 10;

// Slot index file (Amiga "save"): one byte per slot A-J, the slot letter
// when the slot is used, otherwise a space.
static void readSlotIndex(const Common::Path &savePath, char index[kSlotCount],
		const ::Goldbox::Data::SaveFileLayout &files) {
	memset(index, ' ', kSlotCount);
	Common::FSNode node(savePath / files.slotIndexFile);
	Common::SeekableReadStream *in = node.exists() ? node.createReadStream() : nullptr;
	if (in) {
		in->read(index, kSlotCount);
		delete in;
	}
}

bool isLegacySlotUsed(const Common::Path &savePath, char slotLetter) {
	if (slotLetter >= 'a' && slotLetter <= 'z')
		slotLetter -= 'a' - 'A';
	if (savePath.empty() || slotLetter < 'A' || slotLetter > 'J')
		return false;

	Common::FSNode gameFile(savePath / legacyGameFileName(slotLetter));
	if (!gameFile.exists() || gameFile.isDirectory())
		return false;

	if (!legacySaveLayout().slotIndexFile)
		return true;
	char index[kSlotCount];
	readSlotIndex(savePath, index, legacySaveLayout());
	return index[slotLetter - 'A'] == slotLetter;
}

bool markLegacySlotUsed(const Common::Path &savePath, char slotLetter) {
	return markLegacySlotUsed(savePath, slotLetter, legacySaveLayout());
}

bool markLegacySlotUsed(const Common::Path &savePath, char slotLetter,
		const ::Goldbox::Data::SaveFileLayout &files) {
	if (!files.slotIndexFile)
		return true;
	if (slotLetter >= 'a' && slotLetter <= 'z')
		slotLetter -= 'a' - 'A';
	if (slotLetter < 'A' || slotLetter > 'J')
		return false;

	char index[kSlotCount];
	readSlotIndex(savePath, index, files);
	index[slotLetter - 'A'] = slotLetter;

	Common::DumpFile out;
	if (!out.open(savePath / files.slotIndexFile))
		return false;
	out.write(index, kSlotCount);
	out.close();
	return true;
}

Common::String makeLegacyCharacterBaseName(
		const PoolradCharacter *pc, char slotLetter, uint8 ordinal,
		const Common::Array<Common::String> &usedBases) {
	(void)pc;

	// Match original legacy companion naming convention used by x86 saves:
	// CHRDAT<slot><n> (example: SAVGAMF.DAT -> CHRDATF1..CHRDATF8); the
	// PC-98 too, in its own folders.
	Common::String base = Common::String::format("CHRDAT%c%u",
		slotLetter, (unsigned)ordinal);
	if (!containsBaseName(usedBases, base))
		return base;

	for (uint suffix = 2; suffix < 1000; ++suffix) {
		Common::String candidate = base;
		const Common::String suffixStr = Common::String::format("%u",
			(unsigned)suffix);
		while (candidate.size() + suffixStr.size() > 0x28)
			candidate.deleteLastChar();
		candidate += suffixStr;
		if (!containsBaseName(usedBases, candidate))
			return candidate;
	}

	return base;
}

bool openLegacyCompanionStream(const Common::Path &savePath,
		const Common::String &base, char slotLetter,
		const Common::String &extUpper, const Common::String &extLower,
		Common::Path &resolvedPath, Common::SeekableReadStream *&stream) {
	stream = nullptr;
	resolvedPath = Common::Path();

	Common::Array<Common::String> candidateBases;
	candidateBases.push_back(base);

	if (hasPrefixNoCase(base, "CHRDATA") && base.size() > 7) {
		const Common::String suffix = base.substr(7);
		candidateBases.push_back(Common::String::format("CHRDAT%c%s",
			slotLetter, suffix.c_str()));
	} else if (hasPrefixNoCase(base, "CHRDAT") && base.size() > 7) {
		const Common::String suffix = base.substr(7);
		candidateBases.push_back(Common::String::format("CHRDATA%s",
			suffix.c_str()));
	}

	for (uint i = 0; i < candidateBases.size(); ++i) {
		const Common::String &candidateBase = candidateBases[i];
		const Common::Path pUpper = savePath / (candidateBase + extUpper);
		Common::FSNode nUpper(pUpper);
		if (nUpper.exists() && !nUpper.isDirectory()) {
			stream = nUpper.createReadStream();
			if (stream) {
				resolvedPath = pUpper;
				return true;
			}
		}

		const Common::Path pLower = savePath / (candidateBase + extLower);
		Common::FSNode nLower(pLower);
		if (nLower.exists() && !nLower.isDirectory()) {
			stream = nLower.createReadStream();
			if (stream) {
				resolvedPath = pLower;
				return true;
			}
		}
	}

	return false;
}

Common::String formatLegacyBaseFilename(const Common::String &name) {
	Common::String formatted;
	for (uint i = 0; i < name.size() && formatted.size() < 8; ++i) {
		if (name[i] != ' ')
			formatted += name[i];
	}
	return formatted;
}

bool appendLegacyTextFileLine(const Common::Path &savePath,
		const Common::String &fileName, const Common::String &line) {
	Common::FSNode saveNode(savePath);
	if (!saveNode.isDirectory() && !saveNode.createDirectory()) {
		warning("Failed to create save directory: %s", savePath.toString().c_str());
		return false;
	}

	const Common::Path filePath = savePath / fileName;

	Common::String existingContent;
	Common::File existingFile;
	if (existingFile.open(filePath)) {
		char buffer[4096];
		size_t bytesRead;
		while ((bytesRead = existingFile.read(buffer, sizeof(buffer))) > 0)
			existingContent += Common::String(buffer, bytesRead);
		existingFile.close();
	}

	Common::DumpFile df;
	if (!df.open(filePath)) {
		warning("Failed to open %s for write", filePath.toString().c_str());
		return false;
	}

	if (!existingContent.empty())
		df.write(existingContent.c_str(), existingContent.size());

	const Common::String out = line + "\n";
	df.write(out.c_str(), out.size());
	df.flush();
	df.close();
	return true;
}

bool saveNewCharacter(PoolradCharacter *pc, const Common::Path &savePath) {
	if (!pc)
		return false;

	debug(4, "saveNewCharacter: starting save for character '%s'", pc->name.c_str());

	Common::FSNode saveNode(savePath);
	if (!saveNode.isDirectory() && !saveNode.createDirectory()) {
		warning("Failed to create save directory: %s", savePath.toString().c_str());
		return false;
	}

	const ::Goldbox::Data::SaveFileLayout &files = legacySaveLayout();
	const ::Goldbox::Data::RecordLayout &records = legacyRecordLayout();
	const Common::String base = formatLegacyBaseFilename(pc->name);
	Common::Path chrDir, itmDir, spcDir;
	if (!makeLegacyDir(savePath, files.rosterCharDir, chrDir)
			|| !makeLegacyDir(savePath, files.rosterItemDir, itmDir)
			|| !makeLegacyDir(savePath, files.rosterEffectDir, spcDir))
		return false;
	const Common::Path chrFile = chrDir / (base + files.rosterExt);
	const Common::Path itmFile = itmDir / (base + files.itemExt);
	const Common::Path spcFile = spcDir / (base + files.effectExt);

	debug(4, "saveNewCharacter: opening '%s' for write", chrFile.toString().c_str());
	Common::DumpFile out;
	if (!out.open(chrFile)) {
		warning("Failed to create %s", chrFile.toString().c_str());
		return false;
	}
	pc->save(out, records);
	out.close();
	debug(4, "saveNewCharacter: successfully saved '%s'", chrFile.toString().c_str());

	debug(4, "saveNewCharacter: saving inventory to '%s'", itmFile.toString().c_str());
	pc->inventory.save(itmFile.toString(), records);
	debug(4, "saveNewCharacter: saving effects to '%s'", spcFile.toString().c_str());
	pc->effects.save(spcFile.toString(), records);

	const bool listOk = appendLegacyTextFileLine(savePath, files.rosterList, pc->name);
	debug(4, "saveNewCharacter: completed save for character '%s'", pc->name.c_str());
	return listOk;
}

} // namespace Data
} // namespace Poolrad
} // namespace Goldbox
