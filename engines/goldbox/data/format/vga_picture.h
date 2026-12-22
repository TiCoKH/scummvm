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
#ifndef GOLDBOX_DATA_FORMAT_VGA_PICTURE_H
#define GOLDBOX_DATA_FORMAT_VGA_PICTURE_H

#include "common/array.h"
#include "common/ptr.h"
#include "common/scummsys.h"

namespace Goldbox {
namespace Data {

/**
 * The part of the screen palette that a VGA picture is drawn with. Each kind
 * of picture has its own part, so that the kinds can share a screen.
 */
struct VgaColors {
	uint first = 0;
	Common::Array<byte> rgb;

	uint count() const { return rgb.size() / 3; }
};

typedef Common::SharedPtr<VgaColors> VgaColorsPtr;

/**
 * Turn a VGA picture or animation (Pools of Darkness, Treasures) into the
 * common layout with one byte a pixel, the screen color. The frames of an
 * animation are written out complete. A block that only has colors leaves
 * no data.
 * @param colors The colors of the picture
 * @return false for any other block, which stays as it is.
 */
bool expandVga(Common::Array<uint8> &data, VgaColorsPtr &colors);

} // namespace Data
} // namespace Goldbox

#endif // GOLDBOX_DATA_FORMAT_VGA_PICTURE_H
