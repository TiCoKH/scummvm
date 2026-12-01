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

#ifndef GOLDBOX_CLASSIC_VIEWS_DIALOGS_HORIZONTAL_MENU_H
#define GOLDBOX_CLASSIC_VIEWS_DIALOGS_HORIZONTAL_MENU_H

#include "goldbox/classic/views/dialogs/dialog.h"
#include "goldbox/classic/views/mouse_hotspots.h"
#include "goldbox/core/menu_item.h"

namespace Goldbox {
namespace Classic {
namespace Views {
namespace Dialogs {

struct HorizontalMenuConfig {
    Common::String promptTxt;
    Goldbox::MenuItemList *menuItemList;
    int textColor;
    int selectColor;
    int promptColor;
    bool allowNumPad;
    // No default member initializers below: one would make this a
    // non-aggregate under C++11, breaking brace-init call sites elsewhere.
    // Callers must set these explicitly.
    bool suppressUnhandledKeys;
    int backgroundColor;
    bool singleItemMode;
};

class HorizontalMenu : public Dialog {
private:
    Goldbox::MenuItemList *_menuItems;
    int _textColor;
    int _selectColor;
    int _promptColor;
    int _backgroundColor;
    Common::String _promptTxt;
    bool _allowNumPad;
    bool _suppressUnhandledKeys;
    bool _singleItemMode;
    bool _postUnmatchedKeys = false;
    bool _partySelect = false;
    bool _redraw = true;
    /** The option words, as the Amiga version's gadgets. */
    MouseHotspots _hotspots;

    void drawText();
    static Common::KeyCode keypadToNavigation(Common::KeyCode keyCode);

public:
    /**
     * MenuHorizontalCS: a letter or digit that is no hotkey ends the menu
     * with selection 255 (used by ECL HORIZONTAL MENU only).
     */
    void setPostUnmatchedKeys(bool post) { _postUnmatchedKeys = post; }

    /**
     * Whether a click off the words may select a party member: the menus
     * whose callers run PARTY_iterator after a click.
     */
    void setPartySelect(bool select) { _partySelect = select; }
    bool partySelect() const { return _partySelect; }

    HorizontalMenu(const Common::String &name, const HorizontalMenuConfig &config);

    void activate() override;
    /** Also drops a pending redraw: a hidden menu must not paint the line. */
    void deactivate() override;

    /** Whether the game shows the chosen option inverse (Curse's menus). */
    static bool inverseHighlight();
    /** The option's word in screen order: its hotkey and the rest. */
    static Common::String optionText(const Goldbox::MenuItem &item);

    /** The PC-98 version: menus answer function keys (DIALOG_HorizontalMenu). */
    static bool isPc98();
    /**
     * The PC-98 menu key of a key press: F1-F10 = A-J, SHIFT+F1-F10 = K-T,
     * Page Down (ROLL UP) = U, Page Up (ROLL DOWN) = V; 0 for other keys.
     */
    static char pc98MenuKey(const KeypressMessage &msg);
    /**
     * Draw a PC-98 bottom line in half-width characters (the 80-column text
     * of the original): the prompt, then each option as its key label in
     * keyColor and its word in textColor.
     */
    static void drawPc98Line(Surface &s, const Common::String &prompt, int promptColor,
        const Goldbox::MenuItemList &items, int keyColor, int textColor,
        MouseHotspots *hotspots = nullptr);
    /** The function key of a PC-98 menu key letter (see pc98MenuKey()). */
    static Common::KeyState pc98KeyState(char pc98Key);
    bool msgKeypress(const KeypressMessage &msg) override;
    /**
     * DIALOG_HorizontalMenu's gadgets: releasing the left button on the
     * word it was pressed on types the word's hotkey; the right button
     * (MENUUP) is Escape. Clicks elsewhere go on to the parent.
     */
    bool msgMouseDown(const MouseDownMessage &msg) override;
    bool msgMouseUp(const MouseUpMessage &msg) override;
    void setRedraw() { _redraw = true; }
    void setBackgroundColor(int color) { _backgroundColor = color; }
    void draw() override;
};

} // namespace Dialogs
} // namespace Views
} // namespace Classic
} // namespace Goldbox

#endif // GOLDBOX_CLASSIC_VIEWS_DIALOGS_HORIZONTAL_MENU_H
