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


#include "ultima/ultima1/gfx/fmt/darkness_layout.h"
#include "ultima/shared/fmt/towns_screen.h"

namespace Ultima {
namespace Ultima1 {
namespace Gfx {

static void initAndDraw(Shared::TextBox &box, Shared::TownsScreen &screen,
		int32 x, int32 y, int32 w, int32 h,
		int32 maxCol, int32 maxRow,
		uint16 fontColor, uint16 borderColor, uint16 bgColor) {
	Shared::TextBoxConfig cfg;
	cfg.x = x;
	cfg.y = y;
	cfg.width = w;
	cfg.height = h;
	cfg.requestedColumns = maxCol;
	cfg.requestedRows = maxRow;
	cfg.fontColor = fontColor;
	cfg.borderColor = borderColor;
	cfg.backgroundColor = bgColor;
	cfg.textBackgroundMode = -1;

	// Re-use existing TextBox object: reconstruct in-place via initialize.
	if (!box.initialize(cfg))
		return;
	screen.setWritePage(0);
	box.applyFont();
	box.drawFrame();
}

// SCR_setupInfoLineBox
// GFX_initTextBox(2, 16, 432, 608, 20, 77, 0, 15, 15, 14) + applyFont + drawBox
void setupInfoLineBox(Shared::TextBox &box, Shared::TownsScreen &screen) {
	initAndDraw(box, screen, 16, 432, 608, 20, 77, 0, 15, 15, 14);
}

// SCR_mainPlayField
// GFX_initTextBox(3, 58, 401, 256, 20, 30, 0, 15, 15, 10) + drawBox
void setupLocationBox(Shared::TextBox &box, Shared::TownsScreen &screen) {
	initAndDraw(box, screen, 58, 401, 256, 20, 30, 0, 15, 15, 10);
}

// SCR_mainStatusColumn
// Box 10: GFX_initTextBox(10, 370, 47, 263, 52, 31, 2, 15, 15, 0) + applyFont + drawBox
// Box 11: GFX_initTextBox(11, 370, 111, 263, 182, 31, 10, 15, 15, 0) + applyFont + drawBox
// Box  7: GFX_initTextBox(7, 370, 303, 263, 117, 31, 6, 15, 15, 0) + applyFont + drawBox
void setupStatusColumn(Shared::TextBox &nameBox, Shared::TextBox &attrBox,
		Shared::TextBox &msgBox, Shared::TownsScreen &screen) {
	initAndDraw(nameBox, screen, 370,  47, 263,  52, 31,  2, 15, 15, 0);
	initAndDraw(attrBox, screen, 370, 111, 263, 182, 31, 10, 15, 15, 0);
	initAndDraw(msgBox,  screen, 370, 303, 263, 117, 31,  6, 15, 15, 0);
}

} // namespace Gfx
} // namespace Ultima1
} // namespace Ultima
