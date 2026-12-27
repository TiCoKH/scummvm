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

#ifndef WIZARDRY_RESOURCES_CHARSET_H
#define WIZARDRY_RESOURCES_CHARSET_H

#include "common/array.h"
#include "common/scummsys.h"

namespace Wizardry {

/** The glyphs of a graphics set, each one screen tile */
class CharSet {
private:
	uint8 _tileW = 0, _tileH = 0;
	uint _count = 0;
	Common::Array<byte> _pixels;

public:
	/** Makes room for blank glyphs */
	void create(uint8 tileW, uint8 tileH, uint count);

	uint8 tileWidth() const { return _tileW; }
	uint8 tileHeight() const { return _tileH; }

	uint size() const { return _count; }

	const byte *glyph(uint index) const;

	/** The pixels of a glyph to fill in; index below size() */
	byte *glyphPixels(uint index) { return &_pixels[index * _tileW * _tileH]; }
};

} // End of namespace Wizardry

#endif
