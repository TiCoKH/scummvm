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

#ifndef WIZARDRY_RESOURCES_PSX_PICTURE_H
#define WIZARDRY_RESOURCES_PSX_PICTURE_H

#include "common/array.h"
#include "common/scummsys.h"

namespace Wizardry {

/**
 * A PlayStation TIM picture: 4 or 8 bits a pixel with a colour table, or
 * 15-bit colour. Its pixels are kept as the machine's 15-bit colours.
 */
class PsxPicture {
private:
	uint16 _width = 0, _height = 0;
	Common::Array<uint16> _pixels;

public:
	/** @returns false if the data is not a TIM picture of a known kind */
	bool load(const Common::Array<byte> &tim);

	uint16 width() const { return _width; }
	uint16 height() const { return _height; }

	/** Red in bits 0-4, green 5-9, blue 10-14. 0 is transparent. */
	uint16 pixel(uint x, uint y) const { return _pixels[y * _width + x]; }
};

} // End of namespace Wizardry

#endif
