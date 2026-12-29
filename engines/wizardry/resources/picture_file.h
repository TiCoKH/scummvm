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

#ifndef WIZARDRY_RESOURCES_PICTURE_FILE_H
#define WIZARDRY_RESOURCES_PICTURE_FILE_H

#include "wizardry/profile.h"
#include "wizardry/resources/tile_image.h"

namespace Wizardry {

/** The picture file of a graphics set */
class PictureFile {
private:
	struct Entry {
		uint32 offset;
		uint32 size;
	};

	Common::Array<byte> _data;
	Common::Array<Entry> _index;
	uint8 _cols = 0, _rows = 0;
	uint8 _tileW = 0, _tileH = 0;
	uint8 _planes = 1;
	uint8 _layout = kPixelsNone;
	uint8 _packing = kPicturesPlain;

	uint pictureDataSize() const {
		return _cols * _rows * tileDataSize(_tileH, _planes);
	}

	/** Size of a plain record */
	uint recordSize() const;

	bool readTable(const Common::Array<byte> &interp);
	void walkPictures();
	void readFileTable();

	/** Undoes the zero suppression; the number of source bytes used */
	static uint unpack(const byte *src, uint srcSize, Common::Array<byte> &dst, uint groups);

	/** Undoes the run lengths of one part of a picture; false if it is damaged */
	static bool unpackRuns(const byte *src, uint srcSize, Common::Array<byte> &dst);

	void loadC64(const byte *record, TileImage &image) const;
	bool loadRuns(const byte *src, uint srcSize, TileImage &image) const;

public:
	bool open(const Profile &profile, const GfxSet &gfx);

	uint size() const { return _index.size(); }

	/** @p id starts at 1 */
	bool load(uint id, TileImage &image) const;
};

} // End of namespace Wizardry

#endif
