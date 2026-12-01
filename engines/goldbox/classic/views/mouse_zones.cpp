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

#include "goldbox/classic/views/mouse_zones.h"
#include "goldbox/gfx/surface.h"

namespace Goldbox {
namespace Classic {
namespace Views {

Common::Point MouseZones::cellAt(const Common::Point &pos) {
	return Common::Point(pos.x / FONT_W, pos.y / FONT_H);
}

char MouseZones::viewZone(const Common::Point &cell) {
	const int x = cell.x;
	const int y = cell.y;
	// Tested in this order; the first band wins at the corners.
	if (x >= 3 && x <= 13 && y >= 1 && y <= 3)
		return '8';
	if (x >= 1 && x <= 3 && y >= 3 && y <= 13)
		return '4';
	if (x >= 11 && x <= 13 && y >= 3 && y <= 13)
		return '6';
	if (x >= 3 && x <= 13 && y >= 11 && y <= 13)
		return '2';
	return 0;
}

Gfx::PointerId MouseZones::pointer3D(const Common::Point &cell) {
	switch (viewZone(cell)) {
	case '8':
		return Gfx::kPointerUp;
	case '4':
		return Gfx::kPointerLeft;
	case '6':
		return Gfx::kPointerRight;
	case '2':
		return Gfx::kPointerTurnBack;
	default:
		return Gfx::kPointerCenter;
	}
}

Gfx::PointerId MouseZones::pointerWilderness(const Common::Point &cell) {
	switch (viewZone(cell)) {
	case '8':
		return Gfx::kPointerUp;
	case '4':
		return Gfx::kPointerLeft;
	case '6':
		return Gfx::kPointerRight;
	case '2':
		return Gfx::kPointerDown;
	default:
		return Gfx::kPointerDefault;
	}
}

char MouseZones::combatZone(const Common::Point &cell) {
	const int x = cell.x;
	const int y = cell.y;
	// Tested in this order, as the original; overlaps go to the first.
	if (x < 7 && y >= 6 && y <= 16)
		return '4';
	if (x >= 6 && x <= 16 && y <= 6)
		return '8';
	if (x >= 16 && x <= 22 && y >= 6 && y <= 16)
		return '6';
	if (x >= 6 && x <= 16 && y >= 16 && y <= 22)
		return '2';
	if (x >= 16 && x <= 22 && y <= 6)
		return '9';
	if (x < 7 && y < 7)
		return '7';
	if (x < 7 && y >= 16 && y <= 22)
		return '1';
	if (x >= 16 && x <= 22 && y >= 16 && y <= 22)
		return '3';
	return 0;
}

Gfx::PointerId MouseZones::pointerCombat(const Common::Point &cell) {
	switch (combatZone(cell)) {
	case '4':
		return Gfx::kPointerLeft;
	case '8':
		return Gfx::kPointerUp;
	case '6':
		return Gfx::kPointerRight;
	case '2':
		return Gfx::kPointerDown;
	case '9':
		return Gfx::kPointerUpRight;
	case '7':
		return Gfx::kPointerUpLeft;
	case '1':
		return Gfx::kPointerDownLeft;
	case '3':
		return Gfx::kPointerDownRight;
	default:
		return Gfx::kPointerDefault;
	}
}

Common::KeyState MouseZones::numpadKey(char digit) {
	return Common::KeyState((Common::KeyCode)(Common::KEYCODE_KP0 + (digit - '0')),
		(uint16)digit);
}

} // namespace Views
} // namespace Classic
} // namespace Goldbox
