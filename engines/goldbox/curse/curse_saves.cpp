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
#include "common/algorithm.h"
#include "common/fs.h"
#include "common/ptr.h"
#include "common/stream.h"
#include "goldbox/curse/data/curse_character.h"

namespace Goldbox {
namespace Curse {

const char *const kPartyExt = ".SAV";
const char *const kRosterExt = ".GUY";
const char *const kItemsExt = ".SWG";
const char *const kEffectsExt = ".FX";

Common::FSNode findFile(const Common::Path &dir, const Common::String &name) {
	Common::String upper = name, lower = name;
	upper.toUppercase();
	lower.toLowercase();
	const Common::String names[3] = { name, upper, lower };
	for (uint i = 0; i < 3; ++i) {
		Common::FSNode node(dir / names[i]);
		if (node.exists())
			return node;
	}
	return Common::FSNode(dir / upper);
}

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

	if (character.inventory.count() > 0) {
		Common::ScopedPtr<Common::WriteStream> items(
			findFile(dir, base + kItemsExt).createWriteStream());
		if (!items)
			return false;
		character.inventory.save(*items);
	}
	if (!character.effects.effects().empty()) {
		Common::ScopedPtr<Common::WriteStream> fx(
			findFile(dir, base + kEffectsExt).createWriteStream());
		if (!fx)
			return false;
		character.effects.save(*fx);
	}
	return true;
}

void listRoster(const Common::Path &dir, Common::StringArray &names) {
	Common::FSNode node(dir);
	Common::FSList files;
	if (!node.isDirectory() || !node.getChildren(files, Common::FSNode::kListFilesOnly))
		return;
	for (uint i = 0; i < files.size(); ++i) {
		Common::String name = files[i].getName();
		Common::String upper = name;
		upper.toUppercase();
		if (upper.hasSuffix(kRosterExt))
			names.push_back(Common::String(name.c_str(), name.size() - 4));
	}
	Common::sort(names.begin(), names.end());
}

} // namespace Curse
} // namespace Goldbox
