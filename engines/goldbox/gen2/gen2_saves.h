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


#ifndef GOLDBOX_GEN2_GEN2_SAVES_H
#define GOLDBOX_GEN2_GEN2_SAVES_H

#include "common/fs.h"
#include "common/path.h"
#include "common/str-array.h"

namespace Goldbox {
namespace Gen2 {

/** A file of dir by name, as stored or in either case (upper case if new). */
Common::FSNode findFile(const Common::Path &dir, const Common::String &name);

/** DeleteIfPresent. */
void removeFile(const Common::Path &dir, const Common::String &name);

/** The file name without its extension. */
Common::String fileBase(const Common::String &fileName);

/** The files in dir with this extension (upper case), sorted by name. */
void listFiles(const Common::Path &dir, const char *ext, Common::FSList &files);

/** GDConsts.charFileSizes, primaryNameOfs and secondaryNameOfs: one kind of character file. */
struct CharacterFileFormat {
	const char *ext;
	const char *ext2;     ///< Saved games' party members, or nullptr
	uint32 size;
	uint32 nameOffset;
	bool lengthPrefix;    ///< A Pascal string, else zero-terminated
	int32 npcOffset;      ///< The byte that marks an NPC, -1 for none
};

/** A character file LoadCharlist lists: its menu label and its file name. */
struct ImportEntry {
	Common::String label;
	Common::String file;
};

/** The name a character file stores. */
Common::String readStoredName(Common::SeekableReadStream &stream,
	const CharacterFileFormat &format);

/**
 * LoadCharlist: the files of a format with its record size, leaving out NPCs
 * and the characters named in party.
 */
void listCharacterFiles(const CharacterFileFormat &format, const Common::Path &dir,
	const Common::StringArray &party, Common::Array<ImportEntry> &entries);

} // namespace Gen2
} // namespace Goldbox

#endif // GOLDBOX_GEN2_GEN2_SAVES_H
