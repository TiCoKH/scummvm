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

#include "ultima/shared/fmt/towns_dungeon_view.h"

#include "ultima/shared/fmt/tiff_loader.h"

namespace Ultima {
namespace Shared {

struct WallPattern {
	byte _x, _y;
	byte _width, _height;
	uint16 _offset;			// In WALL_PATTERN_TILES
};

struct ObjectPattern {
	byte _layer;
	byte _x, _y;
	byte _width, _height;
	uint16 _offset;			// In OBJECT_PATTERN_TILES
};

struct MonsterImage {
	const char *_fileName;
	int _size;
	int _x, _y;
};

// For each distance
static const MonsterImage MONSTER_IMAGES[] = {
	{ "DUNMON1.TIF", 128, 104, 112 },
	{ "DUNMON2.TIF", 64, 136, 144 },
	{ "DUNMON3.TIF", 32, 160, 160 }
};

// Where Ultima I draws the chests on the far right, two squares ahead
static const int ULTIMA1_CHEST_PLACE = 9;
static const int ULTIMA1_CHEST_X = 8;

// Drawn as another tile, and doesn't cover the objects behind it
static const byte OPEN_CORNER = 128;
static const byte OPEN_CORNER_TILE = 44;

static const byte BACKGROUND_TILES[] = { 38, 39, 55, 0, 0, 0, 7, 6, 5, 4, 2 };

// Tiles with openings that the objects behind them can be seen through
static const byte OPEN_TILES[] = { 1, 3, 12, 13, 54, 66, 74, 81, 88, 89, 97 };

// For each place that is visible, first the walls and then the doors
static const WallPattern WALL_PATTERNS[] = {
	{ 3, 5, 2, 1, 0 }, { 4, 5, 1, 1, 2 }, { 5, 5, 1, 1, 3 }, { 6, 5, 1, 1, 4 },
	{ 6, 5, 2, 1, 5 }, { 0, 4, 4, 3, 7 }, { 1, 4, 4, 3, 19 }, { 4, 4, 3, 3, 31 },
	{ 6, 4, 4, 3, 40 }, { 7, 4, 4, 3, 52 }, { 0, 3, 1, 5, 64 }, { 0, 2, 4, 7, 69 },
	{ 2, 2, 7, 7, 97 }, { 7, 2, 4, 7, 146 }, { 10, 3, 1, 5, 174 }, { 0, 0, 0, 0, 0 },
	{ 0, 0, 2, 11, 179 }, { 0, 0, 11, 11, 201 }, { 9, 0, 2, 11, 322 }, { 0, 0, 0, 0, 0 },
	{ 3, 5, 2, 1, 344 }, { 4, 5, 1, 1, 346 }, { 5, 5, 1, 1, 347 }, { 6, 5, 1, 1, 348 },
	{ 6, 5, 2, 1, 349 }, { 0, 4, 4, 3, 351 }, { 1, 4, 4, 3, 363 }, { 4, 4, 3, 3, 375 },
	{ 6, 4, 4, 3, 384 }, { 7, 4, 4, 3, 396 }, { 0, 3, 1, 5, 408 }, { 0, 2, 4, 7, 413 },
	{ 2, 2, 7, 7, 441 }, { 7, 2, 4, 7, 490 }, { 10, 3, 1, 5, 518 }, { 0, 0, 0, 0, 0 },
	{ 0, 0, 2, 11, 523 }, { 0, 0, 11, 10, 545 }, { 9, 0, 2, 11, 655 }, { 0, 0, 0, 0, 0 }
};

static const byte WALL_PATTERN_TILES[] = {
	1, 45, 1, 1, 1, 46, 1, 72, 18, 19, 20, 73, 44, 44, 128, 72,
	10, 11, 12, 64, 65, 64, 36, 72, 64, 73, 44, 65, 72, 72, 52, 65,
	64, 64, 64, 73, 72, 72, 72, 72, 37, 65, 64, 64, 44, 64, 72, 72,
	53, 72, 65, 65, 21, 22, 23, 64, 128, 44, 44, 72, 13, 14, 15, 73,
	20, 44, 44, 44, 3, 8, 8, 26, 0, 16, 16, 50, 27, 9, 8, 34,
	35, 8, 16, 42, 43, 17, 9, 50, 51, 17, 8, 34, 59, 16, 16, 58,
	0, 8, 9, 8, 8, 8, 8, 8, 17, 8, 16, 17, 17, 16, 17, 17,
	17, 9, 17, 17, 9, 17, 16, 17, 8, 16, 17, 8, 17, 9, 17, 17,
	9, 16, 17, 17, 8, 16, 17, 8, 8, 17, 16, 16, 9, 16, 16, 16,
	16, 9, 0, 29, 8, 9, 28, 50, 17, 8, 35, 34, 17, 17, 43, 42,
	16, 17, 51, 50, 9, 16, 60, 34, 8, 8, 0, 61, 16, 16, 21, 44,
	44, 44, 54, 24, 0, 32, 25, 40, 41, 48, 49, 32, 33, 40, 41, 48,
	49, 32, 33, 40, 41, 48, 57, 56, 0, 24, 0, 0, 0, 0, 0, 0,
	0, 0, 0, 31, 32, 25, 0, 0, 0, 0, 0, 0, 0, 30, 32, 40,
	41, 8, 16, 9, 16, 9, 8, 9, 41, 40, 48, 49, 8, 16, 9, 8,
	16, 16, 9, 49, 48, 32, 33, 17, 8, 16, 16, 9, 9, 9, 33, 32,
	40, 41, 8, 16, 9, 9, 17, 9, 17, 41, 40, 48, 49, 8, 16, 9,
	16, 9, 8, 9, 49, 48, 32, 33, 8, 9, 8, 16, 16, 9, 17, 33,
	32, 40, 41, 17, 8, 16, 9, 16, 16, 9, 41, 40, 48, 57, 0, 0,
	0, 0, 0, 0, 0, 62, 48, 56, 0, 0, 0, 0, 0, 0, 0, 0,
	0, 63, 0, 31, 30, 32, 41, 40, 49, 48, 33, 32, 41, 40, 49, 48,
	33, 32, 41, 40, 62, 48, 0, 63, 66, 74, 66, 66, 66, 75, 66, 106,
	18, 19, 20, 114, 44, 88, 89, 122, 10, 96, 97, 104, 105, 106, 107, 112,
	113, 114, 115, 120, 121, 122, 123, 104, 105, 106, 112, 113, 114, 120, 121, 122,
	108, 104, 105, 106, 116, 112, 113, 114, 124, 120, 121, 122, 21, 22, 23, 104,
	88, 89, 44, 112, 80, 81, 15, 120, 20, 44, 44, 44, 12, 8, 9, 26,
	0, 71, 9, 50, 27, 79, 17, 82, 83, 78, 9, 90, 91, 78, 9, 126,
	127, 78, 9, 126, 99, 78, 9, 98, 0, 8, 8, 8, 8, 8, 8, 8,
	16, 68, 69, 109, 70, 71, 17, 8, 76, 93, 93, 93, 79, 17, 17, 77,
	85, 84, 85, 78, 16, 17, 77, 93, 101, 93, 78, 9, 16, 77, 93, 93,
	93, 78, 8, 9, 77, 93, 93, 93, 78, 16, 0, 29, 8, 8, 28, 50,
	17, 68, 82, 83, 16, 76, 90, 91, 8, 77, 126, 127, 17, 77, 92, 127,
	17, 77, 0, 100, 16, 77, 21, 44, 44, 44, 13, 24, 0, 32, 25, 86,
	41, 94, 49, 102, 33, 110, 41, 102, 49, 110, 33, 102, 41, 110, 57, 118,
	0, 24, 0, 0, 0, 0, 0, 0, 0, 0, 0, 31, 32, 25, 0, 0,
	0, 0, 0, 0, 0, 30, 32, 40, 41, 8, 9, 16, 16, 9, 8, 8,
	41, 40, 0, 49, 17, 0, 0, 0, 0, 0, 17, 49, 0, 0, 33, 17,
	0, 0, 0, 0, 0, 17, 33, 0, 0, 41, 16, 0, 0, 0, 0, 0,
	17, 41, 0, 0, 49, 9, 0, 0, 0, 0, 0, 17, 49, 0, 0, 33,
	8, 0, 0, 0, 0, 0, 16, 33, 0, 0, 41, 16, 0, 0, 0, 0,
	0, 9, 41, 0, 0, 57, 0, 0, 0, 0, 0, 0, 0, 62, 0, 0,
	31, 30, 32, 41, 87, 49, 95, 33, 103, 41, 111, 49, 103, 33, 111, 41,
	103, 62, 111, 0, 119
};

// Chests, ladders down, ladders up and ladders in both directions
static const ObjectPattern OBJECT_PATTERNS[] = {
	{ 0, 0, 0, 0, 0, 0 }, { 0, 4, 5, 1, 1, 0 }, { 0, 5, 5, 1, 1, 1 },
	{ 0, 6, 5, 1, 1, 2 }, { 0, 0, 0, 0, 0, 0 }, { 1, 0, 6, 1, 1, 3 },
	{ 1, 3, 6, 1, 1, 4 }, { 1, 5, 6, 1, 1, 5 }, { 1, 7, 6, 1, 1, 6 },
	{ 1, 10, 6, 1, 1, 7 }, { 0, 0, 0, 0, 0, 0 }, { 2, 0, 7, 1, 2, 8 },
	{ 2, 4, 7, 3, 2, 10 }, { 2, 10, 7, 1, 2, 16 }, { 0, 0, 0, 0, 0, 0 },
	{ 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0 }, { 2, 3, 9, 5, 2, 18 },
	{ 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0 },
	{ 0, 4, 5, 1, 1, 28 }, { 0, 5, 5, 1, 1, 29 }, { 0, 6, 5, 1, 1, 30 },
	{ 0, 0, 0, 0, 0, 0 }, { 0, 0, 5, 1, 2, 31 }, { 0, 3, 5, 1, 2, 33 },
	{ 0, 5, 5, 1, 2, 35 }, { 0, 7, 5, 1, 2, 37 }, { 0, 10, 5, 1, 2, 39 },
	{ 0, 0, 0, 0, 0, 0 }, { 2, 0, 5, 1, 3, 41 }, { 2, 4, 5, 3, 3, 44 },
	{ 2, 10, 5, 1, 3, 53 }, { 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0 },
	{ 0, 0, 0, 0, 0, 0 }, { 3, 3, 5, 5, 6, 56 }, { 0, 0, 0, 0, 0, 0 },
	{ 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0 }, { 0, 4, 5, 1, 1, 86 },
	{ 0, 5, 5, 1, 1, 87 }, { 0, 6, 5, 1, 1, 88 }, { 0, 0, 0, 0, 0, 0 },
	{ 0, 0, 4, 1, 2, 89 }, { 0, 3, 4, 1, 2, 91 }, { 0, 5, 4, 1, 2, 93 },
	{ 0, 7, 4, 1, 2, 95 }, { 0, 10, 4, 1, 2, 97 }, { 0, 0, 0, 0, 0, 0 },
	{ 2, 0, 3, 1, 3, 99 }, { 2, 4, 3, 3, 3, 102 }, { 2, 10, 3, 1, 3, 111 },
	{ 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0 },
	{ 3, 3, 0, 5, 6, 114 }, { 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0 },
	{ 0, 0, 0, 0, 0, 0 }, { 0, 4, 5, 1, 1, 144 }, { 0, 5, 5, 1, 1, 145 },
	{ 0, 6, 5, 1, 1, 146 }, { 0, 0, 0, 0, 0, 0 }, { 0, 0, 4, 1, 3, 147 },
	{ 0, 3, 4, 1, 3, 150 }, { 0, 5, 4, 1, 3, 153 }, { 0, 7, 4, 1, 3, 156 },
	{ 0, 10, 4, 1, 3, 159 }, { 0, 0, 0, 0, 0, 0 }, { 2, 0, 3, 1, 5, 162 },
	{ 2, 4, 3, 3, 5, 167 }, { 2, 10, 3, 1, 5, 182 }, { 0, 0, 0, 0, 0, 0 },
	{ 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0 }, { 3, 3, 0, 5, 11, 187 },
	{ 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0 }
};

static const byte OBJECT_PATTERN_TILES[] = {
	1, 1, 1, 2, 2, 2, 2, 2, 10, 18, 8, 9, 10, 16, 17, 18,
	8, 16, 3, 4, 5, 6, 7, 11, 12, 13, 14, 15, 63, 63, 63, 24,
	32, 24, 32, 24, 32, 24, 32, 24, 32, 35, 35, 43, 33, 34, 35, 33,
	34, 35, 41, 42, 43, 33, 33, 41, 0, 36, 37, 38, 0, 0, 28, 0,
	29, 0, 0, 36, 37, 38, 0, 0, 28, 0, 29, 0, 0, 36, 37, 38,
	0, 56, 57, 58, 59, 60, 55, 55, 55, 24, 32, 24, 32, 24, 32, 24,
	32, 24, 32, 27, 35, 35, 25, 26, 27, 33, 34, 35, 33, 34, 35, 25,
	33, 33, 48, 49, 50, 51, 52, 0, 36, 37, 38, 0, 0, 28, 0, 29,
	0, 0, 36, 37, 38, 0, 0, 28, 0, 29, 0, 0, 36, 37, 38, 0,
	54, 54, 54, 24, 40, 32, 24, 40, 32, 24, 40, 32, 24, 40, 32, 24,
	40, 32, 27, 35, 35, 35, 43, 25, 26, 27, 33, 34, 35, 33, 34, 35,
	33, 34, 35, 41, 42, 43, 25, 33, 33, 33, 41, 48, 49, 50, 51, 52,
	0, 36, 37, 38, 0, 0, 28, 0, 29, 0, 0, 36, 37, 38, 0, 0,
	28, 0, 29, 0, 0, 36, 37, 38, 0, 0, 28, 0, 29, 0, 0, 36,
	37, 38, 0, 0, 28, 0, 29, 0, 0, 36, 37, 38, 0, 56, 57, 58,
	59, 60
};

bool TownsDungeonView::load() {
	const int setPixels = kTilesPerSet * kTilePixels;
	_wallTiles.resize(2 * setPixels);
	_objectTiles.resize(setPixels);

	for (int i = 0; i < kMonsterDistances; ++i) {
		const MonsterImage &image = MONSTER_IMAGES[i];
		_monsters[i].resize(kMonsterTypes * image._size * image._size);
		if (!TIFFLoader::loadTiles(image._fileName, &_monsters[i][0], _monsters[i].size()))
			return false;
	}

	return TIFFLoader::loadTiles("DUNG1.TIF", &_wallTiles[0], setPixels) &&
		TIFFLoader::loadTiles("DUNG2.TIF", &_wallTiles[setPixels], setPixels) &&
		TIFFLoader::loadTiles("CHEST.TIF", &_objectTiles[0], setPixels);
}

void TownsDungeonView::draw(byte *dest, int pitch, const TownsDungeonScene &scene) const {
	// The middle is drawn last, over the sides
	static const byte COLUMN_ORDER[kColumns] = { 0, 4, 1, 3, 2 };

	Window window;
	memset(&window, 0, sizeof(window));
	for (int i = 0; i < kWindowSize; ++i)
		window._walls[i] = BACKGROUND_TILES[i / kWindowTiles];
	window._walls[kWindowSize / 2] = getFarTile(scene._tiles[0][1], scene._tiles[0][3]);

	for (int row = 0; row < kRows; ++row) {
		for (int column = 0; column < kColumns; ++column)
			addObject(window, scene._tiles[row][column], row * kColumns + column);
	}
	for (int row = 0; row < kRows; ++row) {
		for (byte column : COLUMN_ORDER)
			addWall(window, scene._tiles[row][column], row, column);
	}

	const int tileSize = kTileSize;
	for (int i = 0; i < kWindowSize; ++i) {
		byte *tileDest = dest + (i / kWindowTiles * pitch + i % kWindowTiles) * tileSize;
		const byte *walls = &_wallTiles[window._walls[i] * kTilePixels];
		for (int y = 0; y < tileSize; ++y)
			memcpy(tileDest + y * pitch, walls + y * tileSize, tileSize);
	}

	const int distance = scene._monsterDistance;
	for (int layer = 0; layer < kObjectLayers; ++layer) {
		for (int i = 0; i < kWindowSize; ++i) {
			const byte tile = window._objects[layer][i];
			if (tile == 0)
				continue;
			byte *tileDest = dest + (i / kWindowTiles * pitch + i % kWindowTiles) * tileSize;
			const byte *src = &_objectTiles[tile * kTilePixels];
			for (int j = 0; j < kTilePixels; ++j) {
				if (src[j])
					tileDest[j / tileSize * pitch + j % tileSize] = src[j];
			}
		}

		if (distance != 0 && layer == kMonsterDistances - distance)
			drawMonster(dest, pitch, scene._monsterType, distance);
	}
}

void TownsDungeonView::drawMonster(byte *dest, int pitch, int type, int distance) const {
	const MonsterImage &image = MONSTER_IMAGES[distance - 1];
	const byte *src = &_monsters[distance - 1][type * image._size * image._size];
	dest += image._y * pitch + image._x;
	for (int y = 0; y < image._size; ++y, dest += pitch) {
		for (int x = 0; x < image._size; ++x, ++src) {
			if (*src)
				dest[x] = *src;
		}
	}
}

byte TownsDungeonView::getFarTile(byte left, byte right) {
	// Left and right are open, a door, a wall or a secret door
	static const byte FAR_TILES[4][4] = {
		{ 0, 75, 46, 46 },
		{ 74, 67, 117, 117 },
		{ 45, 125, 47, 47 },
		{ 47, 125, 47, 47 }
	};
	return left < 4 && right < 4 ? FAR_TILES[left][right] : 0;
}

void TownsDungeonView::addObject(Window &window, byte tile, int place) const {
	int type;
	if (tile == TDUNGEON_CHEST)
		type = 0;
	else if (tile == TDUNGEON_LADDER_DOWN)
		type = 1;
	else if (tile == TDUNGEON_LADDER_UP)
		type = 2;
	else if (tile == TDUNGEON_LADDER_BOTH)
		type = 3;
	else
		return;

	ObjectPattern pattern = OBJECT_PATTERNS[type * kRows * kColumns + place];
	if (_hasUltima1Chests && type == 0 && place == ULTIMA1_CHEST_PLACE)
		pattern._x = ULTIMA1_CHEST_X;
	const byte *src = OBJECT_PATTERN_TILES + pattern._offset;
	for (int y = 0; y < pattern._height; ++y) {
		for (int x = 0; x < pattern._width; ++x)
			window._objects[pattern._layer]
				[(pattern._y + y) * kWindowTiles + pattern._x + x] = *src++;
	}
}

void TownsDungeonView::addWall(Window &window, byte tile, int row, int column) {
	int place = row * kColumns + column;
	if (tile == TDUNGEON_DOOR)
		place += kRows * kColumns;
	else if (tile != TDUNGEON_WALL && tile != TDUNGEON_SECRET_DOOR)
		return;

	const WallPattern &pattern = WALL_PATTERNS[place];
	const byte *src = WALL_PATTERN_TILES + pattern._offset;
	for (int i = 0; i < pattern._width * pattern._height; ++i) {
		const int dest = (pattern._y + i / pattern._width) * kWindowTiles +
			pattern._x + i % pattern._width;
		if (src[i] == 0)
			continue;

		bool isOpen = src[i] == OPEN_CORNER;
		window._walls[dest] = isOpen ? OPEN_CORNER_TILE : src[i];
		for (byte openTile : OPEN_TILES)
			isOpen = isOpen || src[i] == openTile;

		// Hide the objects behind the wall
		for (int layer = 0; layer <= row && !isOpen; ++layer)
			window._objects[layer][dest] = 0;
	}
}

} // namespace Shared
} // namespace Ultima
