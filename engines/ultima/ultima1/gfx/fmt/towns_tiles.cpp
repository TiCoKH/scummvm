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

#include "common/file.h"
#include "common/textconsole.h"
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

void TownsTiles::animate() {
	_waterFrame = (_waterFrame + 1) % kWaterFrames;
	if (advanceFlag(_castleCounter, 4))
		_castleFrame ^= 1;
	if (advanceFlag(_cityCounter, 3))
		_cityFrame ^= 1;
}

void TownsTiles::swapSprite(int sprite) {
	if (sprite >= 0 && sprite < 2 * kTilesPerSet)
		_swapped[sprite / 2] = !_swapped[sprite / 2];
}

void TownsTiles::drawTile(byte *dest, int pitch, int tile) const {
	if (tile == Data::TTILE_CITY || tile == Data::TTILE_CASTLE) {
		drawTile(dest, pitch, Data::TTILE_GRASS);
		const int image = tile == Data::TTILE_CITY ?
			CITY_SPRITE + _cityFrame : CASTLE_SPRITE + _castleFrame;
		drawMasked(dest, pitch, image);
		return;
	}

	if (tile >= FIRST_HIDDEN_TILE && tile <= LAST_HIDDEN_TILE)
		tile = HIDDEN_TILE_IMAGE;
	if (tile < 0 || tile >= kTilesPerSet)
		return;

	const bool scrolls = tile == Data::TTILE_WATER ||
		tile == Data::TTILE_COAST || tile == SCROLLING_TILE;
	const bool shore = tile >= Data::TTILE_FIRST_SHORE && tile <= Data::TTILE_LAST_SHORE;
	const byte *src = &_mapTiles[tile * kTilePixels];
	const byte *water = &_mapTiles[Data::TTILE_COAST * kTilePixels];

	for (int y = 0; y < kTileSize; ++y, dest += pitch) {
		// The water moves down by two lines per frame
		const int waterRow = (y + kTileSize - _waterFrame * 2) % kTileSize;
		const byte *row = src + (scrolls ? waterRow : y) * kTileSize;
		for (int x = 0; x < kTileSize; ++x)
			dest[x] = shore ? (row[x] | water[waterRow * kTileSize + x]) : row[x];
	}
}

void TownsTiles::drawSprite(byte *dest, int pitch, int sprite) const {
	if (sprite < 0 || sprite >= 2 * kTilesPerSet)
		return;

	drawMasked(dest, pitch, sprite ^ (_swapped[sprite / 2] ? 1 : 0));
}

bool TownsTiles::loadSet(const char *fileName, byte *dest) {
	// The TIFF header is ignored, as not all of the files have a valid one
	const int kHeaderSize = 512;

	Common::File f;
	if (!f.open(fileName) || !f.seek(kHeaderSize) ||
			f.size() - kHeaderSize < kTilesPerSet * kTilePixels / 2) {
		warning("TownsTiles: Could not read '%s'", fileName);
		return false;
	}

	for (int i = 0; i < kTilesPerSet * kTilePixels; i += 2) {
		const byte pixels = f.readByte();
		dest[i] = pixels & 15;
		dest[i + 1] = pixels >> 4;
	}
	return !f.err();
}

bool TownsTiles::advanceFlag(int &counter, int restart) {
	const bool change = counter == 0;
	counter = change ? restart : counter - 1;
	return change;
}

void TownsTiles::drawMasked(byte *dest, int pitch, int image) const {
	const byte *src = &_sprites[image * kTilePixels];
	for (int y = 0; y < kTileSize; ++y, dest += pitch) {
		for (int x = 0; x < kTileSize; ++x, ++src) {
			if (*src)
				dest[x] = *src;
		}
	}
}

} // namespace Gfx
} // namespace Ultima1
} // namespace Ultima
