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

#ifndef WIZARDRY_RESOURCES_TITLE_IMAGE_H
#define WIZARDRY_RESOURCES_TITLE_IMAGE_H

#include "wizardry/profile.h"
#include "wizardry/resources/tile_image.h"

namespace Wizardry {

/** How a machine's driver takes the rows of the title picture */
struct TitleFormat {
	uint start;      ///< first byte of the file shown
	uint rowBytes;   ///< bytes of each 80-byte row shown
	byte ink;        ///< colour of a set bit in a two-colour picture
};

/**
 * Loads the title picture of a graphics set. It is not stored in tiles but
 * as plain screen rows of 80 bytes; its size is a whole number of tiles all
 * the same: 35 x 7 on the IBM-PC, 40 x 7 on the Japanese machines.
 *
 * The IBM-PC driver shows it at tile (2, 2). The PC-98 driver of I to III
 * copies its whole rows from tile row 2, so its place across is in the
 * data. The other Japanese drivers have not been read yet.
 *
 * @returns false if the set has no title
 */
extern bool loadTitleImage(const GfxSet &gfx, const TitleFormat &format, TileImage &image);

} // End of namespace Wizardry

#endif
