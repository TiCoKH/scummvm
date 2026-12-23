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


#ifndef GOLDBOX_SECRET_SECRET_SAVES_H
#define GOLDBOX_SECRET_SECRET_SAVES_H

#include "goldbox/gen2/gen2_saves.h"

namespace Goldbox {

namespace Data {
namespace Items {
class CharacterInventory;
}
} // namespace Data

namespace Secret {

class SecretCharacter;

// Character files: a party member of a saved game, a roster character, and
// the items and effects beside either (written only when not empty).
extern const char *const kPartyExt;
extern const char *const kRosterExt;
extern const char *const kItemsExt;
extern const char *const kEffectsExt;

/** SanitizeFileName: eight characters of the name, upper case. */
Common::String characterFileBase(const Common::String &name);

/**
 * An items file: 67-byte records, the shared 63 bytes and a pointer. A
 * bundle's scrolls follow it and become its contents.
 */
bool loadItems(Common::SeekableReadStream &stream,
	Data::Items::CharacterInventory &inventory);
void saveItems(Common::WriteStream &stream,
	const Data::Items::CharacterInventory &inventory);

/** Load base + ext with its items and effects; nullptr and a message on failure. */
SecretCharacter *loadCharacterFiles(const Common::Path &dir,
	const Common::String &base, const char *ext, Common::String &errorMessage);

/** Write base + ext, and the items and effects files when there are any. */
bool saveCharacterFiles(const Common::Path &dir, const Common::String &base,
	const char *ext, SecretCharacter &character);

/** The places AddCharacterMenu loads from. */
enum ImportSource {
	kImportSecret = 0,
	kImportCurse = 1,
	kImportSourceCount
};

/**
 * LoadCharlist: the files of a source with its record size, leaving out
 * NPCs and the characters named in party.
 */
void listImportSource(ImportSource source, const Common::Path &dir,
	const Common::StringArray &party, Common::Array<Gen2::ImportEntry> &entries);

/** LoadChar: load or convert a listed file; nullptr and a message on failure. */
SecretCharacter *loadImportFile(ImportSource source, const Common::Path &dir,
	const Common::String &file, Common::String &errorMessage);

} // namespace Secret
} // namespace Goldbox

#endif // GOLDBOX_SECRET_SECRET_SAVES_H
