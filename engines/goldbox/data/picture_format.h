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

#ifndef GOLDBOX_DATA_PICTURE_FORMAT_H
#define GOLDBOX_DATA_PICTURE_FORMAT_H

#include "common/array.h"
#include "common/scummsys.h"

namespace Goldbox {
namespace Data {

/** The picture layouts of the DOS games. */
enum class PictureFormat {
	kUnknown,
	kPaletteOnly,  ///< Colors without a picture
	kEga,          ///< Two pixels a byte
	kPlanes,       ///< Five bit planes and a color map (Gateway)
	kVga,          ///< One byte a pixel, with VGA and EGA colors
	kEgaAnim,
	kPlanesAnim,
	kVgaAnim       ///< Frames packed one by one
};

/**
 * The format of an unpacked picture block. A format is only given when its
 * header accounts for every byte of the block.
 */
PictureFormat identifyPicture(const Common::Array<uint8> &data);

const char *pictureFormatName(PictureFormat format);

} // namespace Data
} // namespace Goldbox

#endif // GOLDBOX_DATA_PICTURE_FORMAT_H
