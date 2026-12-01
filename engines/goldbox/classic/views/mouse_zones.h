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

#ifndef GOLDBOX_CLASSIC_VIEWS_MOUSE_ZONES_H
#define GOLDBOX_CLASSIC_VIEWS_MOUSE_ZONES_H

#include "common/keyboard.h"
#include "common/rect.h"
#include "goldbox/gfx/mouse_pointer.h"

namespace Goldbox {
namespace Classic {
namespace Views {

/**
 * The movement zones of the classic screen layout, in text cells, as the
 * Amiga version tests them (MOUSE_toNumPadKeyPress and its pointer
 * functions). Cells are pixel / FONT_W, FONT_H on every platform.
 */
class MouseZones {
public:
	/** The text cell under a screen position. */
	static Common::Point cellAt(const Common::Point &pos);

	/**
	 * MOUSE_toNumPadKeyPress: the bands around the 3D view (and the
	 * wilderness map): '8' top, '4' left, '6' right, '2' bottom, 0 none.
	 */
	static char viewZone(const Common::Point &cell);

	/** MOUSE_updatePointer3DNavigate: the arrow for a cell of the 3D view. */
	static Gfx::PointerId pointer3D(const Common::Point &cell);

	/** MOUSE_updatePointer4way: the arrow for a cell of the wilderness map. */
	static Gfx::PointerId pointerWilderness(const Common::Point &cell);

	/**
	 * MOUSE_clickToWayKey: the eight bands around the combat map, as the
	 * numpad digit of their direction ('1'..'9' without '5'), 0 for none.
	 */
	static char combatZone(const Common::Point &cell);

	/** MOUSE_updatePointerBy8WayZone: the arrow for a cell in combat. */
	static Gfx::PointerId pointerCombat(const Common::Point &cell);

	/** The keypad key of a numpad digit zone. */
	static Common::KeyState numpadKey(char digit);
};

} // namespace Views
} // namespace Classic
} // namespace Goldbox

#endif
