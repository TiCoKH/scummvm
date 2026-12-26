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

#include "ultima/shared/fmt/towns_map_tiles.h"

#include "ultima/shared/fmt/tiff_loader.h"

namespace Ultima {
namespace Shared {

bool TownsMapTiles::loadSet(const char *fileName, byte *dest) {
	return TIFFLoader::loadTiles(fileName, dest, kTilesPerSet * kTilePixels);
}

void TownsMapTiles::animate() {
	_waterFrame = (_waterFrame + 1) % kWaterFrames;
	if (advanceFlag(_castleCounter, 4))
		_castleFrame ^= 1;
	if (advanceFlag(_townCounter, 3))
		_townFrame ^= 1;
}

void TownsMapTiles::swapSprite(int sprite) {
	if (sprite < 0 || sprite >= (int)_swapped.size())
		return;

	_swapped[sprite] = !_swapped[sprite];
	if (_hasPairs)
		_swapped[sprite ^ 1] = _swapped[sprite];
}

void TownsMapTiles::drawSprite(byte *dest, int pitch, int sprite,
		bool isAnimated) const {
	const int count = _swapped.size();
	if (sprite < 0 || sprite >= count)
		return;

	if (isAnimated && _swapped[sprite])
		sprite = _hasPairs ? sprite ^ 1 : sprite + 1;
	const byte *image = sprite < count ? getSpriteImage(sprite) : nullptr;
	if (image)
		drawMasked(dest, pitch, image);
}

TownsMapTiles::TownsMapTiles(int spriteCount, bool hasPairs) : _hasPairs(hasPairs) {
	_swapped.resize(spriteCount, false);
}

void TownsMapTiles::drawGround(byte *dest, int pitch, const byte *src, bool scrolls,
		const byte *water) const {
	for (int y = 0; y < kTileSize; ++y, dest += pitch) {
		// The water moves down by two lines per frame
		const int waterRow = (y + kTileSize - _waterFrame * 2) % kTileSize;
		const byte *row = src + (scrolls ? waterRow : y) * kTileSize;
		for (int x = 0; x < kTileSize; ++x)
			dest[x] = water ? (row[x] | water[waterRow * kTileSize + x]) : row[x];
	}
}

void TownsMapTiles::drawMasked(byte *dest, int pitch, const byte *src) {
	for (int y = 0; y < kTileSize; ++y, dest += pitch) {
		for (int x = 0; x < kTileSize; ++x, ++src) {
			if (*src)
				dest[x] = *src;
		}
	}
}

bool TownsMapTiles::advanceFlag(int &counter, int restart) {
	const bool change = counter == 0;
	counter = change ? restart : counter - 1;
	return change;
}

} // namespace Shared
} // namespace Ultima
