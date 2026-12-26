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

#include "ultima/ultima2/gfx/fmt/towns_tiles.h"

#include "common/util.h"
#include "ultima/ultima2/data/towns_world.h"

namespace Ultima {
namespace Ultima2 {
namespace Gfx {

static const char *const MAP_TILE_FILES[] = {
	"MAP2_1.TIF", "MAP2_2.TIF", "MAP2_3.TIF"
};

// Two images each in EXTRA.TIF, drawn over grass
static const int TOWNE_IMAGE = 1;
static const int CASTLE_IMAGE = 3;

// Images in EXTRA.TIF for the sprites from 0x6c on, -1 for none
static const int8 EXTRA_IMAGES[] = {
	1, 3, 7, 20, 21, 22, 23, 16, 17, 18, 19, 61,	// Places, horse, frigate, door
	49, 50, 31, 55,									// Pirates, and in the dungeons
	34, 35, 36, 37, 38, 39,							// Cannon ball that explodes
	42, 43, 44, 45, 46, 47,							// Magic
	-1, -1, -1, -1,
	16, 17, 18, 19, 20, 21, 22, 23,					// The player's frigate and horse
	57, 57, 58, 58, 62, 63, 59, 60					// Plane, rocket, weapon and armour
};

static const int SHORE_TILES = Data::TTILE_LAST_SHORE - Data::TTILE_FIRST_SHORE + 1;

bool TownsTiles::load() {
	_playerSprites.resize(kTilesPerSet * kTilePixels);
	_enemySprites.resize(kTilesPerSet * kTilePixels);
	_extraTiles.resize(kTilesPerSet * kTilePixels);

	if (!loadMapTiles(0) ||
			!loadSet("PLAYER.TIF", &_playerSprites[0]) ||
			!loadSet("ENEMY2.TIF", &_enemySprites[0]) ||
			!loadSet("EXTRA.TIF", &_extraTiles[0]))
		return false;

	// The planets use the shores of the eras too
	const byte *shores = &_mapTiles[Data::TTILE_FIRST_SHORE * kTilePixels];
	_shoreTiles.resize(SHORE_TILES * kTilePixels);
	Common::copy(shores, shores + _shoreTiles.size(), &_shoreTiles[0]);
	return true;
}

bool TownsTiles::loadMapTiles(int set) {
	assert(set >= 0 && set < ARRAYSIZE(MAP_TILE_FILES));
	_mapTiles.resize(kTilesPerSet * kTilePixels);
	return loadSet(MAP_TILE_FILES[set], &_mapTiles[0]);
}

void TownsTiles::drawTile(byte *dest, int pitch, int tile) const {
	if (tile == Data::TTILE_TOWNE || tile == Data::TTILE_CASTLE) {
		const int image = tile == Data::TTILE_TOWNE ?
			TOWNE_IMAGE + _townFrame : CASTLE_IMAGE + _castleFrame;
		drawTile(dest, pitch, Data::TTILE_GRASS);
		drawMasked(dest, pitch, &_extraTiles[image * kTilePixels]);
		return;
	}

	if (tile < 0 || tile >= kTilesPerSet)
		return;

	const bool scrolls = tile == Data::TTILE_WATER || tile == Data::TTILE_SEA ||
		tile == Data::TTILE_FORCE_FIELD || tile == Data::TTILE_MARSH;
	const bool shore = tile >= Data::TTILE_FIRST_SHORE && tile <= Data::TTILE_LAST_SHORE;
	const byte *src = shore ?
		&_shoreTiles[(tile - Data::TTILE_FIRST_SHORE) * kTilePixels] :
		&_mapTiles[tile * kTilePixels];
	drawGround(dest, pitch, src, scrolls,
		shore ? &_mapTiles[Data::TTILE_SEA * kTilePixels] : nullptr);
}

const byte *TownsTiles::getSpriteImage(int sprite) const {
	if (sprite < kFirstEnemySprite)
		return &_playerSprites[sprite * kTilePixels];
	if (sprite < kFirstExtraSprite)
		return &_enemySprites[(sprite - kFirstEnemySprite) * kTilePixels];
	const int image = EXTRA_IMAGES[sprite - kFirstExtraSprite];
	return image < 0 ? nullptr : &_extraTiles[image * kTilePixels];
}

} // namespace Gfx
} // namespace Ultima2
} // namespace Ultima
