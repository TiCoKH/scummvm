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

#include "goldbox/core/menu_item.h"

namespace Goldbox {

MenuItem MenuItemList::getCurrentSelection() const {
    return items[currentSelection];
}

Common::String MenuItem::word() const {
    Common::String w = shortcutFirst ? Common::String(shortcut) + text
        : text + Common::String(shortcut);
    w.toUppercase();
    w.trim();
    return w;
}

namespace {

// The keys of the PC-98 menus (GAME.EXE/GAME.OVR "X>" markers), by the
// word of the DOS option: Area/Save/Buy... f.1, View f.2, Cast/Magic f.3,
// Encamp/Rest f.4, Alter/Display f.5, Search/Appraise f.6, Look/Done f.7,
// Quick f.8, Exit/No f.10.
struct Pc98WordKey {
    const char *word;
    char key;
};

const Pc98WordKey kPc98WordKeys[] = {
    // f.1: the main action
    { "AREA", 'A' }, { "SAVE", 'A' }, { "SCRIBE", 'A' }, { "ORDER", 'A' },
    { "BUY", 'A' }, { "HEAL", 'A' }, { "MOVE", 'A' }, { "QUIT", 'A' },
    { "KEEP", 'A' }, { "YES", 'A' }, { "COMBAT", 'A' }, { "HAUGHTY", 'A' },
    { "MONEY", 'A' }, { "DAYS", 'A' },
    // f.2
    { "VIEW", 'B' }, { "MEMORIZE", 'B' }, { "DROP", 'B' }, { "NEXT", 'B' },
    { "WAIT", 'B' }, { "SLY", 'B' }, { "ITEMS", 'B' }, { "BANDAGE", 'B' },
    { "HEAD", 'B' }, { "HOURS", 'B' },
    // f.3
    { "CAST", 'C' }, { "MAGIC", 'C' }, { "SPEED", 'C' }, { "TAKE", 'C' },
    { "PREV", 'C' }, { "FLEE", 'C' }, { "NICE", 'C' }, { "BODY", 'C' },
    { "MINS", 'C' }, { "MINUTES", 'C' },
    // f.4
    { "ENCAMP", 'D' }, { "REST", 'D' }, { "ICON", 'D' }, { "USE", 'D' },
    { "POOL", 'D' }, { "DELAY", 'D' }, { "PARLAY", 'D' }, { "ADVANCE", 'D' },
    { "MEEK", 'D' },
    // f.5
    { "ALTER", 'E' }, { "DISPLAY", 'E' }, { "PICS", 'E' }, { "SHARE", 'E' },
    { "TURN", 'E' }, { "GUARD", 'E' }, { "ABUSIVE", 'E' },
    // f.6, f.7, f.8
    { "SEARCH", 'F' }, { "APPRAISE", 'F' }, { "AIM", 'F' }, { "ADD", 'F' },
    { "LOOK", 'G' }, { "DONE", 'G' }, { "EXCHANGE", 'G' }, { "SUBTRACT", 'G' },
    { "QUICK", 'H' },
    // f.10: leave
    { "EXIT", 'J' }, { "NO", 'J' }
};

char pc98KeyForWord(const Common::String &word) {
    for (const Pc98WordKey &wk : kPc98WordKeys) {
        if (word == wk.word)
            return wk.key;
    }
    return 0;
}

} // namespace

void MenuItemList::assignPc98Keys() {
    bool used[26] = {};
    for (MenuItem &item : items) {
        item.pc98Key = pc98KeyForWord(item.word());
        // A word whose key another option already has takes a free one.
        if (item.pc98Key && used[item.pc98Key - 'A'])
            item.pc98Key = 0;
        if (item.pc98Key)
            used[item.pc98Key - 'A'] = true;
    }
    // f.10 stays for leaving; ROLL UP/DOWN are not given out.
    used['J' - 'A'] = true;
    for (MenuItem &item : items) {
        if (item.pc98Key)
            continue;
        for (char k = 'A'; k <= 'T'; ++k) {
            if (!used[k - 'A']) {
                item.pc98Key = k;
                used[k - 'A'] = true;
                break;
            }
        }
    }
}

int MenuItemList::findByPc98Key(char key) const {
    for (uint i = 0; i < items.size(); i++) {
        if (items[i].pc98Key == key && items[i].active)
            return i;
    }
    return -1;
}

Common::String MenuItemList::pc98KeyLabel(char key) {
    if (key == 'U')
        return "UP";
    if (key == 'V')
        return "DOWN";
    if (key >= 'A' && key <= 'T')
        return Common::String::format("F%d", key - 'A' + 1);
    return Common::String();
}

void MenuItemList::generateMenuItems(const Common::Array<Common::String> &menuStrings, bool generateShortcuts) {
    for (uint8 i = 0; i < menuStrings.size(); i++) {
        MenuItem item;
        item.shortcut = '\0';
        item.text = menuStrings[i];
        item.active = true;
        item.shortcutFirst = generateShortcuts;
        items.push_back(item);
    }
    if (generateShortcuts) {
        for (uint i = 0; i < items.size(); i++) {
            generateShortcut(i);
        }
    }
}

void MenuItemList::generateShortcut(uint index) {
    if (index >= items.size())
        return;

    MenuItem &item = items[index];
    item.shortcut = item.text.c_str()[0];
    item.text = item.text.substr(1);
}

void MenuItemList::setShortcutToLast(uint index) {
    if (index < items.size()) {
        MenuItem &item = items[index];
        size_t length = item.text.size();

        if (length > 0) {
            Common::String newText = Common::String(item.shortcut) + item.text;
            item.shortcut = newText[newText.size() - 1];
            item.text = newText.substr(0, newText.size() - 1);
            item.shortcutFirst = false;
        }
    }
}

void MenuItemList::activate(uint index) {
    items[index].active = true;
}

void MenuItemList::deactivate(uint index) {
    items[index].active = false;
}

bool MenuItemList::isActive(uint index) {
    return items[index].active;
}

int MenuItemList::findByShortcut(char shortcut) const {
    for (uint i = 0; i < items.size(); i++) {
        if (items[i].shortcut == shortcut && items[i].active) {
            return i;
        }
    }
    return -1;
}

bool MenuItemList::isActiveShortcut(char shortcut) const {
    for (uint i = 0; i < items.size(); i++) {
        if (items[i].shortcut == shortcut && items[i].active) {
            return true;
        }
    }
    return false;
}

void MenuItemList::next() {
    currentSelection = (currentSelection + 1) % items.size();
}

void MenuItemList::prev() {
    currentSelection = (currentSelection == 0) ? items.size() - 1 : currentSelection - 1;

}

void MenuItemList::nextActive() {
    do {
        currentSelection = (currentSelection + 1) % items.size();
    } while (!items[currentSelection].active);
}

void MenuItemList::prevActive() {
    do {
        currentSelection = (currentSelection == 0) ? items.size() - 1 : currentSelection - 1;
    } while (!items[currentSelection].active);
}

void MenuItemList::push_back(const Common::String &text) {
    MenuItem item;
    item.text = text;
    item.shortcut = '\0';
    item.active = true;
    item.shortcutFirst = true;
    items.push_back(item);
}

} // namespace Goldbox
