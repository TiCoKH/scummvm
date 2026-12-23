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

#ifndef GOLDBOX_SECRET_SECRET_FRAMES_H
#define GOLDBOX_SECRET_SECRET_FRAMES_H

#include "goldbox/gfx/surface.h"

namespace Goldbox {
namespace Secret {

/**
 * A window's frame around the given cells: bars across, and down the sides
 * with a cap at each end.
 */
void drawFrame(Surface &s, int startX, int startY, int endX, int endY,
	uint32 bgColor, uint32 tpColorIndex);

/**
 * DrawExploreFrame, or ScreenText without the view: the main screen's
 * window, empty, with the message window's rule.
 */
void drawMainFrame(Surface &s, bool showView);

/** DrawCharViewFrame: the character sheet's window, empty, with its rules. */
void drawCharacterFrame(Surface &s);

/** The credits screen: bars across rows 1 and 23 and down both sides. */
void drawCreditsFrame(Surface &s);

} // namespace Secret
} // namespace Goldbox

#endif // GOLDBOX_SECRET_SECRET_FRAMES_H
