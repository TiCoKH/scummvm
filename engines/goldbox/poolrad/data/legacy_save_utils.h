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

#ifndef GOLDBOX_POOLRAD_DATA_LEGACY_SAVE_UTILS_H
#define GOLDBOX_POOLRAD_DATA_LEGACY_SAVE_UTILS_H

#include "common/array.h"
#include "common/platform.h"
#include "common/path.h"
#include "common/stream.h"
#include "common/str.h"
#include "goldbox/data/format/dax_format.h"

namespace Goldbox {
namespace Data {
class ADnDCharacter;
}

namespace Poolrad {
namespace Data {

class PoolradCharacter;

/** Original save file names and layouts of the running platform. */
const ::Goldbox::Data::SaveFileLayout &legacySaveLayout();
const ::Goldbox::Data::RecordLayout &legacyRecordLayout();

/**
 * The file formats of a platform's original saves, whichever platform's
 * game data is loaded; used to write a save for another version.
 */
const ::Goldbox::Data::DaxFormat &legacySaveFormat(Common::Platform platform);

/** Game state file of a slot ('A'-'J'), e.g. SAVGAMA.DAT. */
Common::String legacyGameFileName(char slotLetter);
Common::String legacyGameFileName(char slotLetter,
		const ::Goldbox::Data::SaveFileLayout &files);

/** Bytes of a game state file. */
uint32 legacyGameFileSize(const ::Goldbox::Data::SaveFileLayout &files);

/**
 * Whether a slot holds a saved game: its game file exists and, on
 * platforms with a slot index file, the index lists it.
 */
bool isLegacySlotUsed(const Common::Path &savePath, char slotLetter);

/** List a slot in the slot index file, on platforms that have one. */
bool markLegacySlotUsed(const Common::Path &savePath, char slotLetter);
bool markLegacySlotUsed(const Common::Path &savePath, char slotLetter,
		const ::Goldbox::Data::SaveFileLayout &files);

/** A folder of the save layout below the save folder (nullptr: the save folder). */
Common::Path legacyDir(const Common::Path &savePath, const char *dir);
/** legacyDir, creating it and its parents when missing. */
bool makeLegacyDir(const Common::Path &savePath, const char *dir, Common::Path &out);
/** The file base of a party file name in a game file (any folder dropped). */
Common::String legacyBaseFromName(const Common::String &name);

Common::String makeLegacyCharacterBaseName(
		const PoolradCharacter *pc, char slotLetter, uint8 ordinal,
		const Common::Array<Common::String> &usedBases);

/**
 * Open a character's item or effect file, which has the name of its character
 * file; the extension may be in lower case. Returns whether it exists; stream
 * is nullptr when it cannot be read.
 */
bool openLegacyCompanionStream(const Common::Path &dir,
		const Common::String &base, const Common::String &ext,
		Common::Path &resolvedPath, Common::SeekableReadStream *&stream);

/**
 * Load a roster character with its items and effects. Returns nullptr and
 * sets errorMessage when a file is missing or damaged.
 */
::Goldbox::Data::ADnDCharacter *loadRosterCharacter(const Common::Path &savePath,
		const Common::String &base, Common::String &errorMessage);

// Formats a character name into an 8.3-safe legacy base filename
// (spaces stripped, truncated to 8 characters).
Common::String formatLegacyBaseFilename(const Common::String &name);

// Appends a line to a text file under the legacy save directory,
// creating the directory and/or file as needed. Returns false on I/O failure.
bool appendLegacyTextFileLine(const Common::Path &savePath,
		const Common::String &fileName, const Common::String &line);

// Persists a newly created character to its legacy .CHA/.ITM/.SPC files
// and appends its name to CHARLIST.TXT under the legacy save directory.
// Creation-time helper only; the character class itself stays unaware of
// where/how it gets written to disk.
bool saveNewCharacter(::Goldbox::Data::ADnDCharacter *character, const Common::Path &savePath);

} // namespace Data
} // namespace Poolrad
} // namespace Goldbox

#endif // GOLDBOX_POOLRAD_DATA_LEGACY_SAVE_UTILS_H
