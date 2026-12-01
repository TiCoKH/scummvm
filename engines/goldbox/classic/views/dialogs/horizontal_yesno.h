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

#ifndef GOLDBOX_CLASSIC_VIEWS_DIALOGS_HORIZONTAL_YESNO_H
#define GOLDBOX_CLASSIC_VIEWS_DIALOGS_HORIZONTAL_YESNO_H

#include "goldbox/gfx/surface.h"
#include "goldbox/classic/views/dialogs/dialog.h"
#include "goldbox/classic/views/mouse_hotspots.h"
#include "goldbox/core/menu_item.h"

namespace Goldbox {
namespace Classic {
namespace Views {
namespace Dialogs {

struct HorizontalYesNoConfig {
    Common::String promptTxt;   // Text/question to display
    uint8 promptColor;          // Color for the prompt text
    uint8 textColor;            // Color for non-selected option text
    uint8 selectColor;          // Color for selected option text and shortcuts
    // Background color for the prompt line. No default member initializer:
    // one would make this a non-aggregate under C++11, breaking brace-init
    // call sites elsewhere. Callers must set this explicitly.
    uint8 backgroundColor;
};

// A simple horizontal yes/no prompt displayed on the prompt line.
// Shows a question and accepts Y/N (case-insensitive). ESC maps to No, RETURN maps to Yes.
class HorizontalYesNo : public Dialog {
protected:
    uint8 _textColor;
    uint8 _selectColor;
    uint8 _promptColor;
    uint8 _backgroundColor;
    Common::String _promptTxt;
    // Internal YES/NO menu items; index 0 => YES, index 1 => NO
    Goldbox::MenuItemList _menuItems;
    bool _redraw = true;
    /** The Yes and No words. */
    MouseHotspots _hotspots;

    void drawText();

public:
    HorizontalYesNo(const Common::String &name, const HorizontalYesNoConfig &config);

    void activate() override;
    void deactivate() override;
    bool msgKeypress(const KeypressMessage &msg) override;
    /**
     * DIALOG_InputYesNo: a click on Yes or No types its key; other clicks
     * and the right button are ignored, as the original loops on them.
     */
    bool msgMouseDown(const MouseDownMessage &msg) override;
    bool msgMouseUp(const MouseUpMessage &msg) override;
    void draw() override;
    void clear();
    void setRedraw() { _redraw = true; }
    void setPrompt(const Common::String &text, uint8 color) {
        _promptTxt = text;
        _promptColor = color;
        _redraw = true;
    }
};

} // namespace Dialogs
} // namespace Views
} // namespace Classic
} // namespace Goldbox

#endif
