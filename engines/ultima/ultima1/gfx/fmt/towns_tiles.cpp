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

#include "ultima/ultima1/gfx/fmt/towns_tiles.h"

#include "ultima/ultima1/data/towns_world.h"

namespace Ultima {
namespace Ultima1 {
namespace Gfx {

// Tiles that aren't drawn from their own image
static const int SCROLLING_TILE = 35;
static const int FIRST_HIDDEN_TILE = 0x40;
static const int LAST_HIDDEN_TILE = 0x4e;
static const int HIDDEN_TILE_IMAGE = 9;

// Two images each, drawn over grass
static const int CITY_SPRITE = 88;
static const int CASTLE_SPRITE = 90;

bool TownsTiles::load() {
	_mapTiles.resize(kTilesPerSet * kTilePixels);
	_sprites.resize(2 * kTilesPerSet * kTilePixels);

	return loadSet("UT1MAP.TIF", &_mapTiles[0]) &&
		loadSet("UT1TILE0.TIF", &_sprites[0]) &&
		loadSet("UT1TILE1.TIF", &_sprites[kTilesPerSet * kTilePixels]);
}

void TownsTiles::drawTile(byte *dest, int pitch, int tile) const {
	if (tile == Data::TTILE_CITY || tile == Data::TTILE_CASTLE) {
		drawTile(dest, pitch, Data::TTILE_GRASS);
		const int image = tile == Data::TTILE_CITY ?
			CITY_SPRITE + _townFrame : CASTLE_SPRITE + _castleFrame;
		drawMasked(dest, pitch, getSpriteImage(image));
		return;
	}

	if (tile >= FIRST_HIDDEN_TILE && tile <= LAST_HIDDEN_TILE)
		tile = HIDDEN_TILE_IMAGE;
	if (tile < 0 || tile >= kTilesPerSet)
		return;

	const bool scrolls = tile == Data::TTILE_WATER ||
		tile == Data::TTILE_COAST || tile == SCROLLING_TILE;
	const bool shore = tile >= Data::TTILE_FIRST_SHORE && tile <= Data::TTILE_LAST_SHORE;
	drawGround(dest, pitch, &_mapTiles[tile * kTilePixels], scrolls,
		shore ? &_mapTiles[Data::TTILE_COAST * kTilePixels] : nullptr);
}

const byte *TownsTiles::getSpriteImage(int sprite) const {
	return &_sprites[sprite * kTilePixels];
}

} // namespace Gfx
} // namespace Ultima1
} // namespace Ultima
