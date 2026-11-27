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

#ifndef GOLDBOX_CURSE_CURSE_FRAMES_H
#define GOLDBOX_CURSE_CURSE_FRAMES_H

#include "goldbox/gfx/surface.h"

namespace Goldbox {
namespace Curse {

/**
 * Draw a window frame in Curse's style (interior bounds, in cells): each
 * edge cell takes its own symbol from the border tables, by screen row or
 * column, as the original's frame and rule drawers do.
 */
void drawFrame(Surface &s, int startX, int startY, int endX, int endY,
		uint32 bgColor, uint32 tpColorIndex);

/** The credits screen: the window frame with rules across rows 3 and 8. */
void drawCreditsFrame(Surface &s);

} // namespace Curse
} // namespace Goldbox

#endif // GOLDBOX_CURSE_CURSE_FRAMES_H
