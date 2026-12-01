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

#include "goldbox/classic/views/dialogs/horizontal_yesno.h"
#include "goldbox/events.h"
#include "goldbox/vm_interface.h"
#include "goldbox/classic/views/dialogs/horizontal_menu.h"

namespace Goldbox {
namespace Classic {
namespace Views {
namespace Dialogs {

using Common::String;
using Common::KeyCode;
using Common::Array;

HorizontalYesNo::HorizontalYesNo(const String &name, const HorizontalYesNoConfig &config)
        : Dialog(name),
            _textColor(config.textColor),
            _selectColor(config.selectColor),
            _promptColor(config.promptColor),
            _backgroundColor(config.backgroundColor),
            _promptTxt(config.promptTxt) {
    Array<String> items;
    items.push_back(VmInterface::getString("labels.yes"));
    items.push_back(VmInterface::getString("labels.no"));
    _menuItems.generateMenuItems(items, true);
    _menuItems.currentSelection = 1;

	// Restrict drawing to bottom prompt row.
	setBounds(Window(0, 24, 39, 24));
	setMouseOwner(true);
}

void HorizontalYesNo::activate() {
    Dialog::activate();
    _menuItems.currentSelection = 1;
    _redraw = true;
}

void HorizontalYesNo::deactivate() {
    Dialog::deactivate();
    _hotspots.cancel();
}

bool HorizontalYesNo::msgKeypress(const KeypressMessage &msg) {
    char asciiValue = msg.ascii;
    KeyCode keyCode = msg.keycode;

    if (!_isActive)
        return true;

    // Normalize a-z to A-Z for comparison
    if (asciiValue >= 'a' && asciiValue <= 'z')
        asciiValue -= 32;

    if (HorizontalMenu::isPc98()) {
        // YesNoMenu: only f.1 (yes) and f.10 (no) answer.
        const char pc98Key = HorizontalMenu::pc98MenuKey(msg);
        if (pc98Key == 'A')
            asciiValue = 'Y';
        else if (pc98Key == 'J')
            asciiValue = 'N';
        else
            return true;
        keyCode = Common::KEYCODE_INVALID;
    }

    if (keyCode == Common::KEYCODE_LEFT || keyCode == Common::KEYCODE_COMMA) {
        _menuItems.prevActive();
        _redraw = true;
    } else if (keyCode == Common::KEYCODE_RIGHT || keyCode == Common::KEYCODE_PERIOD) {
        _menuItems.nextActive();
        _redraw = true;
    } else if (keyCode == Common::KEYCODE_SPACE) {
        _menuItems.currentSelection = 0;
        _redraw = true;
    } else if (keyCode == Common::KEYCODE_RETURN) {
        if (_parent) {
            if (_menuItems.currentSelection == 0)
                g_events->postMenuResult(_parent->getName(), true,
                    Common::KEYCODE_y, 1, Common::String(), true, false);
            else
                g_events->postMenuResult(_parent->getName(), true,
                    Common::KEYCODE_n, 0, Common::String(), true, false);
        }
        return true;
    } else if (asciiValue == 'Y') {
        _menuItems.currentSelection = 0;
        if (_parent)
            g_events->postMenuResult(_parent->getName(), true,
                Common::KEYCODE_y, 1, Common::String(), true, false);
        return true;
    } else if (asciiValue == 'N') {
        _menuItems.currentSelection = 1;
        if (_parent)
            g_events->postMenuResult(_parent->getName(), true,
                Common::KEYCODE_n, 0, Common::String(), true, false);
        return true;
    } else {
        // Ignore other keys
        return true;
    }

    if (_redraw)
        drawText();
    return true;
}

void HorizontalYesNo::draw() {
    if (_isActive)
        drawText();
}

void HorizontalYesNo::clear() {
    Surface s = getSurface();
	// This dialog is clipped to a single row, so use local row 0.
    s.clearBox(0, 0, 39, 0, _backgroundColor);
}

void HorizontalYesNo::drawText() {
    Surface s = getSurface();
    if (!_redraw)
        return;
    clear();
    if (HorizontalMenu::isPc98()) {
        _menuItems.assignPc98Keys();
        HorizontalMenu::drawPc98Line(s, _promptTxt, _promptColor, _menuItems,
            _selectColor, _textColor, &_hotspots);
        _redraw = false;
        return;
    }
    _hotspots.clear();
    // Show the prompt text; caller should include any punctuation like '?' if desired
	s.writeStringC(0, 0, _promptColor, _promptTxt);
    s.setTextPos(_promptTxt.size(), 0);
    // Render options using MenuItemList like HorizontalMenu
    for (uint i = 0; i < _menuItems.items.size(); i++) {
        const MenuItem &item = _menuItems.items[i];
        s.writeChar(' ');
        const int wordLeft = s.getTextX();
        if ((int)i == _hotspots.pressed() || (i == (uint)_menuItems.currentSelection
                && HorizontalMenu::inverseHighlight())) {
            s.writeStringInverse(HorizontalMenu::optionText(item), _selectColor);
        } else if (i == (uint)_menuItems.currentSelection) {
            s.writeCharC(item.shortcut, _selectColor);
            s.writeStringC(item.text, _selectColor);
        } else {
            if (item.shortcutFirst) {
                s.writeCharC(item.shortcut, _selectColor);
                s.writeStringC(item.text, _textColor);
            } else {
                s.writeStringC(item.text, _textColor);
                s.writeCharC(item.shortcut, _selectColor);
            }
        }
        _hotspots.add(Common::Rect(wordLeft * FONT_W, 0, s.getTextX() * FONT_W, FONT_H),
            MouseHotspots::keyForChar(i == 0 ? 'Y' : 'N'));
    }
    _redraw = false;
}

bool HorizontalYesNo::msgMouseDown(const MouseDownMessage &msg) {
    if (!_isActive)
        return false;
    if (msg._button == MouseMessage::MB_LEFT) {
        const Common::Point pos(msg._pos.x - _bounds.left, msg._pos.y - _bounds.top);
        if (_hotspots.press(pos)) {
            _redraw = true;
            drawText();
        }
    }
    return true;
}

bool HorizontalYesNo::msgMouseUp(const MouseUpMessage &msg) {
    if (!_isActive)
        return false;
    if (msg._button != MouseMessage::MB_LEFT)
        return true;

    const bool wasPressed = _hotspots.pressed() != -1;
    const Common::Point pos(msg._pos.x - _bounds.left, msg._pos.y - _bounds.top);
    Common::KeyState key;
    const bool onWord = _hotspots.release(pos, key);
    if (wasPressed) {
        _redraw = true;
        drawText();
    }
    if (onWord) {
        // The PC-98 prompt answers f.1 (yes) and f.10 (no) only.
        if (HorizontalMenu::isPc98()) {
            const bool yes = !_menuItems.items.empty() &&
                HorizontalMenu::pc98KeyState(_menuItems.items[0].pc98Key) == key;
            key = HorizontalMenu::pc98KeyState(yes ? 'A' : 'J');
        }
        g_events->queueKey(key);
    }
    return true;
}

} // namespace Dialogs
} // namespace Views
} // namespace Classic
} // namespace Goldbox
