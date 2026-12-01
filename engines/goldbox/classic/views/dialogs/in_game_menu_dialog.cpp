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

#include "goldbox/classic/views/dialogs/in_game_menu_dialog.h"
#include "goldbox/classic/views/dialogs/horizontal_menu.h"
#include "goldbox/classic/classic_engine.h"
#include "goldbox/events.h"
#include "goldbox/vm_interface.h"

namespace Goldbox {
namespace Classic {
namespace Views {
namespace Dialogs {

InGameMenuDialog::InGameMenuDialog(const Common::String &name)
    : Dialog(name), _mode(kModeDungeon), _horizontalMenu(nullptr) {
    setBounds(Window(0, 24, 39, 24));
}

InGameMenuDialog::~InGameMenuDialog() {
    if (_horizontalMenu) {
        delete _horizontalMenu;
        _horizontalMenu = nullptr;
    }
}

void InGameMenuDialog::buildMenuModel() {
    _menuModel.items.clear();
    _menuModel.currentSelection = 0;

    Common::Array<Common::String> menuStrings;
    if (_mode == kModeCamping) {
        menuStrings.push_back(VmInterface::getString("labels.save"));
        menuStrings.push_back(VmInterface::getString("labels.view"));
        menuStrings.push_back(VmInterface::getString("labels.magic"));
        menuStrings.push_back(VmInterface::getString("labels.rest"));
        menuStrings.push_back(VmInterface::getString("labels.alter"));
        menuStrings.push_back(VmInterface::getString("labels.exit"));
    } else {
        if (_mode == kModeDungeon)
            menuStrings.push_back(VmInterface::getString("labels.area"));
        menuStrings.push_back(VmInterface::getString("labels.cast"));
        menuStrings.push_back(VmInterface::getString("labels.view"));
        menuStrings.push_back(VmInterface::getString("labels.encamp"));
        menuStrings.push_back(VmInterface::getString("labels.search"));
        menuStrings.push_back(VmInterface::getString("labels.look"));
    }

    _menuModel.generateMenuItems(menuStrings, true);
}

void InGameMenuDialog::setMode(MapMode mode) {
    if (_mode != mode) {
        _mode = mode;
        if (_isActive)
            activate();
    }
}

void InGameMenuDialog::activate() {
    // Avoid redundant re-activation (prevents menu flicker and allocations).
    if (_isActive && _horizontalMenu)
        return;

    debug(3, "InGameMenuDialog::activate() called");
    Dialog::activate();

    if (_horizontalMenu) {
        delete _horizontalMenu;
        _horizontalMenu = nullptr;
    }

    buildMenuModel();

    HorizontalMenuConfig cfg;
    cfg.promptTxt = "";
    cfg.menuItemList = &_menuModel;
    cfg.textColor = 10;
    cfg.selectColor = 15;
    cfg.promptColor = 15;
    cfg.allowNumPad = true;
    cfg.suppressUnhandledKeys = false;
    cfg.backgroundColor = 0;
    cfg.singleItemMode = false;

    _horizontalMenu = new HorizontalMenu("InGameHMenu", cfg);
    _horizontalMenu->setPartySelect(true);   // MapMainMenu
    _horizontalMenu->activate();
}

void InGameMenuDialog::deactivate() {
    if (_horizontalMenu) {
        _horizontalMenu->deactivate();
        delete _horizontalMenu;
        _horizontalMenu = nullptr;
    }
    Dialog::deactivate();
}

void InGameMenuDialog::draw() {
    if (!_isVisible)
        return;
    debug(3, "InGameMenuDialog::draw() _isActive=%d _horizontalMenu=%p",
        (int)_isActive, (void*)_horizontalMenu);
    if (_horizontalMenu) {
        _horizontalMenu->setRedraw();
        _horizontalMenu->draw();
    }
}

bool InGameMenuDialog::msgKeypress(const KeypressMessage &msg) {
    if (!_isActive || !_horizontalMenu)
        return false;

    // Forward key to HorizontalMenu. It handles shortcuts and navigation.
    // Since HorizontalMenu will deactivate itself and post a result we can't
    // receive (not in tree), we instead check if it handled the key and
    // inspect what happened.
    bool wasActive = _horizontalMenu->isActive();
    bool handled = _horizontalMenu->msgKeypress(msg);

    if (!handled)
        return false;

    // HorizontalMenu handled the key. If it deactivated (selection made),
    // queue a menu result for InGameView and reactivate.
    if (wasActive && !_horizontalMenu->isActive()) {
        Common::KeyCode resultKey = msg.keycode;
        bool hasResult = false;

        // Check arrow/numpad movement keys.
        switch (msg.keycode) {
        case Common::KEYCODE_UP:
        case Common::KEYCODE_KP8:
        case Common::KEYCODE_DOWN:
        case Common::KEYCODE_KP2:
        case Common::KEYCODE_LEFT:
        case Common::KEYCODE_KP4:
        case Common::KEYCODE_RIGHT:
        case Common::KEYCODE_KP6:
            resultKey = msg.keycode;
            hasResult = true;
            break;
        default:
            break;
        }

        // Check shortcut letter match.
        if (!hasResult) {
            char ascii = msg.ascii;
            if (ascii >= 'a' && ascii <= 'z')
                ascii = ascii - 32;
            for (int i = 0; i < (int)_menuModel.items.size(); ++i) {
                if (_menuModel.items[i].shortcut == ascii) {
                    resultKey = msg.keycode;
                    hasResult = true;
                    break;
                }
            }
        }

        // RETURN confirms the currently selected item.
        if (!hasResult && msg.keycode == Common::KEYCODE_RETURN) {
            int sel = _menuModel.currentSelection;
            if (sel >= 0 && sel < (int)_menuModel.items.size()) {
                // Convert shortcut char to keycode.
                char sc = _menuModel.items[sel].shortcut;
                if (sc >= 'A' && sc <= 'Z')
                    resultKey = static_cast<Common::KeyCode>(sc + 32);
                else
                    resultKey = static_cast<Common::KeyCode>(sc);
                hasResult = true;
            }
        }

        if (hasResult && g_events)
            g_events->postMenuResult("InGame", true, resultKey);

        // Reactivate the menu to stay persistent (DIALOG_InGame loops).
        // Don't call activate() — just reactivate the existing HorizontalMenu.
        if (_horizontalMenu) {
            _horizontalMenu->activate();
            _horizontalMenu->setRedraw();
        }
    }

    return true;
}

} // namespace Dialogs
} // namespace Views
} // namespace Classic
} // namespace Goldbox
