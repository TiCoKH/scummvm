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

#include "common/endian.h"
#include "wizardry/gfx/psx_font.h"
#include "wizardry/resources/mtm_file.h"

namespace Wizardry {

enum {
	kTimMagic = 0x10,
	kTimDirect = 2,      // 16 bits a pixel, no colour table
	kAreaWords = 256,    // the image covers video memory x 768 to 1023
	kPagePixels = 256,   // 4-bit pixels in a texture page
	kCellsPerPage = 21,
	kCellsPerBand = 84,
	kFirstRow = 5        // rows 0 to 4 hold the colour tables
};

bool PsxFont::open(const char *name) {
	_words.clear();
	_rows = 0;

	MtmFile pack;
	Common::Array<byte> tim;
	if (!pack.open(name) || !pack.entry(0, tim) || tim.size() < 20)
		return false;
	if (READ_LE_UINT32(&tim[0]) != kTimMagic || (READ_LE_UINT32(&tim[4]) & 0xf) != kTimDirect)
		return false;

	const uint width = READ_LE_UINT16(&tim[16]), height = READ_LE_UINT16(&tim[18]);
	if (width != kAreaWords || tim.size() < 20 + width * height * 2)
		return false;

	_words.resize(width * height);
	for (uint i = 0; i < _words.size(); ++i)
		_words[i] = READ_LE_UINT16(&tim[20 + i * 2]);
	_rows = height;
	return true;
}

bool PsxFont::pixel(uint page, uint x, uint y, uint plane) const {
	x += page * kPagePixels;
	const uint value = (_words[y * kAreaWords + x / 4] >> (4 * (x % 4))) & 0xf;
	// Colour table "plane" in the first row, 16 entries; black is clear
	return _words[16 * plane + value] != 0;
}

bool PsxFont::drawCell(uint u, uint v, uint w, uint page, uint plane, byte *dst, uint pitch,
		uint width, uint height, uint left) const {
	if (v + kCellSize > _rows || page > 3)
		return false;

	for (uint y = 0; y < height; ++y) {
		for (uint x = 0; x < width; ++x) {
			const uint gx = x - left;
			dst[y * pitch + x] = (x >= left && gx < w && y < kCellSize && pixel(page, u + gx, v + y, plane)) ? 1 : 0;
		}
	}
	return true;
}

bool PsxFont::drawChar(uint16 code, byte *dst, uint pitch, uint width, uint height) const {
	if (_words.empty() || code < 0x8000)
		return false;

	const uint trail = code & 0xff;
	const int index = (int)trail - ((trail & 0x80) ? 0x60 : 0x30) + ((code >> 1) & 0x1f80);
	if (index < 0)
		return false;

	const uint cell = (index >> 2) % kCellsPerBand;
	const uint band = (index >> 2) / kCellsPerBand;
	return drawCell((cell % kCellsPerPage) * kCellSize, kFirstRow + band * kCellSize, kCellSize,
		cell / kCellsPerPage, index & 3, dst, pitch, width, height, 0);
}

bool PsxFont::drawNarrow(byte c, byte *dst, uint pitch, uint width, uint height) const {
	if (_words.empty() || c >= 0x80)
		return false;

	const uint cell = c >> 3;
	const uint left = (width > kNarrowWidth) ? (width - kNarrowWidth) / 2 : 0;
	return drawCell((cell % kCellsPerPage) * kCellSize + (c & 1) * kNarrowWidth, kFirstRow, kNarrowWidth,
		cell / kCellsPerPage, (c >> 1) & 3, dst, pitch, width, height, left);
}

} // End of namespace Wizardry
