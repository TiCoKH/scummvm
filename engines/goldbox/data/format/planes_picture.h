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

#ifndef GOLDBOX_DATA_FORMAT_PLANES_PICTURE_H
#define GOLDBOX_DATA_FORMAT_PLANES_PICTURE_H

#include "common/array.h"
#include "common/scummsys.h"

namespace Goldbox {
namespace Data {

/**
 * The screen colors above the 16 EGA colors. The RGB values that pictures
 * bring along get an entry when they are first used and keep it, as drawn
 * surfaces hold the entry numbers.
 */
class PictureColors {
public:
	static const uint kFirst = 16;
	static const uint kMaxCount = 239; ///< 255 is the see-through color

	/**
	 * The screen color of an RGB value; the nearest one if all entries are
	 * taken.
	 */
	uint8 screenColor(uint8 red, uint8 green, uint8 blue);

	/** Number of entries taken. */
	uint count() const { return _rgb.size() / 3; }

	/** RGB values from screen color kFirst on. */
	const byte *rgb() const { return _rgb.data(); }

private:
	Common::Array<byte> _rgb;
};

/**
 * Turn a five plane picture or animation (Gateway) into the common layout
 * with one byte a pixel. Its colors 0-15 stay the EGA colors; 16-31, which
 * each picture brings as RGB values, get screen colors of their own.
 * @param changes Later frames hold the change against the first one (PIC,
 *                FINAL); they are written out complete.
 * @return false for any other block, which stays as it is.
 */
bool expandPlanes(Common::Array<uint8> &data, bool changes,
	PictureColors &screenColors);

} // namespace Data
} // namespace Goldbox

#endif // GOLDBOX_DATA_FORMAT_PLANES_PICTURE_H
