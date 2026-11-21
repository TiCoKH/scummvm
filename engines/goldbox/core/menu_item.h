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

#ifndef GOLDBOX_CORE_MENU_ITEM_H
#define GOLDBOX_CORE_MENU_ITEM_H

#include "common/array.h"
#include "common/str.h"

namespace Goldbox {

struct MenuItem {
    char shortcut;
    Common::String text;
    bool active = true;
    bool shortcutFirst = true;
    /**
     * PC-98: the function key of the option as the letter of its menu
     * marker ("A>"): A-I = f.1-f.9, J = f.10, K-T = SHIFT+f.1-f.10,
     * U = ROLL UP, V = ROLL DOWN. Set by MenuItemList::assignPc98Keys().
     */
    char pc98Key = 0;

    /** The option's whole word, upper case (hotkey and text). */
    Common::String word() const;
};

struct MenuItemList {
    Common::Array<MenuItem> items;
    int currentSelection;

    MenuItemList() : currentSelection(0) {}

    MenuItem getCurrentSelection() const;

    void push_back(const Common::String &text);

    void generateMenuItems(const Common::Array<Common::String> &menuStrings, bool generateShortcuts);
    void generateShortcut(uint index);
    void setShortcutToLast(uint index);
    void activate(uint index);
    void deactivate(uint index);
    bool isActive(uint index);
    int findByShortcut(char shortcut) const;
    bool isActiveShortcut(char shortcut) const;

    /**
     * PC-98: give each option its function key. The PC-98 menus use the
     * same key for a word in every menu (View f.2, Speed f.3, Exit f.10 ...);
     * other words take the next free key.
     */
    void assignPc98Keys();
    /** The active option with a PC-98 key letter, or -1. */
    int findByPc98Key(char key) const;
    /** The key label of a PC-98 key letter: "F1".."F20", "UP", "DOWN". */
    static Common::String pc98KeyLabel(char key);
    void next();
    void prev();
    void nextActive();
    void prevActive();
};

} // namespace Goldbox

#endif // GOLDBOX_CORE_MENU_ITEM_H
