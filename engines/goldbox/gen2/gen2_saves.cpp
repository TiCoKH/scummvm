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


#include "goldbox/gen2/gen2_saves.h"
#include "common/algorithm.h"
#include "common/ptr.h"
#include "common/stream.h"

namespace Goldbox {
namespace Gen2 {

namespace {

const uint kNameColumns = 15;

Common::String padName(const Common::String &name) {
	Common::String padded = name;
	while (padded.size() < kNameColumns)
		padded += ' ';
	return Common::String(padded.c_str(), kNameColumns);
}

bool hasExt(const Common::String &name, const char *ext) {
	Common::String upper = name;
	upper.toUppercase();
	return upper.hasSuffix(ext);
}

} // namespace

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

void removeFile(const Common::Path &dir, const Common::String &name) {
	const Common::FSNode node = findFile(dir, name);
	if (node.exists())
		(void)::remove(node.getPath().toString(Common::Path::kNativeSeparator).c_str());
}

Common::String fileBase(const Common::String &fileName) {
	const size_t dot = fileName.findLastOf('.');
	return dot == Common::String::npos ? fileName : Common::String(fileName.c_str(), dot);
}

void listFiles(const Common::Path &dir, const char *ext, Common::FSList &files) {
	Common::FSNode node(dir);
	Common::FSList all;
	if (!node.isDirectory() || !node.getChildren(all, Common::FSNode::kListFilesOnly))
		return;
	Common::sort(all.begin(), all.end());
	for (uint i = 0; i < all.size(); ++i) {
		if (hasExt(all[i].getName(), ext))
			files.push_back(all[i]);
	}
}

Common::String readStoredName(Common::SeekableReadStream &stream,
		const CharacterFileFormat &format) {
	stream.seek(format.nameOffset);
	Common::String name;
	if (!format.lengthPrefix) {
		for (uint i = 0; i < 16; ++i) {
			const byte c = stream.readByte();
			if (!c)
				break;
			name += (char)c;
		}
	} else {
		const uint len = MIN<uint>(stream.readByte(), kNameColumns);
		for (uint i = 0; i < len; ++i)
			name += (char)stream.readByte();
	}
	return name;
}

void listCharacterFiles(const CharacterFileFormat &format, const Common::Path &dir,
		const Common::StringArray &party, Common::Array<ImportEntry> &entries) {
	// Character files first, then saved games' members, as ScanSaveFiles runs.
	const char *const exts[2] = { format.ext, format.ext2 };
	for (uint e = 0; e < 2; ++e) {
		if (!exts[e])
			continue;
		Common::FSList files;
		listFiles(dir, exts[e], files);
		for (uint i = 0; i < files.size(); ++i) {
			const Common::String fileName = files[i].getName();
			Common::ScopedPtr<Common::SeekableReadStream> stream(files[i].createReadStream());
			if (!stream || stream->size() != (int64)format.size)
				continue;
			const Common::String name = readStoredName(*stream, format);
			if (format.npcOffset >= 0) {
				stream->seek(format.npcOffset);
				if (stream->readByte() > 0x7F)
					continue;
			}
			bool inParty = false;
			for (uint p = 0; p < party.size() && !inParty; ++p)
				inParty = padName(party[p]) == padName(name);
			if (inParty)
				continue;

			ImportEntry entry;
			entry.label = padName(name);
			// A saved game's member: its slot letter, the seventh of the name.
			if (e == 1 && fileName.size() >= 7)
				entry.label += Common::String::format("from saved game %c", fileName[6]);
			entry.file = fileName;
			entries.push_back(entry);
		}
	}
}

} // namespace Gen2
} // namespace Goldbox
