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

#include "goldbox/poolrad/wilderness_atlas.h"

namespace Goldbox {
namespace Poolrad {

WildernessAtlas::WildernessAtlas() {
	clear();
}

void WildernessAtlas::load() {
	memcpy(_grid, kWildernessMap, sizeof(_grid));
	memcpy(_columns, kWildernessRegionColumns, sizeof(_columns));
	memcpy(_specials, kWildernessSpecials, sizeof(_specials));
	_loaded = true;
	_hasSpecials = true;
}

void WildernessAtlas::clear() {
	_loaded = false;
	_hasSpecials = false;
	memset(_grid, 0, sizeof(_grid));
	memset(_columns, 0, sizeof(_columns));
	memset(_specials, 0, sizeof(_specials));
}

uint8 WildernessAtlas::terrainIdAt(int atlasX, int atlasY) const {
	if (atlasX < 0 || atlasX >= kCols || atlasY < 0 || atlasY >= kRows)
		return 0;
	return _grid[atlasY * kCols + atlasX];
}

uint8 WildernessAtlas::regionColumn(int region) const {
	return (region >= 0 && region < kRegions) ? _columns[region] : 0;
}

int WildernessAtlas::specialAt(int atlasX, int atlasY, uint16 &icon) const {
	icon = 0;
	if (!_hasSpecials)
		return -1;
	for (int i = 0; i < kSpecialCount; ++i) {
		if (_specials[i].col == atlasX && _specials[i].row == atlasY) {
			icon = _specials[i].icon;
			return i;
		}
	}
	return -1;
}

} // namespace Poolrad
} // namespace Goldbox
