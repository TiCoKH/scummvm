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

#include "goldbox/secret/secret_frames.h"

namespace Goldbox {
namespace Secret {

namespace {

// Symbols of the frame bars (ST.EXE, unit Border).
const uint16 kVerticalTop = 308;
const uint16 kVerticalBar = 309;
const uint16 kVerticalBottom = 310;
const uint16 kHorizontalBar = 311;
const uint16 kInnerVerticalTop = 312;
const uint16 kInnerVerticalBar = 313;
const uint16 kInnerVerticalBottom = 314;
const uint16 kInnerHorizontalBar = 315;

} // namespace

void drawFrame(Surface &s, int startX, int startY, int endX, int endY,
		uint32 bgColor, uint32 tpColorIndex) {
	for (int x = startX - 1; x <= endX + 1; ++x) {
		s.writeTile(x, startY - 1, kHorizontalBar, bgColor, tpColorIndex);
		s.writeTile(x, endY + 1, kHorizontalBar, bgColor, tpColorIndex);
	}
	for (int y = startY; y <= endY; ++y) {
		const uint16 tile = y == startY ? kVerticalTop
			: (y == endY ? kVerticalBottom : kVerticalBar);
		s.writeTile(startX - 1, y, tile, bgColor, tpColorIndex);
		s.writeTile(endX + 1, y, tile, bgColor, tpColorIndex);
	}
}

void drawMainFrame(Surface &s, bool showView) {
	s.clearBox(1, 1, 38, 22, 0);
	drawFrame(s, 1, 1, 38, 22, 0, 0);
	// This frame is open at the top.
	s.clearBox(0, 0, 39, 0, 0);
	for (int x = 0; x < 40; ++x)
		s.writeTile(x, 16, kHorizontalBar);
	for (int x = 0; x < 40; x += 39) {
		s.writeTile(x, 1, kVerticalBar);
		s.writeTile(x, 15, kVerticalBottom);
		s.writeTile(x, 17, kVerticalTop);
	}
	if (!showView)
		return;

	for (int y = 1; y <= 15; ++y)
		s.writeTile(16, y, y == 1 ? kVerticalTop
			: (y == 15 ? kVerticalBottom : kVerticalBar));
	for (int x = 2; x <= 14; ++x) {
		s.writeTile(x, 2, kInnerHorizontalBar);
		s.writeTile(x, 14, kInnerHorizontalBar);
	}
	for (int y = 3; y <= 13; ++y) {
		const uint16 tile = y == 3 ? kInnerVerticalTop
			: (y == 13 ? kInnerVerticalBottom : kInnerVerticalBar);
		s.writeTile(2, y, tile);
		s.writeTile(14, y, tile);
	}
}

void drawCharacterFrame(Surface &s) {
	s.clearBox(1, 1, 38, 22, 0);
	drawFrame(s, 1, 1, 38, 22, 0, 0);
	static const int kRules[] = { 8, 16, 20 };
	for (uint i = 0; i < ARRAYSIZE(kRules); ++i) {
		for (int x = 0; x < 40; ++x)
			s.writeTile(x, kRules[i], kHorizontalBar);
		for (int x = 0; x < 40; x += 39) {
			s.writeTile(x, kRules[i] - 1, kVerticalBottom);
			s.writeTile(x, kRules[i] + 1, kVerticalTop);
		}
	}
	// Between the abilities and the money, over the middle rule.
	for (int y = 9; y <= 19; ++y)
		s.writeTile(19, y, y == 9 ? kVerticalTop
			: (y == 19 ? kVerticalBottom : kVerticalBar));
}

void drawCreditsFrame(Surface &s) {
	s.clearBox(0, 0, 39, 23, 0);
	for (int x = 0; x < 40; ++x) {
		s.writeTile(x, 1, kHorizontalBar);
		s.writeTile(x, 23, kHorizontalBar);
	}
	for (int y = 2; y < 23; ++y) {
		s.writeTile(0, y, kVerticalBar);
		s.writeTile(39, y, kVerticalBar);
	}
}

} // namespace Secret
} // namespace Goldbox
