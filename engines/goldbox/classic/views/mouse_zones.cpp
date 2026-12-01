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

} // namespace Views
} // namespace Classic
} // namespace Goldbox
