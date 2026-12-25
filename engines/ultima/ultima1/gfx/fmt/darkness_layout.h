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


#ifndef ULTIMA_ULTIMA1_GFX_FMT_DARKNESS_LAYOUT_H
#define ULTIMA_ULTIMA1_GFX_FMT_DARKNESS_LAYOUT_H

#include "ultima/shared/fmt/text_box.h"

namespace Ultima {
namespace Ultima1 {
namespace Gfx {

// The standard boxes of the game. Each function sets up its boxes and draws
// them on page 0.

/** SCR_setupInfoLineBox: the line at the bottom of the screen */
void setupInfoLineBox(Shared::TextBox &box, Shared::TownsScreen &screen);

/** SCR_mainPlayField: the name of the place, below the map */
void setupLocationBox(Shared::TextBox &box, Shared::TownsScreen &screen);

/** SCR_mainStatusColumn: the name, the attributes and the messages */
void setupStatusColumn(Shared::TextBox &nameBox, Shared::TextBox &attrBox,
		Shared::TextBox &msgBox, Shared::TownsScreen &screen);

} // namespace Gfx
} // namespace Ultima1
} // namespace Ultima

#endif
