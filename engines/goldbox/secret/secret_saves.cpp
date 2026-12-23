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


#include "goldbox/secret/secret_saves.h"
#include "common/memstream.h"
#include "common/ptr.h"
#include "common/stream.h"
#include "goldbox/curse/data/curse_character.h"
#include "goldbox/data/items/character_inventory.h"
#include "goldbox/secret/data/secret_character.h"

namespace Goldbox {
namespace Secret {

using Data::Items::CharacterInventory;
using Data::Items::CharacterItem;

const char *const kPartyExt = ".SAV";
const char *const kRosterExt = ".WHO";
const char *const kItemsExt = ".STF";
const char *const kEffectsExt = ".SFX";

namespace {

const uint32 kItemSize = 67;
const uint32 kSharedItemSize = 63;
const uint8 kScrollBundle = 73;

const Gen2::CharacterFileFormat kImportFormats[kImportSourceCount] = {
	{ ".WHO", nullptr, SecretCharacter::kRecordSize, 0, true, 0xFF },
	// The original tests this byte for the NPC mark; it never is one.
	{ ".GUY", nullptr, Curse::CurseCharacter::kRecordSize, 0, true, 0x84 }
};

Common::SeekableReadStream *openFile(const Common::Path &dir,
		const Common::String &name) {
	const Common::FSNode node = Gen2::findFile(dir, name);
	return node.exists() ? node.createReadStream() : nullptr;
}

bool loadEffects(SecretCharacter &character, const Common::Path &dir,
		const Common::String &name, Common::String &errorMessage) {
	Common::ScopedPtr<Common::SeekableReadStream> in(openFile(dir, name));
	if (!in)
		return true;
	Data::Effects::CharacterEffects loaded;
	if (!loaded.loadFromStream(*in)) {
		errorMessage = Common::String::format("%s is damaged", name.c_str());
		return false;
	}
	for (const Data::Effects::Effect &effect : loaded.effects())
		character.effects.appendEffect(effect);
	return true;
}

} // namespace

Common::String characterFileBase(const Common::String &name) {
	Common::String base;
	for (uint i = 0; i < name.size() && base.size() < 8; ++i) {
		if (!strchr(" .*,?/\\:;|", name[i]))
			base += name[i];
	}
	base.toUppercase();
	return base;
}

bool loadItems(Common::SeekableReadStream &stream, CharacterInventory &inventory) {
	inventory.clear();
	const uint32 count = (uint32)stream.size() / kItemSize;
	if ((uint32)stream.size() != count * kItemSize)
		return false;

	Common::Array<byte> records(count * kSharedItemSize);
	for (uint32 i = 0; i < count; ++i) {
		stream.read(records.data() + i * kSharedItemSize, kSharedItemSize);
		stream.skip(kItemSize - kSharedItemSize);
	}
	if (stream.err())
		return false;
	Common::MemoryReadStream in(records.data(), records.size());
	CharacterInventory flat;
	if (!flat.loadFromStream(in))
		return false;

	uint scrolls = 0;
	for (const CharacterItem &item : flat.items()) {
		if (scrolls) {
			inventory.items().back().contents.push_back(item);
			--scrolls;
			continue;
		}
		inventory.items().push_back(item);
		if (item.typeIndex == kScrollBundle)
			scrolls = item.stackSize;
	}
	return true;
}

void saveItems(Common::WriteStream &stream, const CharacterInventory &inventory) {
	CharacterInventory flat;
	for (const CharacterItem &item : inventory.items()) {
		flat.items().push_back(item);
		for (uint i = 0; i < item.contents.size(); ++i)
			flat.items().push_back(item.contents[i]);
	}
	Common::MemoryWriteStreamDynamic out(DisposeAfterUse::YES);
	flat.save(out);
	for (uint32 at = 0; at < out.size(); at += kSharedItemSize) {
		stream.write(out.getData() + at, kSharedItemSize);
		stream.writeUint32LE(0);
	}
}

SecretCharacter *loadCharacterFiles(const Common::Path &dir,
		const Common::String &base, const char *ext, Common::String &errorMessage) {
	const Common::String fileName = base + ext;
	Common::ScopedPtr<Common::SeekableReadStream> stream(openFile(dir, fileName));
	if (!stream) {
		errorMessage = Common::String::format("Cannot open %s", fileName.c_str());
		return nullptr;
	}
	Common::ScopedPtr<SecretCharacter> character(new SecretCharacter());
	if (!character->loadFile(*stream)) {
		errorMessage = Common::String::format("%s is damaged", fileName.c_str());
		return nullptr;
	}
	Common::ScopedPtr<Common::SeekableReadStream> items(openFile(dir, base + kItemsExt));
	if (items && !loadItems(*items, character->inventory)) {
		errorMessage = Common::String::format("%s%s is damaged", base.c_str(), kItemsExt);
		return nullptr;
	}
	if (!loadEffects(*character, dir, base + kEffectsExt, errorMessage))
		return nullptr;
	character->finishLoading();
	return character.release();
}

bool saveCharacterFiles(const Common::Path &dir, const Common::String &base,
		const char *ext, SecretCharacter &character) {
	Common::ScopedPtr<Common::WriteStream> out(
		Gen2::findFile(dir, base + ext).createWriteStream());
	if (!out)
		return false;
	character.save(*out);
	if (out->err())
		return false;

	Gen2::removeFile(dir, base + kItemsExt);
	if (character.inventory.count() > 0) {
		Common::ScopedPtr<Common::WriteStream> items(
			Gen2::findFile(dir, base + kItemsExt).createWriteStream());
		if (!items)
			return false;
		saveItems(*items, character.inventory);
	}
	Gen2::removeFile(dir, base + kEffectsExt);
	if (!character.effects.isEmpty()) {
		Common::ScopedPtr<Common::WriteStream> effects(
			Gen2::findFile(dir, base + kEffectsExt).createWriteStream());
		if (!effects)
			return false;
		character.effects.save(*effects);
	}
	return true;
}

void listImportSource(ImportSource source, const Common::Path &dir,
		const Common::StringArray &party, Common::Array<Gen2::ImportEntry> &entries) {
	Gen2::listCharacterFiles(kImportFormats[source], dir, party, entries);
}

SecretCharacter *loadImportFile(ImportSource source, const Common::Path &dir,
		const Common::String &file, Common::String &errorMessage) {
	const Common::String base = Gen2::fileBase(file);
	if (source == kImportSecret)
		return loadCharacterFiles(dir, base, kRosterExt, errorMessage);

	Common::ScopedPtr<Common::SeekableReadStream> stream(openFile(dir, file));
	Curse::CurseCharacter curse;
	if (!stream || !curse.loadFile(*stream)) {
		errorMessage = Common::String::format("%s is damaged", file.c_str());
		return nullptr;
	}
	Common::ScopedPtr<SecretCharacter> character(new SecretCharacter());
	character->convertFromCurse(curse);
	if (!loadEffects(*character, dir, base + kEffectsExt, errorMessage))
		return nullptr;
	character->finishLoading();
	return character.release();
}

} // namespace Secret
} // namespace Goldbox
