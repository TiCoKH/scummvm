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

#include "goldbox/curse/data/curse_tile_props.h"

namespace Goldbox {
namespace Curse {

using Combat::TileProp;

// GDConsts.terrainInfo: {cost (-1 = 255, impassable), clearance, blocking,
// tile}, by terrain number - 1.
const TileProp CurseTilePropertyProvider::kTable[kTableCount] = {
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
	/* 26 */ {  2, 2, 0, 34 },
	/* 27 */ {  1, 1, 0, 35 },
	/* 28 */ {  1, 1, 0, 36 },
	/* 29 */ {  1, 1, 0, 37 },
	/* 30 */ {  1, 1, 0, 38 },
	/* 31 */ {  1, 1, 0, 39 },
	/* 32 */ { -1, 1, 2,  0 },
	/* 33 */ { -1, 1, 2,  1 },
	/* 34 */ { -1, 1, 2,  2 },
	/* 35 */ { -1, 1, 2,  3 },
	/* 36 */ { -1, 1, 2,  4 },
	/* 37 */ {  1, 1, 0,  5 },
	/* 38 */ {  1, 1, 0,  6 },
	/* 39 */ {  1, 1, 0,  7 },
	/* 40 */ {  1, 1, 0,  8 },
	/* 41 */ {  1, 1, 0,  9 },
	/* 42 */ { -1, 1, 2, 10 },
	/* 43 */ { -1, 1, 2, 11 },
	/* 44 */ {  1, 1, 0, 12 },
	/* 45 */ {  1, 1, 0, 13 },
	/* 46 */ {  1, 1, 0, 14 },
	/* 47 */ {  1, 1, 0, 15 },
	/* 48 */ {  2, 1, 0, 16 },
	/* 49 */ {  2, 1, 0, 17 },
	/* 50 */ {  2, 1, 0, 18 },
	/* 51 */ {  2, 1, 0, 19 },
	/* 52 */ {  2, 1, 0, 20 },
	/* 53 */ {  2, 1, 0, 21 },
	/* 54 */ {  1, 1, 0, 22 },
	/* 55 */ {  1, 1, 0, 23 },
	/* 56 */ {  1, 1, 0, 24 },
	/* 57 */ {  1, 1, 0, 25 },
	/* 58 */ {  2, 1, 0, 26 },
	/* 59 */ {  2, 1, 0, 27 },
	/* 60 */ {  4, 0, 0, 28 },
	/* 61 */ {  4, 0, 0, 29 },
	/* 62 */ {  4, 0, 0, 30 },
	/* 63 */ {  4, 0, 0, 31 },
	/* 64 */ {  1, 1, 0, 32 },
	/* 65 */ {  1, 1, 0, 33 },
};

const TileProp *CurseTilePropertyProvider::getTileProp(int index) const {
	if (index < 0 || index >= kTableCount)
		return nullptr;
	return &kTable[index];
}

const CurseTilePropertyProvider &CurseTilePropertyProvider::instance() {
	static CurseTilePropertyProvider inst;
	return inst;
}

} // namespace Curse
} // namespace Goldbox
