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

#include "goldbox/classic/views/dialogs/horizontal_menu.h"
#include "goldbox/events.h"
#include "goldbox/engine.h"
#include "goldbox/game_profile.h"
#include "goldbox/gfx/backend/gfx_backend.h"
#include "graphics/font.h"
#include "common/algorithm.h"

namespace Goldbox {
namespace Classic {
namespace Views {
namespace Dialogs {

using Common::String;
using Common::KeyCode;

HorizontalMenu::HorizontalMenu(const String &name, const HorizontalMenuConfig &config)
    : Dialog(name),
      _menuItems(config.menuItemList),
      _textColor(config.textColor),
      _selectColor(config.selectColor),
      _promptColor(config.promptColor),
      _backgroundColor(config.backgroundColor),
      _allowNumPad(config.allowNumPad),
      _suppressUnhandledKeys(config.suppressUnhandledKeys),
      _singleItemMode(config.singleItemMode),
      _promptTxt(config.promptTxt) {
    assert(_menuItems != nullptr);

	// Restrict drawing to bottom prompt row.
	setBounds(Window(0, 24, 39, 24));
	setMouseOwner(true);
}

void HorizontalMenu::activate() {
    Dialog::activate();
    _redraw = true;
}

void HorizontalMenu::deactivate() {
    Dialog::deactivate();
    _hotspots.cancel();
    _redraw = false;
}

Common::KeyCode HorizontalMenu::keypadToNavigation(Common::KeyCode keyCode) {
    switch (keyCode) {
    case Common::KEYCODE_KP1: return Common::KEYCODE_END;
    case Common::KEYCODE_KP2: return Common::KEYCODE_DOWN;
    case Common::KEYCODE_KP3: return Common::KEYCODE_PAGEDOWN;
    case Common::KEYCODE_KP4: return Common::KEYCODE_LEFT;
    case Common::KEYCODE_KP6: return Common::KEYCODE_RIGHT;
    case Common::KEYCODE_KP7: return Common::KEYCODE_HOME;
    case Common::KEYCODE_KP8: return Common::KEYCODE_UP;
    case Common::KEYCODE_KP9: return Common::KEYCODE_PAGEUP;
    default: return keyCode;
    }
}

bool HorizontalMenu::isPc98() {
    return g_engine && g_engine->getPlatform() == Common::kPlatformPC98;
}

char HorizontalMenu::pc98MenuKey(const KeypressMessage &msg) {
    if (msg.keycode >= Common::KEYCODE_F1 && msg.keycode <= Common::KEYCODE_F10) {
        const int n = msg.keycode - Common::KEYCODE_F1;
        return (msg.flags & Common::KBD_SHIFT) ? 'K' + n : 'A' + n;
    }
    if (msg.keycode == Common::KEYCODE_PAGEDOWN)
        return 'U';     // ROLL UP: the next page
    if (msg.keycode == Common::KEYCODE_PAGEUP)
        return 'V';     // ROLL DOWN: the previous page
    return 0;
}

void HorizontalMenu::drawPc98Line(Surface &s, const String &prompt, int promptColor,
        const Goldbox::MenuItemList &items, int keyColor, int textColor,
        MouseHotspots *hotspots) {
    if (hotspots)
        hotspots->clear();
    Graphics::Font *font = g_engine->_font;
    if (!font)
        return;
    Gfx::GfxBackend &gfx = g_engine->getGfx();
    const int cell = FONT_W;
    const int half = cell / 2;
    Graphics::ManagedSurface glyph(cell, FONT_H, Graphics::PixelFormat::createFormatCLUT8());
    int px = 0;

    // With the kanji ROM: the words full width, the key labels with its
    // half-width (ANK) characters, as the original draws its menu line.
    auto drawKanji = [&](const String &str, int color, bool halfWidth) {
        if (halfWidth) {
            for (uint i = 0; i < str.size() && px + half <= s.w; ++i) {
                const int w = gfx.drawSjisChar(s, (uint8)str[i], px, 0, color);
                px += w > 0 ? w : half;
            }
            return;
        }
        const String wide = gfx.toFullWidth(str);
        for (uint j = 0; j + 1 < wide.size() && px + cell <= s.w; j += 2) {
            gfx.drawSjisChar(s, (uint16)(((uint8)wide[j] << 8) | (uint8)wide[j + 1]),
                px, 0, color);
            px += cell;
        }
    };

    // A full-width glyph squeezed to half width: a pixel is set when
    // either of its two source columns is.
    auto drawString = [&](const String &str, int color) {
        if (gfx.kanjiForAll() || gfx.halfWidthText()) {
            // English translation: half width, as the credits screen.
            drawKanji(str, color, gfx.halfWidthText());
            return;
        }
        for (uint i = 0; i < str.size() && px + half <= s.w; ++i) {
            const uint8 c = (uint8)str[i];
            // Japanese words (ECL menus): full width from the kanji font.
            if (c >= 0x80 && gfx.hasSjisText()) {
                const String wide = gfx.toFullWidth(str.substr(i));
                for (uint j = 0; j + 1 < wide.size() && px + cell <= s.w; j += 2) {
                    gfx.drawSjisChar(s, (uint16)(((uint8)wide[j] << 8) | (uint8)wide[j + 1]),
                        px, 0, color);
                    px += cell;
                }
                break;
            }
            const uint8 index = gfx.mapChar(c);
            if (index != 0xFF) {
                glyph.clear(0);
                font->drawChar(&glyph, index, 0, 0, 1);
                for (int y = 0; y < glyph.h && y < s.h; ++y) {
                    for (int x = 0; x < half; ++x) {
                        if (glyph.getPixel(x * 2, y) || glyph.getPixel(x * 2 + 1, y))
                            s.setPixel(px + x, y, color);
                    }
                }
            }
            px += half;
        }
    };

    drawString(prompt, promptColor);
    // The options in key order (f.1, f.2, ...), as the original lists them.
    Common::Array<const MenuItem *> ordered;
    for (const MenuItem &item : items.items) {
        if (item.active)
            ordered.push_back(&item);
    }
    Common::sort(ordered.begin(), ordered.end(), [](const MenuItem *a, const MenuItem *b) {
        const int ka = a->pc98Key ? a->pc98Key : 0x7F;
        const int kb = b->pc98Key ? b->pc98Key : 0x7F;
        return ka < kb;
    });
    for (const MenuItem *itemPtr : ordered) {
        const MenuItem &item = *itemPtr;
        const int wordLeft = px;
        if (gfx.kanjiForAll() || gfx.halfWidthText()) {
            px += half;
            drawKanji(MenuItemList::pc98KeyLabel(item.pc98Key), keyColor, true);
        } else {
            drawString(" ", textColor);
            drawString(MenuItemList::pc98KeyLabel(item.pc98Key), keyColor);
        }
        String text = item.word();
        // The PC-98 Japanese label of the word (japanese_global_strings.yml).
        const String key = "japanese.menu." + text;
        if (g_engine->_strings.contains(key))
            text = g_engine->_strings.getVal(key);
        drawString(text, textColor);
        // The key label and the word answer the option's function key.
        if (hotspots && item.pc98Key)
            hotspots->add(Common::Rect(wordLeft, 0, px, s.h), pc98KeyState(item.pc98Key));
    }
    s.addDirtyRect(Common::Rect(0, 0, s.w, s.h));
}

void HorizontalMenu::draw() {
    drawText();
}

bool HorizontalMenu::inverseHighlight() {
    return ::Goldbox::g_engine && ::Goldbox::g_engine->profile().inverseMenuHighlight();
}

Common::String HorizontalMenu::optionText(const Goldbox::MenuItem &item) {
    if (item.shortcutFirst)
        return Common::String(item.shortcut) + item.text;
    return item.text + Common::String(item.shortcut);
}

void HorizontalMenu::drawText() {

    if (!_redraw) return;

	Surface s = getSurface();
    s.clearBox(0, 0, 39, 0, _backgroundColor);
    if (isPc98()) {
        _menuItems->assignPc98Keys();
        drawPc98Line(s, _promptTxt, _promptColor, *_menuItems, _selectColor, _textColor,
            &_hotspots);
        _redraw = false;
        return;
    }
    _hotspots.clear();
    // A single option is the chosen one: inverse where the game shows it so.
    if (_singleItemMode && inverseHighlight())
        s.writeStringInverse(0, 0, _selectColor, _promptTxt);
    else
        s.writeStringC(0, 0, _promptColor, _promptTxt);

	s.setTextPos(_promptTxt.size(), 0);
    for (int i = 0; i < (int)_menuItems->items.size(); i++) {
        const MenuItem &item = _menuItems->items[i];
        const int wordLeft = s.getTextX();

        // A pressed word shows inverse, as the gadgets' GADGHCOMP.
        if (i == _hotspots.pressed() || (i == _menuItems->currentSelection && inverseHighlight())) {
            s.writeStringInverse(optionText(item), _selectColor);
        } else if (i == _menuItems->currentSelection) {
            if (item.shortcutFirst) {
                s.writeCharC(item.shortcut, _selectColor);
                s.writeStringC(item.text, _selectColor);
            } else {
                s.writeStringC(item.text, _selectColor);
                s.writeCharC(item.shortcut, _selectColor);
            }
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
            MouseHotspots::keyForChar(item.shortcut));
        s.writeChar(' ');
    }
    _redraw = false;
}

Common::KeyState HorizontalMenu::pc98KeyState(char pc98Key) {
    if (pc98Key >= 'A' && pc98Key <= 'J')
        return Common::KeyState((KeyCode)(Common::KEYCODE_F1 + (pc98Key - 'A')));
    if (pc98Key >= 'K' && pc98Key <= 'T')
        return Common::KeyState((KeyCode)(Common::KEYCODE_F1 + (pc98Key - 'K')), 0,
            Common::KBD_SHIFT);
    if (pc98Key == 'U')
        return Common::KeyState(Common::KEYCODE_PAGEDOWN);
    if (pc98Key == 'V')
        return Common::KeyState(Common::KEYCODE_PAGEUP);
    return Common::KeyState();
}

bool HorizontalMenu::msgMouseDown(const MouseDownMessage &msg) {
    // No active check: like keys, a parent may forward clicks to a menu
    // that closed itself on its last choice (VerticalMenu does).
    if (msg._button != MouseMessage::MB_LEFT)
        return false;
    const Common::Point pos(msg._pos.x - _bounds.left, msg._pos.y - _bounds.top);
    if (!_hotspots.press(pos))
        return false;
    _redraw = true;
    drawText();
    return true;
}

bool HorizontalMenu::msgMouseUp(const MouseUpMessage &msg) {
    if (msg._button == MouseMessage::MB_RIGHT) {
        g_events->queueKey(Common::KeyState(Common::KEYCODE_ESCAPE, Common::ASCII_ESCAPE));
        return true;
    }
    if (msg._button != MouseMessage::MB_LEFT)
        return false;

    const bool wasPressed = _hotspots.pressed() != -1;
    const Common::Point pos(msg._pos.x - _bounds.left, msg._pos.y - _bounds.top);
    Common::KeyState key;
    const bool onWord = _hotspots.release(pos, key);
    if (wasPressed) {
        _redraw = true;
        drawText();
    }
    if (onWord)
        g_events->queueKey(key);
    // A press that left its word is cancelled; a click off the words goes on.
    return wasPressed;
}

bool HorizontalMenu::msgKeypress(const KeypressMessage &msg) {
    KeyCode keyCode = msg.keycode;
    // Without Num Lock the keypad sends the BIOS navigation scan codes.
    if (msg.ascii < '0' || msg.ascii > '9')
        keyCode = keypadToNavigation(keyCode);
    char asciiValue = (msg.ascii >= 'a' && msg.ascii <= 'z') ? msg.ascii - 32 : msg.ascii;
    bool handled = false;

    // singleItemMode: any key accepts (original "PRESS RETURN" behavior).
    if (_singleItemMode) {
        deactivate();
        if (_parent)
            g_events->postMenuResult(_parent->getName(), true, keyCode,
                0, Common::String(), true, false);
        return true;
    }

    if (isPc98()) {
        // DIALOG_HorizontalMenu: options answer their function keys; the
        // option cursor (',' '.' Space) and letter hotkeys do not exist.
        const char pc98Key = pc98MenuKey(msg);
        if (pc98Key) {
            _menuItems->assignPc98Keys();
            const int index = _menuItems->findByPc98Key(pc98Key);
            if (index != -1) {
                // Answer as the option's DOS hotkey would.
                const char hotkey = _menuItems->items[index].shortcut;
                KeyCode answer = keyCode;
                if (hotkey >= 'A' && hotkey <= 'Z')
                    answer = (KeyCode)(Common::KEYCODE_a + (hotkey - 'A'));
                else if (hotkey >= '0' && hotkey <= '9')
                    answer = (KeyCode)(Common::KEYCODE_0 + (hotkey - '0'));
                _menuItems->currentSelection = index;
                deactivate();
                if (_parent)
                    g_events->postMenuResult(_parent->getName(), true, answer,
                        index, Common::String(), true, false);
                return true;
            }
            // Page keys without a page option go on to the list menu.
            if (pc98Key != 'U' && pc98Key != 'V')
                return true;
        }
        if (keyCode == Common::KEYCODE_COMMA || keyCode == Common::KEYCODE_PERIOD
                || keyCode == Common::KEYCODE_SPACE
                || (asciiValue >= 'A' && asciiValue <= 'Z'))
            return true;
    }

    switch (keyCode) {
        case Common::KEYCODE_COMMA: {
			_menuItems->prevActive();
            _redraw = true;
            handled = true;
            break;
        }
        case Common::KEYCODE_PERIOD: {
			_menuItems->nextActive();
            _redraw = true;
            handled = true;
            break;
        }
        case Common::KEYCODE_SPACE: {
            deactivate();
            if (_parent)
                g_events->postMenuResult(_parent->getName(), true,
                    keyCode, _menuItems->currentSelection,
                    Common::String(), true, false);
            return true;
        }
		case Common::KEYCODE_RETURN: {
			// Enter/Return always means "confirm current vertical selection".
			// It never activates the highlighted horizontal option (original behavior).
			deactivate();
			if (_parent)
				g_events->postMenuResult(_parent->getName(), true,
					keyCode, _menuItems->currentSelection,
					Common::String(), true, false);
			return true;
		}
		case Common::KEYCODE_ESCAPE: {
            deactivate();
            if (_parent)
                g_events->postMenuResult(_parent->getName(), false, keyCode,
                    0, Common::String(), true, false);
			return true;
		}
    }

    if ((asciiValue >= 'A' && asciiValue <= 'Z') || (asciiValue >= '0' && asciiValue <= '9')) {
        int index = _menuItems->findByShortcut(asciiValue);
        if (index != -1 && _menuItems->items[index].active) {
            _menuItems->currentSelection = index;
            deactivate();
			if (_parent)
				g_events->postMenuResult(_parent->getName(), true, keyCode,
					index, Common::String(), true, false);
            return true;
        }
        if (!_allowNumPad && _postUnmatchedKeys) {
            deactivate();
            if (_parent)
                g_events->postMenuResult(_parent->getName(), true, keyCode,
                    255, Common::String(), true, false);
            return true;
        }
        if (_allowNumPad) {
        switch (asciiValue) {
            case '1': {
                keyCode = Common::KEYCODE_END;
                break;
            }
            case '2': {
                keyCode = Common::KEYCODE_DOWN;
                break;
            }
            case '3': {
                keyCode = Common::KEYCODE_PAGEDOWN;
                break;
            }
            case '4': {
                keyCode = Common::KEYCODE_LEFT;
                break;
            }
            case '5': {
                keyCode = Common::KEYCODE_SPACE;
                asciiValue = ' ';
                break;
            }
            case '6': {
                keyCode = Common::KEYCODE_RIGHT;
                break;
            }
            case '7': {
                keyCode = Common::KEYCODE_HOME;
                break;
            }
            case '8': {
                keyCode = Common::KEYCODE_UP;
                break;
            }
            case '9': {
                keyCode = Common::KEYCODE_PAGEUP;
                break;
            }
        }
        deactivate();
        if (_parent)
			g_events->postMenuResult(_parent->getName(), true, keyCode,
				0, Common::String(), true, false);
        return true;
        }
    }

    if (_allowNumPad && keyCode >= Common::KEYCODE_UP && keyCode <= Common::KEYCODE_PAGEDOWN) {
        deactivate();
        if (_parent)
			g_events->postMenuResult(_parent->getName(), true, keyCode,
				0, Common::String(), true, false);
        return true;
    }

    if (_redraw) drawText();
    return handled || _suppressUnhandledKeys;
}

} // namespace Dialogs
} // namespace Views
} // namespace Classic
} // namespace Goldbox

