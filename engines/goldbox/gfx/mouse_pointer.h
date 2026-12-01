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

#ifndef GOLDBOX_GFX_MOUSE_POINTER_H
#define GOLDBOX_GFX_MOUSE_POINTER_H

#include "common/scummsys.h"
#include "graphics/managed_surface.h"

namespace Goldbox {
namespace Gfx {

/** Mouse pointer shapes, in the order of the Amiga MOUSE_POINTER_* data. */
enum PointerId {
	kPointerDefault,
	kPointerUp,
	kPointerRight,
	kPointerLeft,
	kPointerDown,
	kPointerCenter,
	kPointerUpRight,
	kPointerUpLeft,
	kPointerDownLeft,
	kPointerDownRight,
	kPointerTurnBack,
	kPointerCount
};

/** Size of an Amiga pointer sprite (SetPointer width and height). */
static const int kPointerWidth = 16;
static const int kPointerHeight = 40;

/**
 * SetPointer data without its control words: per line the plane 0 word,
 * then the plane 1 word. The hotspot is the top left corner.
 */
typedef uint16 PointerData[kPointerHeight * 2];

/** A game's pointers and their colors 1-3 as Amiga 0RGB values. */
struct PointerSet {
	const PointerData *pointers;	///< kPointerCount entries, by PointerId
	uint16 colors[3];
};

/**
 * Decode a pointer to CLUT8: color 0 becomes keyColor, colors 1-3 become
 * indices[0..2].
 */
void decodePointer(const PointerData &data, uint8 keyColor,
	const uint8 indices[3], Graphics::ManagedSurface &dst);

} // namespace Gfx
} // namespace Goldbox

#endif
