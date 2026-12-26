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

#include "ultima/ultima3/gfx/fmt/towns_tiles.h"

#include "common/util.h"
#include "ultima/shared/fmt/tiff_loader.h"
#include "ultima/ultima3/data/towns_world.h"

namespace Ultima {
namespace Ultima3 {
namespace Gfx {

// Images in EXTRA.TIF. Towns and castles have two each.
static const int TOWN_IMAGE = 1;
static const int CASTLE_IMAGE = 3;
static const int SHRINE_IMAGE = 5;
static const int GATE_IMAGE = 8;
static const int STATUE_IMAGE = 40;

static const byte RED = 2;

// Images for the sprites from 0x6c on, -1 for none. They are in EXTRA.TIF,
// and in PLAYER.TIF after that.
static const int PLAYER_IMAGE = 64;
static const int8 EXTRA_IMAGES[] = {
	1, 3, 5, 40, 7, 20, 21, 22, 23, 16, 17, 18, 19,	// Places, statue, vehicles
	26, 8, 12, 49, -1, 29, 31, 55,					// Whirlpool, moon gate, pirates
	24, 25, 32, 33, 34, 35, 36, 37, 38, 39,
	42, 43, 44, 45, 46, 47,							// Magic
	PLAYER_IMAGE + 60, PLAYER_IMAGE + 61, PLAYER_IMAGE + 62, PLAYER_IMAGE + 63,
	PLAYER_IMAGE + 63, 13, 14, 15, -1,
	16, 17, 18, 19, 20, 21, 22, 23					// The party's ship and horse
};

bool TownsTiles::load() {
	static_assert(ARRAYSIZE(EXTRA_IMAGES) == kSpriteCount - kFirstExtraSprite,
		"Every sprite needs an image");

	const struct {
		const char *_file;
		Common::Array<byte> &_pixels;
	} SETS[] = {
		{ "MAP3.TIF", _mapTiles },
		{ "PLAYER.TIF", _playerSprites },
		{ "ENEMY.TIF", _enemySprites },
		{ "EXTRA.TIF", _extraTiles }
	};

	for (const auto &set : SETS) {
		set._pixels.resize(kTilesPerSet * kTilePixels);
		if (!Shared::TIFFLoader::loadTiles(set._file, &set._pixels[0], set._pixels.size()))
			return false;
	}

	_redTiles = _mapTiles;
	for (byte &pixel : _redTiles) {
		if (pixel == 1 || pixel == 4 || pixel == 5)
			pixel = RED;
	}
	return true;
}

void TownsTiles::animate() {
	_waterFrame = (_waterFrame + 1) % kWaterFrames;
	if (advanceFlag(_castleCounter, 4))
		_castleFrame ^= 1;
	if (advanceFlag(_townCounter, 3))
		_townFrame ^= 1;
}

void TownsTiles::swapSprite(int sprite) {
	if (sprite >= 0 && sprite < kSpriteCount)
		_swapped[sprite] = !_swapped[sprite];
}

void TownsTiles::drawTile(byte *dest, int pitch, int tile, bool isWorld) const {
	if (tile < 0 || tile >= kTilesPerSet)
		return;

	int image = -1;
	if (tile == Data::TTILE_SHRINE)
		image = isWorld ? SHRINE_IMAGE : STATUE_IMAGE;
	else if (tile == Data::TTILE_TOWN && isWorld)
		image = TOWN_IMAGE + _townFrame;
	else if (tile == Data::TTILE_CASTLE && isWorld)
		image = CASTLE_IMAGE + _castleFrame;
	if (image != -1) {
		drawTile(dest, pitch, Data::TTILE_GRASS, isWorld);
		drawMasked(dest, pitch, &_extraTiles[image * kTilePixels]);
		return;
	}

	const bool scrolls = tile == Data::TTILE_WATER || tile == Data::TTILE_SEA ||
		tile == Data::TTILE_FORCE_FIELD || tile == Data::TTILE_LAVA ||
		tile == Data::TTILE_MARBLE_FLOOR;
	const bool shore = tile >= Data::TTILE_FIRST_SHORE && tile <= Data::TTILE_LAST_SHORE;
	const Common::Array<byte> &tiles = _isRed ? _redTiles : _mapTiles;
	const byte *src = &tiles[tile * kTilePixels];
	const byte *sea = &tiles[Data::TTILE_SEA * kTilePixels];

	for (int y = 0; y < kTileSize; ++y, dest += pitch) {
		// The water moves down by two lines per frame
		const int waterRow = (y + kTileSize - _waterFrame * 2) % kTileSize;
		const byte *row = src + (scrolls ? waterRow : y) * kTileSize;
		for (int x = 0; x < kTileSize; ++x)
			dest[x] = shore ? (row[x] | sea[waterRow * kTileSize + x]) : row[x];
	}
}

void TownsTiles::drawSprite(byte *dest, int pitch, int sprite,
		bool isAnimated) const {
	if (sprite < 0 || sprite >= kSpriteCount)
		return;

	const byte *image = getSpriteImage(sprite + (isAnimated && _swapped[sprite] ? 1 : 0));
	if (image)
		drawMasked(dest, pitch, image);
}

void TownsTiles::drawGate(byte *dest, int pitch, int size) const {
	assert(size >= 0 && size <= 3);
	drawMasked(dest, pitch, &_extraTiles[(GATE_IMAGE + size) * kTilePixels]);
}

const byte *TownsTiles::getSpriteImage(int sprite) const {
	if (sprite < 0 || sprite >= kSpriteCount)
		return nullptr;
	if (sprite < kFirstEnemySprite)
		return &_playerSprites[sprite * kTilePixels];
	if (sprite < kFirstExtraSprite)
		return &_enemySprites[(sprite - kFirstEnemySprite) * kTilePixels];

	const int image = EXTRA_IMAGES[sprite - kFirstExtraSprite];
	if (image >= PLAYER_IMAGE)
		return &_playerSprites[(image - PLAYER_IMAGE) * kTilePixels];
	return image < 0 ? nullptr : &_extraTiles[image * kTilePixels];
}

bool TownsTiles::advanceFlag(int &counter, int restart) {
	const bool change = counter == 0;
	counter = change ? restart : counter - 1;
	return change;
}

void TownsTiles::drawMasked(byte *dest, int pitch, const byte *src) {
	for (int y = 0; y < kTileSize; ++y, dest += pitch) {
		for (int x = 0; x < kTileSize; ++x, ++src) {
			if (*src)
				dest[x] = *src;
		}
	}
}

} // namespace Gfx
} // namespace Ultima3
} // namespace Ultima
