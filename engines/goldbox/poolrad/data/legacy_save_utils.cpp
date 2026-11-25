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
#include "common/ptr.h"
#include "common/util.h"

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

uint32 legacyGameFileSize(const ::Goldbox::Data::SaveFileLayout &files) {
	// Disk byte, three word banks, the script, the position, map type, game
	// state and member count, then 8 member file names.
	return (files.diskByte ? 1 : 0) + 0x800 + 0x800 + 0x400 + files.eclSize
		+ files.positionSize + 3 + 8 * (files.nameLength + 1);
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

bool openLegacyCompanionStream(const Common::Path &dir,
		const Common::String &base, const Common::String &ext,
		Common::Path &resolvedPath, Common::SeekableReadStream *&stream) {
	stream = nullptr;
	resolvedPath = Common::Path();

	Common::String lowerExt(ext);
	lowerExt.toLowercase();
	const Common::String names[] = { base + ext, base + lowerExt };
	for (uint i = 0; i < ARRAYSIZE(names); ++i) {
		const Common::Path path = dir / names[i];
		Common::FSNode node(path);
		if (!node.exists() || node.isDirectory())
			continue;
		stream = node.createReadStream();
		resolvedPath = path;
		return true;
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

bool saveNewCharacter(::Goldbox::Data::ADnDCharacter *character, const Common::Path &savePath) {
	PoolradCharacter *pc = dynamic_cast<PoolradCharacter *>(character);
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

/** Load a roster companion file. Absent is fine, damaged is not. */
template<class T>
static bool loadRosterCompanion(T &records, const Common::Path &dir,
		const Common::String &base, const char *ext,
		const ::Goldbox::Data::RecordLayout &layout, Common::String &errorMessage) {
	Common::Path path;
	Common::SeekableReadStream *stream = nullptr;
	if (!openLegacyCompanionStream(dir, base, ext, path, stream))
		return true;
	const bool loaded = stream && records.loadFromStream(*stream, layout);
	delete stream;
	if (!loaded)
		errorMessage = Common::String::format("%s is damaged",
			path.baseName().c_str());
	return loaded;
}

::Goldbox::Data::ADnDCharacter *loadRosterCharacter(const Common::Path &savePath,
		const Common::String &base, Common::String &errorMessage) {
	const ::Goldbox::Data::SaveFileLayout &files = legacySaveLayout();
	const Common::String fileName = base + files.rosterExt;

	Common::FSNode node(legacyDir(savePath, files.rosterCharDir) / fileName);
	Common::ScopedPtr<Common::SeekableReadStream> stream(
		node.exists() ? node.createReadStream() : nullptr);
	if (!stream) {
		errorMessage = Common::String::format("Cannot open %s", fileName.c_str());
		return nullptr;
	}

	// Earlier versions of this engine wrote DOS records on every platform.
	const ::Goldbox::Data::RecordLayout &dos = ::Goldbox::Data::RecordLayout::dos();
	const bool isDos = stream->size() == (int64)PoolradCharacter::recordSize(dos);
	const ::Goldbox::Data::RecordLayout &layout = isDos ? dos : legacyRecordLayout();

	Common::ScopedPtr<PoolradCharacter> pc(new PoolradCharacter());
	if (!pc->loadFile(*stream, layout)) {
		errorMessage = Common::String::format(
			"%s is damaged or from another platform", fileName.c_str());
		return nullptr;
	}
	if (!loadRosterCompanion(pc->inventory, legacyDir(savePath, files.rosterItemDir),
				base, files.itemExt, layout, errorMessage)
			|| !loadRosterCompanion(pc->effects, legacyDir(savePath, files.rosterEffectDir),
				base, files.effectExt, layout, errorMessage))
		return nullptr;
	pc->resolveEquippedItems();
	return pc.release();
}

} // namespace Data
} // namespace Poolrad
} // namespace Goldbox
