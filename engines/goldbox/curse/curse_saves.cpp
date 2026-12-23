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

#include "goldbox/curse/curse_saves.h"
#include "common/fs.h"
#include "common/ptr.h"
#include "common/stream.h"
#include "common/memstream.h"
#include "goldbox/curse/data/curse_character.h"
#include "goldbox/curse/data/curse_import.h"
#include "goldbox/data/record_io.h"
#include "goldbox/poolrad/data/poolrad_character.h"

namespace Goldbox {
namespace Curse {

const char *const kPartyExt = ".SAV";
const char *const kRosterExt = ".GUY";
const char *const kItemsExt = ".SWG";
const char *const kEffectsExt = ".FX";

namespace {

template<class T>
bool loadSideFile(T &records, const Common::Path &dir, const Common::String &name,
		Common::String &errorMessage) {
	Common::FSNode node = findFile(dir, name);
	if (!node.exists())
		return true;
	Common::ScopedPtr<Common::SeekableReadStream> stream(node.createReadStream());
	if (stream && records.loadFromStream(*stream))
		return true;
	errorMessage = Common::String::format("%s is damaged", name.c_str());
	return false;
}

} // namespace

Common::String characterFileBase(const Common::String &name) {
	Common::String base;
	for (uint i = 0; i < name.size() && base.size() < 8; ++i) {
		if (name[i] != ' ')
			base += name[i];
	}
	return base;
}

CurseCharacter *loadCharacterFiles(const Common::Path &dir,
		const Common::String &base, const char *ext, Common::String &errorMessage) {
	const Common::String fileName = base + ext;
	Common::FSNode node = findFile(dir, fileName);
	Common::ScopedPtr<Common::SeekableReadStream> stream(
		node.exists() ? node.createReadStream() : nullptr);
	if (!stream) {
		errorMessage = Common::String::format("Cannot open %s", fileName.c_str());
		return nullptr;
	}
	Common::ScopedPtr<CurseCharacter> character(new CurseCharacter());
	if (!character->loadFile(*stream)) {
		errorMessage = Common::String::format("%s is damaged", fileName.c_str());
		return nullptr;
	}
	if (!loadSideFile(character->inventory, dir, base + kItemsExt, errorMessage)
			|| !loadSideFile(character->effects, dir, base + kEffectsExt, errorMessage))
		return nullptr;
	character->resolveEquippedItems();
	return character.release();
}

bool saveCharacterFiles(const Common::Path &dir, const Common::String &base,
		const char *ext, CurseCharacter &character) {
	Common::ScopedPtr<Common::WriteStream> out(
		findFile(dir, base + ext).createWriteStream());
	if (!out)
		return false;
	character.save(*out);
	if (out->err())
		return false;

	Gen2::removeFile(dir, base + kItemsExt);
	if (character.inventory.count() > 0) {
		Common::ScopedPtr<Common::WriteStream> items(
			findFile(dir, base + kItemsExt).createWriteStream());
		if (!items)
			return false;
		character.inventory.save(*items);
	}
	Gen2::removeFile(dir, base + kEffectsExt);
	if (!character.effects.effects().empty()) {
		Common::ScopedPtr<Common::WriteStream> fx(
			findFile(dir, base + kEffectsExt).createWriteStream());
		if (!fx)
			return false;
		character.effects.save(*fx);
	}
	return true;
}

namespace {

const Gen2::CharacterFileFormat kImportFormats[kImportSourceCount] = {
	{ ".GUY", nullptr, 422, 0, true, 247 },
	{ ".CHA", ".SAV", 285, 0, true, 132 },
	{ ".HIL", nullptr, 188, 4, false, -1 }
};

const char *const kPoolRecordExt = ".CHA";
const char *const kPoolEffectsExt = ".SPC";

/** SavedNameExists: a file of ext in dir that stores name. */
bool storedNameExists(const Common::Path &dir, const char *ext,
		const Common::String &name) {
	Common::FSList files;
	Gen2::listFiles(dir, ext, files);
	for (uint i = 0; i < files.size(); ++i) {
		Common::ScopedPtr<Common::SeekableReadStream> stream(files[i].createReadStream());
		if (stream && Gen2::readStoredName(*stream, kImportFormats[kImportCurse]) == name)
			return true;
	}
	return false;
}

/** A Pool record (.CHA or .SAV) converted, or nullptr. */
CurseCharacter *convertPoolFile(const Common::Path &dir, const Common::String &file) {
	Common::FSNode node = findFile(dir, file);
	Common::ScopedPtr<Common::SeekableReadStream> stream(
		node.exists() ? node.createReadStream() : nullptr);
	if (!stream)
		return nullptr;
	Poolrad::Data::PoolradCharacter pool;
	if (!pool.loadFile(*stream, Data::RecordLayout::dos()))
		return nullptr;
	CurseCharacter *pc = new CurseCharacter();
	pc->convertFromPool(pool);
	pc->randomId = pool.combatIcon;
	return pc;
}

CurseCharacter *loadCurseRecord(const Common::Path &dir, const Common::String &file) {
	Common::FSNode node = findFile(dir, file);
	Common::ScopedPtr<Common::SeekableReadStream> stream(
		node.exists() ? node.createReadStream() : nullptr);
	if (!stream)
		return nullptr;
	Common::ScopedPtr<CurseCharacter> pc(new CurseCharacter());
	return pc->loadFile(*stream) ? pc.release() : nullptr;
}

/** LoadChar's tail for an imported character: items, effects, recalculation. */
bool finishImportFiles(CurseCharacter &pc, ImportSource source,
		const Common::Path &dir, Common::Array<byte> &items,
		Common::String &errorMessage) {
	const Common::String base = characterFileBase(pc.name);

	Common::FSNode itemsNode = findFile(dir, base + kItemsExt);
	if (itemsNode.exists()) {
		Common::ScopedPtr<Common::SeekableReadStream> in(itemsNode.createReadStream());
		if (in) {
			const uint32 at = items.size();
			items.resize(at + (uint32)in->size());
			in->read(items.data() + at, (uint32)in->size());
		}
	}
	if (!items.empty()) {
		Common::MemoryReadStream in(items.data(), items.size());
		if (!pc.inventory.loadFromStream(in)) {
			errorMessage = Common::String::format("%s is damaged",
				(base + kItemsExt).c_str());
			return false;
		}
	}

	Common::FSNode fxNode = findFile(dir, base + kEffectsExt);
	if (fxNode.exists()) {
		Common::ScopedPtr<Common::SeekableReadStream> in(fxNode.createReadStream());
		Data::Effects::CharacterEffects fx;
		if (in && fx.loadFromStream(*in)) {
			for (const Data::Effects::Effect &e : fx.effects())
				pc.effects.appendEffect(e);
		}
	}
	// From Pool, the racial effects of its .SPC file.
	if (source == kImportPool) {
		Common::FSNode spcNode = findFile(dir, base + kPoolEffectsExt);
		Common::ScopedPtr<Common::SeekableReadStream> in(
			spcNode.exists() ? spcNode.createReadStream() : nullptr);
		Data::Effects::CharacterEffects spc;
		if (in && spc.loadFromStream(*in)) {
			for (const Data::Effects::Effect &e : spc.effects()) {
				if (isImportedPoolEffect(e.id))
					pc.effects.appendEffect(e);
			}
		}
	}
	pc.resolveEquippedItems();
	pc.finishImport();
	return true;
}

/** The Hillsfar character merged into its Curse or Pool namesake, or made anew. */
CurseCharacter *importHillsfar(const Common::Path &dir, const Common::String &file,
		Common::Array<byte> &items, Common::String &errorMessage) {
	Common::FSNode node = findFile(dir, file);
	Common::ScopedPtr<Common::SeekableReadStream> stream(
		node.exists() ? node.createReadStream() : nullptr);
	HillsfarRecord rec;
	if (!stream || !rec.load(*stream)) {
		errorMessage = Common::String::format("%s is damaged", file.c_str());
		return nullptr;
	}

	// The namesake is looked for by its stored name, then read from the file
	// with this file's base name, as LoadChar does.
	const Common::String base = Gen2::fileBase(file);
	CurseCharacter *pc = nullptr;
	if (storedNameExists(dir, kRosterExt, rec.name)) {
		pc = loadCurseRecord(dir, base + kRosterExt);
		if (pc) {
			mergeHillsfar(*pc, rec);
			appendHillsfarItems(rec, items);
			return pc;
		}
	}
	if (storedNameExists(dir, kPoolRecordExt, rec.name)) {
		pc = convertPoolFile(dir, base + kPoolRecordExt);
		if (pc) {
			mergeHillsfar(*pc, rec);
			return pc;
		}
	}
	pc = new CurseCharacter();
	createFromHillsfar(*pc, rec);
	return pc;
}

} // namespace

void listImportSource(ImportSource source, const Common::Path &dir,
		const Common::StringArray &party, Common::Array<ImportEntry> &entries) {
	Gen2::listCharacterFiles(kImportFormats[source], dir, party, entries);
}

CurseCharacter *loadImportFile(ImportSource source, const Common::Path &dir,
		const Common::String &file, Common::String &errorMessage) {
	if (source == kImportCurse)
		return loadCharacterFiles(dir, Gen2::fileBase(file), kRosterExt, errorMessage);

	Common::Array<byte> items;
	Common::ScopedPtr<CurseCharacter> pc(source == kImportPool
		? convertPoolFile(dir, file) : importHillsfar(dir, file, items, errorMessage));
	if (!pc) {
		if (errorMessage.empty())
			errorMessage = Common::String::format("Cannot open %s", file.c_str());
		return nullptr;
	}
	if (!finishImportFiles(*pc, source, dir, items, errorMessage))
		return nullptr;
	return pc.release();
}

} // namespace Curse
} // namespace Goldbox
