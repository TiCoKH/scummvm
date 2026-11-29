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

#include "goldbox/curse/curse_frames.h"

namespace Goldbox {
namespace Curse {

namespace {

// Symbol numbers of the frame edges, relative to their symbol set
// (borderGlyphs), indexed by screen column or row. The fields follow each
// other; the bottom, right, inner top and inner left rows read two entries
// into the next field, as in the original.
const uint8 kBorderGlyphs[] = {
	// top
	0, 6, 1, 1, 1, 1, 1, 1, 6, 1, 1, 1, 1, 4, 1, 1, 1, 6, 1, 1,
	1, 1, 1, 1, 1, 8, 1, 1, 1, 1, 1, 1, 1, 4, 1, 1, 1, 6, 1, 2,
	// hrule
	0, 8, 1, 1, 1, 1, 1, 1, 1, 1, 1, 6, 1, 1, 1, 8, 4, 1, 1, 1,
	6, 1, 1, 1, 1, 1, 1, 1, 1, 1, 4, 1, 6, 1, 1, 1, 1, 1, 8, 2,
	// bottom
	1, 8, 6, 1, 1, 1, 1, 1, 1, 1, 1, 4, 1, 1, 1, 1, 1, 6, 8, 1,
	1, 1, 4, 1, 1, 1, 1, 1, 1, 6, 1, 1, 1, 1, 1, 1, 1, 1,
	// innTop
	4, 3, 0, 6, 1, 1, 1, 1, 8, 1, 1, 4, 1,
	// innBot
	1, 2, 1, 4, 1, 1, 1, 1, 1, 1, 8, 4, 1, 1, 3,
	// left
	0, 2, 9, 5, 2, 2, 2, 2, 2, 2, 5, 7, 2, 2, 2, 2, 2, 9, 7, 2,
	2, 2, 7, 1,
	// vrule
	0, 7, 5, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 5, 2, 9, 4,
	// right
	2, 2, 9, 7, 2, 2, 2, 5, 2, 2, 2, 2, 2, 2, 2, 2, 2, 7, 2, 2,
	2, 2,
	// innLeft
	5, 2, 0, 2, 7, 2, 2, 2, 2, 5, 2, 2, 2,
	// innRight
	2, 1, 2, 5, 9, 2, 2, 2, 7, 5, 2, 2, 2, 2, 3,
	// cbLeft
	0, 2, 9, 5, 2, 2, 2, 2, 2, 2, 5, 7, 2, 2, 2, 2, 2, 9, 7, 2,
	2, 2, 1,
	// cbMid
	0, 7, 5, 2, 2, 2, 2, 2, 2, 2, 2, 2, 7, 5, 2, 2, 2, 2, 2, 2,
	5, 2, 4,
	// cbRight
	2, 2, 9, 7, 2, 2, 2, 5, 2, 2, 2, 2, 2, 2, 2, 2, 2, 7, 2, 2,
	2, 2, 2,
};

enum BorderField {
	kTop = 0,
	kHrule = 40,
	kBottom = 80,
	kInnTop = 118,
	kInnBot = 131,
	kLeft = 146,
	kVrule = 170,
	kRight = 187,
	kInnLeft = 209,
	kInnRight = 222
};

const uint16 kOuterSymbols = 286;
const uint16 kInnerSymbols = 276;

uint16 symbol(uint16 base, BorderField field, int index) {
	const int at = (int)field + index;
	return base + ((at >= 0 && at < (int)sizeof(kBorderGlyphs)) ? kBorderGlyphs[at] : 1);
}

} // namespace

void drawFrame(Surface &s, int startX, int startY, int endX, int endY,
		uint32 bgColor, uint32 tpColorIndex) {
	const int x0 = startX - 1;
	const int y0 = startY - 1;
	const int x1 = endX + 1;
	const int y1 = endY + 1;
	// The inner window of the exploration screen has its own tables.
	const bool inner = x0 == 2 && y0 == 2 && x1 == 14 && y1 == 14;

	for (int x = x0; x <= x1; ++x) {
		for (int y : { y0, y1 }) {
			uint16 tile;
			if (inner)
				tile = symbol(kInnerSymbols, y == y0 ? kInnTop : kInnBot, x);
			else if ((x == x0 || x == x1) && x != 0 && x != 39 && y <= 16)
				tile = symbol(kOuterSymbols, kVrule, y);   // a rule's end
			else if (y == 0)
				tile = symbol(kOuterSymbols, kTop, x);
			else if (y == 23)
				tile = symbol(kOuterSymbols, kBottom, x);
			else
				tile = symbol(kOuterSymbols, kHrule, x);
			s.writeTile(x, y, tile, bgColor, tpColorIndex);
		}
	}
	for (int y = y0 + 1; y < y1; ++y) {
		for (int x : { x0, x1 }) {
			uint16 tile;
			if (inner)
				tile = symbol(kInnerSymbols, x == x0 ? kInnLeft : kInnRight, y);
			else if (x == 0)
				tile = symbol(kOuterSymbols, kLeft, y);
			else if (x == 39)
				tile = symbol(kOuterSymbols, kRight, y);
			else
				tile = symbol(kOuterSymbols, kVrule, y);
			s.writeTile(x, y, tile, bgColor, tpColorIndex);
		}
	}
}

void drawCreditsFrame(Surface &s) {
	s.clearBox(1, 1, 38, 22, 0);
	drawFrame(s, 1, 1, 38, 22, 0, 0);
	for (int x = 0; x < 40; ++x) {
		s.writeTile(x, 3, symbol(kOuterSymbols, kHrule, x));
		s.writeTile(x, 8, symbol(kOuterSymbols, kHrule, x));
	}
}

} // namespace Curse
} // namespace Goldbox
