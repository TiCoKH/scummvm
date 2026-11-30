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

#ifndef GOLDBOX_CURSE_CURSE_SAVES_H
#define GOLDBOX_CURSE_CURSE_SAVES_H

#include "common/fs.h"
#include "common/path.h"
#include "common/str-array.h"

namespace Goldbox {
namespace Curse {

class CurseCharacter;

// Character files: a party member of a saved game, a roster character, and
// the items and effects beside either (written only when not empty).
extern const char *const kPartyExt;
extern const char *const kRosterExt;
extern const char *const kItemsExt;
extern const char *const kEffectsExt;

/** A file of dir by name, as stored or in either case (upper case if new). */
Common::FSNode findFile(const Common::Path &dir, const Common::String &name);

/** The file name of a character: its name without spaces, eight letters. */
Common::String characterFileBase(const Common::String &name);

/** Load base + ext with its items and effects; nullptr and a message on failure. */
CurseCharacter *loadCharacterFiles(const Common::Path &dir,
	const Common::String &base, const char *ext, Common::String &errorMessage);

/** Write base + ext, and the items and effects files when there are any. */
bool saveCharacterFiles(const Common::Path &dir, const Common::String &base,
	const char *ext, CurseCharacter &character);

/** The roster: the base names of the .GUY files in dir. */
void listRoster(const Common::Path &dir, Common::StringArray &names);

/** The places AddCharacterMenu loads from (GDVars.importMode). */
enum ImportSource {
	kImportCurse = 0,
	kImportPool = 1,
	kImportHillsfar = 2,
	kImportSourceCount
};

/** A character file LoadCharlist lists: its menu label and its file name. */
struct ImportEntry {
	Common::String label;
	Common::String file;
};

/**
 * LoadCharlist: the files of a source with its record size, leaving out
 * NPCs and the characters named in party.
 */
void listImportSource(ImportSource source, const Common::Path &dir,
	const Common::StringArray &party, Common::Array<ImportEntry> &entries);

/** LoadChar: load or convert a listed file; nullptr and a message on failure. */
CurseCharacter *loadImportFile(ImportSource source, const Common::Path &dir,
	const Common::String &file, Common::String &errorMessage);

} // namespace Curse
} // namespace Goldbox

#endif // GOLDBOX_CURSE_CURSE_SAVES_H
