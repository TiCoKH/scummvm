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

#include "wizardry/gfx/tile_screen.h"

namespace Wizardry {

TileScreen::TileScreen() {
	for (int row = 0; row < kRows; ++row) {
		for (int col = 0; col < kCols; ++col) {
			Tile c = { kBlank, 0, 0, 0 };
			_tiles[row][col] = c;
			_dirty[row][col] = true;
		}
	}
}

void TileScreen::setTile(int col, int row, TileType type, uint16 value, uint8 slot) {
	if (!contains(col, row))
		return;

	const Tile c = { (uint8)type, slot, value, 0 };
	if (!(_tiles[row][col] == c)) {
		_tiles[row][col] = c;
		_dirty[row][col] = true;
	}
}

void TileScreen::setHalves(int col, int row, uint16 left, uint16 right) {
	if (!contains(col, row))
		return;
	if (!left && !right) {
		setBlank(col, row);
		return;
	}

	const Tile c = { kHalves, 0, left, right };
	if (!(_tiles[row][col] == c)) {
		_tiles[row][col] = c;
		_dirty[row][col] = true;
	}
}

void TileScreen::setGlyph(int col, int row, uint16 glyph) {
	if (glyph == 0 || glyph == 32)
		setTile(col, row, kBlank);
	else
		setTile(col, row, kGlyph, glyph);
}

void TileScreen::clear() {
	for (int row = 0; row < kRows; ++row) {
		for (int col = 0; col < kCols; ++col)
			setTile(col, row, kBlank);
	}

	for (uint i = 0; i < _images.size(); ++i)
		_images[i].used = false;
}

bool TileScreen::isLeadByte(byte b) const {
	switch (_coding) {
	case kShiftJis:
		return b >= 0x81 && b <= 0x9f;
	case kPsxCoding:
		return b >= 0x80;
	default:
		return false;
	}
}

int TileScreen::textWidth(const Common::String &str) const {
	if (_coding == kPsxCoding)
		return (str.size() + 1) / 2;

	int width = 0;
	for (uint i = 0; i < str.size(); ++i, ++width) {
		if (isLeadByte(str[i]) && i + 1 < str.size())
			++i;
	}
	return width;
}

Common::String TileScreen::fitText(const Common::String &str, int tiles) const {
	uint end = 0;
	for (uint i = 0; i < str.size();) {
		i += (isLeadByte(str[i]) && i + 1 < str.size()) ? 2 : 1;
		if (textWidth(Common::String(str.c_str(), i)) > tiles)
			break;
		end = i;
	}
	return Common::String(str.c_str(), end);
}

uint16 TileScreen::twoByteGlyph(byte lead, byte trail) {
	// Shift-JIS to a JIS row and cell, counted from 0
	int row = (lead - 0x81) * 2 + 1;
	int cell = trail;
	if (cell >= 0x7f)
		--cell;
	cell -= 0x40;
	if (cell >= 0x5e) {
		cell -= 0x5e;
		++row;
	}

	if (row == 4 && cell >= 0)
		return 0x81 + cell;   // hiragana
	if (row == 5 && cell >= 0)
		return 0xd4 + cell;   // katakana
	return 0;
}

int TileScreen::addImage(const TileImage &image, int col, int row, bool skipBlank) {
	uint slot = 0;
	while (slot < _images.size() && _images[slot].used)
		++slot;
	if (slot == _images.size())
		_images.push_back(Image());

	// The same picture again (each redraw adds it anew) is neither copied
	// nor drawn again; setTile() still marks the squares that change
	Image &entry = _images[slot];
	const bool same = entry.image.cols == image.cols && entry.image.rows == image.rows &&
		entry.image.tileW == image.tileW && entry.image.tileH == image.tileH &&
		entry.image.pixels == image.pixels;
	if (!same)
		entry.image = image;
	entry.col = col;
	entry.row = row;
	entry.used = true;

	for (int y = 0; y < image.rows; ++y) {
		for (int x = 0; x < image.cols; ++x) {
			if (contains(col + x, row + y)) {
				if (skipBlank && image.isTileBlank(x, y))
					continue;
				setTile(col + x, row + y, kImage, y * image.cols + x, slot);
				// The slot may have held another image before
				if (!same)
					_dirty[row + y][col + x] = true;
			}
		}
	}

	return slot;
}

void TileScreen::removeImage(int slot) {
	if (slot < 0 || slot >= (int)_images.size() || !_images[slot].used)
		return;

	const Image &entry = _images[slot];
	for (int y = 0; y < entry.image.rows; ++y) {
		for (int x = 0; x < entry.image.cols; ++x) {
			const int col = entry.col + x, row = entry.row + y;
			if (contains(col, row) && _tiles[row][col].type == kImage && _tiles[row][col].slot == slot)
				setTile(col, row, kBlank);
		}
	}

	_images[slot].used = false;
}

void TileScreen::clearDirty() {
	for (int row = 0; row < kRows; ++row) {
		for (int col = 0; col < kCols; ++col)
			_dirty[row][col] = false;
	}
}

void TileScreen::markAllDirty() {
	for (int row = 0; row < kRows; ++row) {
		for (int col = 0; col < kCols; ++col)
			_dirty[row][col] = true;
	}
}

} // End of namespace Wizardry
