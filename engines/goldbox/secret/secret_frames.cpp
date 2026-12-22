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
const uint16 kVerticalBar = 309;
const uint16 kHorizontalBar = 311;

} // namespace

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
