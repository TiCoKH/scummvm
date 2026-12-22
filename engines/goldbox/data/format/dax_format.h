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

#ifndef GOLDBOX_DATA_FORMAT_DAX_FORMAT_H
#define GOLDBOX_DATA_FORMAT_DAX_FORMAT_H

#include "common/array.h"
#include "common/path.h"
#include "common/platform.h"
#include "common/str.h"
#include "common/stream.h"
#include "goldbox/data/daxblock.h"
#include "goldbox/data/record_io.h"

namespace Goldbox {
namespace Data {

class DaxHeaderContainer;

/** Names and layout of the original save files (SAVGAM, CHRDATA). */
struct SaveFileLayout {
	const char *directory;      ///< Save folder below the game folder
	const char *gameFile;       ///< Game state file, "%c" is the slot letter
	const char *characterExt;   ///< Character record file
	const char *itemExt;        ///< Inventory file
	const char *effectExt;      ///< Effects file
	const char *rosterExt;      ///< Character kept outside a game (roster)
	const char *rosterList;     ///< Text file naming the roster characters
	bool diskByte;              ///< Game file starts with the disk set byte
	uint8 positionSize;         ///< Bytes written for the party position
	const char *slotIndexFile;  ///< File listing used slots, or nullptr
	uint16 eclSize;             ///< Bytes of the ECL script buffer in the game file
	uint8 nameLength;           ///< Longest party file name in the game file
	// Folders below the save folder, nullptr for the save folder itself: a
	// party member's character, items and effects, then a roster character's.
	const char *partyCharDir;
	const char *partyItemDir;
	const char *partyEffectDir;
	const char *rosterCharDir;
	const char *rosterItemDir;
	const char *rosterEffectDir;
};

/**
 * Platform layout of the DAX resource files. Every port stores the same
 * blocks with its own directory, packing, file names and picture format.
 * A DaxFormat turns them into the common (DOS) block layout, so code outside
 * data/format never depends on the platform.
 */
class DaxFormat {
public:
	virtual ~DaxFormat() {}

	/** Create the format of a platform; DOS for any other platform. */
	static DaxFormat *create(Common::Platform platform);

	/** Read the block directory at the start of a DAX file. */
	virtual void parseHeaders(Common::ReadStream &stream,
		DaxHeaderContainer &headers) const = 0;

	/** Unpack a block; out is already sized to the unpacked size. */
	virtual bool unpack(const Common::Array<uint8> &packed,
		Common::Array<uint8> &out) const = 0;

	/**
	 * Convert an unpacked block of a DAX file to the common (DOS) layout.
	 * @return false when the block can't be used on this platform.
	 */
	virtual bool normalize(const Common::Path &file, ContentType type,
		uint8 blockId, Common::Array<uint8> &data) const = 0;

	/**
	 * Give a normalized picture with more than 16 colors one byte a pixel,
	 * the screen color, instead of a nibble.
	 * @return true when it did (DaxBlock::_bytePixels)
	 */
	virtual bool expandColors(ContentType type,
			Common::Array<uint8> &data) const {
		return false;
	}

	/**
	 * Append the files of a DAX family. The pattern holds "%d" where DOS
	 * numbers one file per area ("8x8d%d"); dosIndices is the set of those
	 * numbers as bits, or 0 for a family stored in a single file ("cbody").
	 */
	virtual void familyFiles(const char *pattern, uint16 dosIndices,
		Common::Array<Common::Path> &files) const = 0;

	/** Layout of the game's records (characters, items, effects). */
	virtual const RecordLayout &recordLayout() const {
		return RecordLayout::dos();
	}

	/** Names and layout of the original save files. */
	virtual const SaveFileLayout &saveFileLayout() const;

	/** ECL inline strings are plain text (PC-98) instead of 6-bit packed. */
	virtual bool plainInlineStrings() const { return false; }

	/**
	 * A block id DOS has but this platform shares with another block of the
	 * family (its DOS pattern, "chead"); asked when the id is missing.
	 */
	virtual bool aliasBlock(const char *pattern, uint8 blockId,
		uint8 &target) const {
		return false;
	}

protected:
	/** "8x8d%d" -> "8x8d.dax": the name of a family kept in one file. */
	static Common::String singleFileName(const char *pattern);
};

} // namespace Data
} // namespace Goldbox

#endif
