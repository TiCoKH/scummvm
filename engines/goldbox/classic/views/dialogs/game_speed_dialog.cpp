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

#include "goldbox/classic/views/dialogs/game_speed_dialog.h"
#include "goldbox/classic/views/dialogs/horizontal_menu.h"
#include "goldbox/engine.h"
#include "goldbox/events.h"
#include "goldbox/gfx/backend/gfx_backend.h"
#include "goldbox/vm_interface.h"

namespace Goldbox {
namespace Classic {
namespace Views {
namespace Dialogs {

GameSpeedDialog::GameSpeedDialog()
    : Dialog("GameSpeed"), _horizontalMenu(nullptr), _speed(kMinSpeed) {
    setBounds(Window(0, 24, 39, 24));
}

GameSpeedDialog::~GameSpeedDialog() {
    delete _horizontalMenu;
}

int GameSpeedDialog::clampSpeed(int speed) {
    if (speed < kMinSpeed)
        return kMinSpeed;
    if (speed > kMaxSpeed)
        return kMaxSpeed;
    return speed;
}

uint GameSpeedDialog::speedToTextDelay(int speed) {
    // 0..9 (0 = fastest) onto the engine's 1..5 text-delay (1 = fastest).
    const int clamped = clampSpeed(speed);
    return static_cast<uint>(1 + (clamped * 4 + 4) / 9);
}

int GameSpeedDialog::textDelayToSpeed(uint textDelay) {
    // Inverse of speedToTextDelay for seeding the working value; snaps the
    // 1..5 control back onto a representative 0..9 point.
    int delay = static_cast<int>(textDelay);
    if (delay < 1)
        delay = 1;
    if (delay > 5)
        delay = 5;
    return clampSpeed((delay - 1) * 9 / 4);
}

void GameSpeedDialog::rebuild() {
    delete _horizontalMenu;
    _horizontalMenu = nullptr;

    _menuModel.items.clear();
    _menuModel.currentSelection = 0;

    Common::Array<Common::String> labels;

    // S increments (slower); available below the 0..9 maximum.
    if (_speed < kMaxSpeed)
        labels.push_back(VmInterface::getString("labels.slower"));

    // F decrements (faster); available above the 0..9 minimum.
    if (_speed > kMinSpeed)
        labels.push_back(VmInterface::getString("labels.faster"));

    labels.push_back(VmInterface::getString("labels.exit"));

    _menuModel.generateMenuItems(labels, true);

    const Common::String prompt = Common::String::format(
        VmInterface::getString("speed.label").c_str(), _speed);

    HorizontalMenuConfig cfg;
    cfg.promptTxt             = prompt;
    cfg.menuItemList          = &_menuModel;
    cfg.textColor             = 10;
    cfg.selectColor           = 15;
    cfg.promptColor           = 10;
    cfg.allowNumPad           = false;
    cfg.suppressUnhandledKeys = false;
    cfg.backgroundColor       = _backgroundColor;
    cfg.singleItemMode        = false;

    _horizontalMenu = new HorizontalMenu("GameSpeedHMenu", cfg);
    _horizontalMenu->setParent(this);
    _horizontalMenu->activate();
}

void GameSpeedDialog::activate() {
    Dialog::activate();
    _backgroundColor =
        (VmInterface::getGameStatus() == GS_COMBAT)
            ? ::Goldbox::Gfx::combatBackgroundColor() : 0;
    _speed = textDelayToSpeed(g_engine ? g_engine->getTextDelay() : 1);
    rebuild();
}

void GameSpeedDialog::deactivate() {
    if (_horizontalMenu) {
        _horizontalMenu->deactivate();
        delete _horizontalMenu;
        _horizontalMenu = nullptr;
    }
    Dialog::deactivate();
}

void GameSpeedDialog::draw() {
    if (!_isVisible || !_horizontalMenu)
        return;
    Surface s = getSurface();
    s.clearBox(0, 24, 39, 24, _backgroundColor);
    _horizontalMenu->setRedraw();
    _horizontalMenu->draw();
}

bool GameSpeedDialog::msgKeypress(const KeypressMessage &msg) {
    if (!_isActive || !_horizontalMenu)
        return false;
    return _horizontalMenu->msgKeypress(msg);
}

void GameSpeedDialog::confirmAndReturn() {
    // Apply the chosen 0..9 speed onto the engine timing control, then hand
    // control back to the parent submenu. Changing speed never consumes the
    // actor action: the parent simply recreates its own menu on return.
    if (g_engine)
        g_engine->setTextDelay(speedToTextDelay(_speed));
    deactivate();
    if (_parent)
        g_events->postMenuResult(_parent->getName(), true,
            Common::KEYCODE_RETURN, 0, Common::String(), false, false);
}

void GameSpeedDialog::handleMenuResult(const MenuResultMessage &result) {
    if (!result._success) {
        // Escape — confirm current value and return to parent.
        confirmAndReturn();
        return;
    }

    // HorizontalMenu posts _keyCode = the shortcut key that was pressed.
    char key = static_cast<char>(result._keyCode);
    if (key >= 'a' && key <= 'z')
        key = static_cast<char>(key - 32);

    if (key == 'S') {
        // Slower: step toward 9, bounded by the original range.
        _speed = clampSpeed(_speed + 1);
        rebuild();
        return;
    }

    if (key == 'F') {
        // Faster: step toward 0, bounded by the original range.
        _speed = clampSpeed(_speed - 1);
        rebuild();
        return;
    }

    // Exit (E), Return, or Space — confirm and return to parent.
    confirmAndReturn();
}

} // namespace Dialogs
} // namespace Views
} // namespace Classic
} // namespace Goldbox
