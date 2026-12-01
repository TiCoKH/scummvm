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

#ifndef GOLDBOX_CLASSIC_VIEWS_DIALOGS_HORIZONTAL_INPUT_H
#define GOLDBOX_CLASSIC_VIEWS_DIALOGS_HORIZONTAL_INPUT_H

#include "goldbox/gfx/surface.h"
#include "goldbox/classic/views/dialogs/dialog.h"

namespace Goldbox {
namespace Classic {
namespace Views {
namespace Dialogs {

struct HorizontalInputConfig {
    Common::String promptTxt;
    uint8 promptColor;
    uint8 maxInputLength;
};

class HorizontalInput : public Dialog {
protected:
    uint8 _promptColor;
    Common::String _promptTxt;
    uint8 _textOffset;
    uint8 _maxInputLength;
    Common::String _inputText;

    void drawText();

public:
    HorizontalInput(const Common::String &name, const HorizontalInputConfig &config);

    bool msgKeypress(const KeypressMessage &msg) override;
    /**
     * PromptLine_TextInput is an Intuition string gadget with no game mouse
     * logic: clicks neither end nor cancel the input, nor reach other dialogs.
     */
    bool msgMouseDown(const MouseDownMessage &msg) override;
    bool msgMouseUp(const MouseUpMessage &msg) override;
    void draw() override;
    void clear();

    Common::String getInput() const { return _inputText; }
    void clearInput() { _inputText = ""; }
};

} // namespace Dialogs
} // namespace Views
} // namespace Classic
} // namespace Goldbox

#endif
