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

#include "ultima/ultima2/gfx/fmt/towns_overview.h"

#include "ultima/shared/fmt/towns_dungeon_view.h"
#include "ultima/ultima2/data/towns_dungeon.h"
#include "ultima/ultima2/data/towns_map.h"

namespace Ultima {
namespace Ultima2 {
namespace Gfx {

// Rows of four bits per pixel, the leftmost pixel in the lowest bits
static const uint32 PATTERNS[][TownsOverview::kCellSize] = {
	{ 0x33333, 0x33333, 0x33333, 0x33333, 0x33333 },
	{ 0x77777, 0x77777, 0x77777, 0x77777, 0x77777 },
	{ 0x11111, 0x11111, 0x11111, 0x11111, 0x11111 },
	{ 0x44444, 0x44444, 0x44444, 0x44444, 0x44444 },
	{ 0x04044, 0x40404, 0x04040, 0x40404, 0x04040 },
	{ 0x55555, 0x55555, 0x55555, 0x55555, 0x55555 },
	{ 0x66666, 0x66666, 0x66666, 0x66666, 0x66666 },
	{ 0x62626, 0x26262, 0x62626, 0x26262, 0x62626 },
	{ 0x22222, 0x22222, 0x22222, 0x22222, 0x22222 },
	{ 0x12121, 0x21212, 0x12121, 0x21212, 0x12121 }
};

// Two values per row in the same format
static const uint32 IMAGES[][TownsOverview::kSquareSize * 2] = {
	{
		0x11111111, 0x11111111, 0x11111111, 0x11111111,
		0x11111111, 0x11111111, 0x11111111, 0x11111111,
		0x11111111, 0x11111111, 0x11111111, 0x11111111,
		0x11111111, 0x11111111, 0x11111111, 0x11111111,
		0x11111111, 0x11111111, 0x11111111, 0x11111111,
		0x11111111, 0x11111111, 0x11111111, 0x11111111,
		0x11111111, 0x11111111, 0x11111111, 0x11111111,
		0x11111111, 0x11111111, 0x11111111, 0x11111111
	},
	{
		0x66661111, 0x11116666, 0x66666611, 0x11666666,
		0x62226661, 0x16662226, 0x67062661, 0x16670626,
		0x66606266, 0x66006026, 0x67060266, 0x66760626,
		0x66606266, 0x66076026, 0x67060266, 0x66760626,
		0x66600666, 0x66006026, 0x67066066, 0x66760626,
		0x66600666, 0x66006026, 0x67066066, 0x66760626,
		0x66600666, 0x66006026, 0x67060266, 0x66760626,
		0x66666666, 0x66666666, 0x11111111, 0x11111111
	},
	{
		0x55550555, 0x55550555, 0x44450444, 0x44450444,
		0x44450444, 0x44450444, 0x00000000, 0x00000000,
		0x05555555, 0x05555555, 0x04444444, 0x04444445,
		0x04444444, 0x04444445, 0x00000000, 0x00000000,
		0x55550555, 0x55550555, 0x44450444, 0x44450444,
		0x44450444, 0x44450444, 0x00000000, 0x00000000,
		0x05555555, 0x05555555, 0x04444444, 0x04444445,
		0x04444444, 0x04444445, 0x00000000, 0x00000000
	},
	{
		0x11111111, 0x11111111, 0x22211111, 0x11111222,
		0x22222211, 0x11222222, 0x11222221, 0x12222211,
		0x11111221, 0x12211111, 0x11111221, 0x12211111,
		0x11112221, 0x12222111, 0x11122211, 0x11222222,
		0x21122111, 0x11112222, 0x21111111, 0x11111112,
		0x11111111, 0x11111111, 0x21111111, 0x11111112,
		0x22111111, 0x11111122, 0x22111111, 0x11111122,
		0x21111111, 0x11111112, 0x11111111, 0x11111111
	},
	{
		0x77777777, 0x77777777, 0x77777777, 0x77777777,
		0x00707071, 0x17700700, 0x70707711, 0x11770777,
		0x11711111, 0x11111711, 0x11711111, 0x11111711,
		0x70711111, 0x11111777, 0x11711111, 0x11111711,
		0x11711111, 0x11111711, 0x70711111, 0x11111777,
		0x11711111, 0x11111711, 0x11711111, 0x11111711,
		0x70711111, 0x11111777, 0x11711111, 0x11111711,
		0x11711111, 0x11111711, 0x11111111, 0x11111111
	},
	{
		0x11111111, 0x11111111, 0x11711111, 0x11111711,
		0x11711111, 0x11111711, 0x70711111, 0x11111777,
		0x11711111, 0x11111711, 0x11711111, 0x11111711,
		0x70711111, 0x11111777, 0x11711111, 0x11111711,
		0x11711111, 0x11111711, 0x70711111, 0x11111777,
		0x11711111, 0x11111711, 0x11711111, 0x11111711,
		0x70707711, 0x11770777, 0x00707071, 0x17700700,
		0x77777777, 0x77777777, 0x77777777, 0x77777777
	},
	{
		0x77777777, 0x77777777, 0x77777777, 0x77777777,
		0x00707071, 0x17700700, 0x70707711, 0x11770777,
		0x11711111, 0x11111711, 0x11711111, 0x11111711,
		0x70711111, 0x11111777, 0x11711111, 0x11111711,
		0x11711111, 0x11111711, 0x70711111, 0x11111777,
		0x11711111, 0x11111711, 0x11711111, 0x11111711,
		0x70707711, 0x11770777, 0x00707071, 0x17700700,
		0x77777777, 0x77777777, 0x77777777, 0x77777777
	}
};

void TownsOverview::drawMap(const Data::TownsMap &map) {
	setSize(Data::TOWNS_MAP_SIZE * kCellSize);
	for (int y = 0; y < _size; ++y) {
		for (int x = 0; x < _size; ++x) {
			const int pattern = getPattern(map.getTile(x / kCellSize, y / kCellSize));
			_pixels[y * _size + x] =
				(PATTERNS[pattern][y % kCellSize] >> (x % kCellSize * 4)) & 0xf;
		}
	}
}

void TownsOverview::drawLevel(const byte *tiles) {
	const int TILES = Data::TownsDungeon::kSize;
	const int VALUE_PIXELS = 8;

	// The first row and column are repeated at the other edges
	setSize((TILES + 1) * kSquareSize);
	for (int y = 0; y < _size; ++y) {
		for (int x = 0; x < _size; ++x) {
			const int column = x / kSquareSize % TILES;
			const int row = y / kSquareSize % TILES;
			const int pixel = x % kSquareSize;
			const uint32 value = IMAGES[getImage(tiles[row * TILES + column])]
				[y % kSquareSize * 2 + pixel / VALUE_PIXELS];
			_pixels[y * _size + x] = (value >> (pixel % VALUE_PIXELS * 4)) & 0xf;
		}
	}
}

void TownsOverview::setSize(int size) {
	_size = size;
	_pixels.resize(size * size);
}

int TownsOverview::getPattern(byte tile) {
	if (tile >= Data::TTILE_FIRST_SHORE && tile <= Data::TTILE_LAST_SHORE)
		return 2;
	if (tile >= Data::TTILE_COUNTER && tile <= Data::TTILE_LETTER_Z)
		return 5;

	switch (tile) {
	case Data::TTILE_WATER:
	case Data::TTILE_SEA:
		return 2;
	case Data::TTILE_GRASS:
	case Data::TTILE_CLOSED_GATE:
		return 6;
	case Data::TTILE_BUSH:
		return 3;
	case Data::TTILE_WOODS:
		return 4;
	case Data::TTILE_MOUNTAIN:
	case Data::TTILE_FLOOR:
	case Data::TTILE_DOOR:
		return 7;
	case Data::TTILE_DUNGEON:
	case Data::TTILE_TOWNE:
	case Data::TTILE_CASTLE:
	case Data::TTILE_VILLAGE:
	case Data::TTILE_TOWER:
		return 0;
	case Data::TTILE_FORCE_FIELD:
		return 8;
	default:
		return 9;
	}
}

int TownsOverview::getImage(byte tile) {
	switch (tile) {
	case Shared::TDUNGEON_FLOOR:
		return 0;
	case Shared::TDUNGEON_DOOR:
		return 1;
	case Shared::TDUNGEON_WALL:
	case Shared::TDUNGEON_SECRET_DOOR:
		return 2;
	case Shared::TDUNGEON_LADDER_UP:
		return 4;
	case Shared::TDUNGEON_LADDER_DOWN:
		return 5;
	case Shared::TDUNGEON_LADDER_BOTH:
		return 6;
	default:	// Chest
		return 3;
	}
}

} // namespace Gfx
} // namespace Ultima2
} // namespace Ultima
