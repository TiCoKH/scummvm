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

#include "goldbox/secret/data/secret_tile_props.h"

namespace Goldbox {
namespace Secret {

using Combat::TileProp;

// terrainInfo: {cost (-1 = 255, impassable), clearance, blocking, tile}, by
// terrain number - 1.
const TileProp SecretTilePropertyProvider::kTable[kTableCount] = {
	/*  1 */ { -1, 1, 2,  0 },
	/*  2 */ { -1, 1, 2,  1 },
	/*  3 */ { -1, 1, 2,  2 },
	/*  4 */ { -1, 1, 2,  3 },
	/*  5 */ {  1, 1, 0,  4 },
	/*  6 */ { -1, 1, 2,  5 },
	/*  7 */ { -1, 1, 2,  6 },
	/*  8 */ { -1, 1, 2,  7 },
	/*  9 */ {  1, 1, 0,  8 },
	/* 10 */ { -1, 1, 2,  9 },
	/* 11 */ {  1, 1, 0, 10 },
	/* 12 */ { -1, 1, 2, 11 },
	/* 13 */ {  1, 1, 0, 12 },
	/* 14 */ { -1, 1, 2, 13 },
	/* 15 */ {  1, 1, 0, 14 },
	/* 16 */ { -1, 1, 2, 15 },
	/* 17 */ {  1, 1, 0, 16 },
	/* 18 */ { -1, 1, 2, 17 },
	/* 19 */ { -1, 1, 2, 18 },
	/* 20 */ { -1, 1, 2, 19 },
	/* 21 */ { -1, 1, 2, 20 },
	/* 22 */ { -1, 1, 2, 21 },
	/* 23 */ {  1, 1, 0, 22 },
	/* 24 */ {  1, 1, 0, 23 },
	/* 25 */ { -1, 1, 2, 24 },
	/* 26 */ {  1, 1, 0, 25 },
	/* 27 */ {  1, 1, 0, 26 },
	/* 28 */ {  1, 1, 0, 27 },
	/* 29 */ {  1, 1, 0, 28 },
	/* 30 */ {  1, 1, 0, 29 }
};

const TileProp *SecretTilePropertyProvider::getTileProp(int index) const {
	if (index < 0 || index >= kTableCount)
		return nullptr;
	return &kTable[index];
}

const Combat::TilePropertyProvider::FloorDecoration *
SecretTilePropertyProvider::floorDecoration() const {
	static const FloorDecoration kGasPool = { 22, 26, 27, 0x40 };
	return &kGasPool;
}

const SecretTilePropertyProvider &SecretTilePropertyProvider::instance() {
	static SecretTilePropertyProvider inst;
	return inst;
}

} // namespace Secret
} // namespace Goldbox
