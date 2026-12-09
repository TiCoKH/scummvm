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

#include "wizardry/resources/psx_picture.h"
#include "common/endian.h"

namespace Wizardry {

bool PsxPicture::load(const Common::Array<byte> &tim) {
	enum {
		kTag = 0x10,
		kHasClut = 8,
		kBlockHeader = 12
	};
	enum Depth {
		kDepth4,
		kDepth8,
		kDepth15
	};

	_width = _height = 0;
	_pixels.clear();
	if (tim.size() < 8 || READ_LE_UINT32(&tim[0]) != kTag)
		return false;

	const uint32 flags = READ_LE_UINT32(&tim[4]);
	const uint depth = flags & 7;
	if (depth > kDepth15)
		return false;

	uint pos = 8;
	Common::Array<uint16> clut;
	if (flags & kHasClut) {
		if (pos + kBlockHeader > tim.size())
			return false;
		const uint32 size = READ_LE_UINT32(&tim[pos]);
		const uint colours = READ_LE_UINT16(&tim[pos + 8]) * READ_LE_UINT16(&tim[pos + 10]);
		if (size < kBlockHeader + colours * 2 || pos + size > tim.size())
			return false;
		// A picture with more than one table uses the first
		clut.resize(colours);
		for (uint i = 0; i < colours; ++i)
			clut[i] = READ_LE_UINT16(&tim[pos + kBlockHeader + i * 2]);
		pos += size;
	} else if (depth != kDepth15) {
		return false;
	}

	// The size at the start of the pixel block is not always right: the
	// title's large pictures keep only its low 16 bits
	if (pos + kBlockHeader > tim.size())
		return false;
	const uint words = READ_LE_UINT16(&tim[pos + 8]);
	const uint height = READ_LE_UINT16(&tim[pos + 10]);
	const byte *src = &tim[pos + kBlockHeader];
	if (pos + kBlockHeader + words * 2 * height > tim.size())
		return false;

	const uint width = (depth == kDepth4) ? words * 4 : (depth == kDepth8 ? words * 2 : words);
	_pixels.resize(width * height);
	for (uint y = 0; y < height; ++y) {
		const byte *row = src + y * words * 2;
		for (uint x = 0; x < width; ++x) {
			uint16 colour;
			if (depth == kDepth15) {
				colour = READ_LE_UINT16(row + x * 2);
			} else {
				const uint index = (depth == kDepth4) ? ((row[x / 2] >> ((x & 1) * 4)) & 15) : row[x];
				colour = index < clut.size() ? clut[index] : 0;
			}
			_pixels[y * width + x] = colour;
		}
	}

	_width = width;
	_height = height;
	return true;
}

} // End of namespace Wizardry
