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
 * Assisted-by: Claude:claude-opus-4.6
 */

#include "goldbox/poolrad/wilderness_atlas.h"
#include "common/array.h"
#include "common/endian.h"
#include "common/stream.h"
#include "common/textconsole.h"

namespace Goldbox {
namespace Poolrad {

namespace {

const uint32 kMapSize = WildernessAtlas::kRows * WildernessAtlas::kCols;
// A region window is 16 columns wide.
const int kRegionWidth = 16;
// The map uses most of the 255 icons; this rejects runs of other data.
const int kMinDistinctIcons = 64;
const uint32 kSpecialEntrySize = 6;

} // anonymous namespace

WildernessAtlas::WildernessAtlas() {
	clear();
}

bool WildernessAtlas::load(Common::SeekableReadStream &program,
		bool bigEndian) {
	clear();
	const int64 size = program.size();
	if (size <= 0 || !program.seek(0))
		return false;

	Common::Array<byte> data;
	data.resize(static_cast<uint>(size));
	if (program.read(data.data(), data.size()) != data.size())
		return false;

	if (!findMap(data.data(), data.size())) {
		warning("WildernessAtlas: overworld map not found in the program");
		return false;
	}
	_loaded = true;
	_hasSpecials = findSpecials(data.data(), data.size(), bigEndian);
	if (!_hasSpecials)
		warning("WildernessAtlas: special squares not found in the program");
	return true;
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

bool WildernessAtlas::findMap(const byte *data, uint32 size) {
	if (size < kMapSize + kRegions)
		return false;

	for (uint32 at = 0; at + kMapSize + kRegions <= size; ++at) {
		// The region columns follow the map: 0, then rising, the last window
		// still inside the map.
		const byte *cols = data + at + kMapSize;
		if (cols[0] != 0 || cols[1] <= cols[0] || cols[2] <= cols[1] ||
				cols[2] + kRegionWidth > kCols)
			continue;

		// Every cell holds a one-based icon id.
		bool seen[256];
		memset(seen, 0, sizeof(seen));
		int distinct = 0;
		uint32 i = 0;
		for (; i < kMapSize; ++i) {
			const byte id = data[at + i];
			if (id == 0)
				break;
			if (!seen[id]) {
				seen[id] = true;
				++distinct;
			}
		}
		if (i < kMapSize || distinct < kMinDistinctIcons)
			continue;

		memcpy(_grid, data + at, kMapSize);
		memcpy(_columns, cols, kRegions);
		return true;
	}
	return false;
}

bool WildernessAtlas::findSpecials(const byte *data, uint32 size,
		bool bigEndian) {
	const uint32 tableSize = kSpecialCount * kSpecialEntrySize;
	for (uint32 at = 0; at + tableSize <= size; ++at) {
		Special found[kSpecialCount];
		int i = 0;
		for (; i < kSpecialCount; ++i) {
			const byte *entry = data + at + i * kSpecialEntrySize;
			const uint16 x = bigEndian ? READ_BE_UINT16(entry)
				: READ_LE_UINT16(entry);
			const uint16 y = bigEndian ? READ_BE_UINT16(entry + 2)
				: READ_LE_UINT16(entry + 2);
			const uint16 icon = bigEndian ? READ_BE_UINT16(entry + 4)
				: READ_LE_UINT16(entry + 4);
			if (x >= kCols || y >= kRows || icon == 0 || icon > 256 ||
					icon == terrainIdAt(x, y))
				break;
			bool repeated = false;
			for (int j = 0; j < i; ++j)
				repeated = repeated || (found[j].col == x && found[j].row == y);
			if (repeated)
				break;
			found[i].col = static_cast<uint8>(x);
			found[i].row = static_cast<uint8>(y);
			found[i].icon = icon;
		}
		if (i == kSpecialCount) {
			memcpy(_specials, found, sizeof(_specials));
			return true;
		}
	}
	return false;
}

} // namespace Poolrad
} // namespace Goldbox
