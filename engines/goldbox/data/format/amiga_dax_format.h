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

#ifndef GOLDBOX_DATA_FORMAT_AMIGA_DAX_FORMAT_H
#define GOLDBOX_DATA_FORMAT_AMIGA_DAX_FORMAT_H

#include "goldbox/data/format/dax_format.h"

namespace Goldbox {
namespace Data {

/**
 * Amiga DAX files: big-endian directory, ByteKiller-style packing, one file
 * per family, pictures and tiles as 4 bitplanes.
 */
class AmigaDaxFormat : public DaxFormat {
public:
	void parseHeaders(Common::ReadStream &stream,
		DaxHeaderContainer &headers) const override;
	bool unpack(const Common::Array<uint8> &packed,
		Common::Array<uint8> &out) const override;
	bool normalize(const Common::Path &file, ContentType type,
		uint8 blockId, Common::Array<uint8> &data) const override;
	void familyFiles(const char *pattern, uint16 dosIndices,
		Common::Array<Common::Path> &files) const override;
	void addAliases(const Common::Path &file,
		DaxBlockContainer &container) const override;
	const RecordLayout &recordLayout() const override;
	const SaveFileLayout &saveFileLayout() const override;

private:
	/**
	 * Rewrite a planar picture or tile block as a DOS block: 17-byte header
	 * and 4-bit packed pixels. Tile sets hold two tiles per Amiga item.
	 * Pictures narrower than padWidth are centered on a padWidth picture.
	 */
	static bool planarToDos(uint8 blockId, bool tilePairs, uint padWidth,
		Common::Array<uint8> &data);

	/**
	 * Rewrite an animation (PIC, SPRIT) as DOS frames. Amiga: a BE long
	 * frame count, then per frame a long delay and a planar picture whose
	 * two spare header words are the frame position in cells. PIC frames
	 * after the first are XOR deltas per plane, which is the same as the
	 * DOS XOR of 4-bit colors, so they convert as they are.
	 */
	static bool animToDos(uint8 blockId, Common::Array<uint8> &data);
};

} // namespace Data
} // namespace Goldbox

#endif
