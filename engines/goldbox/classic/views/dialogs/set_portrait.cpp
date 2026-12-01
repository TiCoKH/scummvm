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

#include "goldbox/classic/views/dialogs/set_portrait.h"
#include "goldbox/classic/views/dialogs/character_profile.h"
#include "goldbox/events.h"
#include "goldbox/vm_interface.h"

namespace Goldbox {
namespace Classic {
namespace Views {
namespace Dialogs {

using Common::String;
using Common::KeyCode;
using Common::Array;
using Goldbox::Data::ADnDCharacter;

namespace {
const byte kPromptColor = 13;
const byte kTextColor   = 10;
const byte kSelectColor = 15;
}

SetPortrait::SetPortrait(const String &name,
    ADnDCharacter *pc,
    CharacterProfile *profile) :
    Dialog(name), _pc(pc), _characterProfile(profile) {

    Array<String> labels;
    labels.push_back(VmInterface::getString("labels.head"));
    labels.push_back(VmInterface::getString("labels.body"));
    labels.push_back(VmInterface::getString("labels.keep"));
    _menuItems.generateMenuItems(labels, true);

    HorizontalMenuConfig cfg = {
        "",
        &_menuItems,
        kTextColor,
        kSelectColor,
        kPromptColor,
        false,
        true, 0, false
    };

    _menu = new HorizontalMenu(name + "_Menu", cfg);
    _menu->setParent(this);
    _menu->activate();
    setMouseOwner(true);
}

SetPortrait::~SetPortrait() {
    if (_menu) {
        _menu->setParent(nullptr);
        delete _menu;
        _menu = nullptr;
    }
}

bool SetPortrait::msgKeypress(const KeypressMessage &msg) {
    if (_menu) {
        return _menu->msgKeypress(msg);
    }
    return true;
}

bool SetPortrait::msgMouseDown(const MouseDownMessage &msg) {
    return _menu && _menu->send(msg);
}

bool SetPortrait::msgMouseUp(const MouseUpMessage &msg) {
    return _menu && _menu->send(msg);
}

void SetPortrait::draw() {
    if (_menu)
        _menu->draw();
}

void SetPortrait::cycleHead() {
    if (_pc->portrait.head < kMaxHead)
        _pc->portrait.head++;
    else
        _pc->portrait.head = kMinHead;

    if (_characterProfile) {
        _characterProfile->draw();
    }
    refresh();
}

void SetPortrait::cycleBody() {
    if (_pc->portrait.body < kMaxBody)
        _pc->portrait.body++;
    else
        _pc->portrait.body = kMinBody;

    if (_characterProfile) {
        _characterProfile->draw();
    }
    refresh();
}

void SetPortrait::refresh() {
    if (_menu) {
        _menu->setRedraw();
        _menu->draw();
    }
}

void SetPortrait::handleMenuResult(const MenuResultMessage &result) {
	bool success = result._success;
	Common::KeyCode key = result._keyCode;
	short value = result._hasIntValue ? (short)result._intValue : 0;

    if (!success) {
        if (_parent) {
			g_events->postMenuResult(_parent->getName(), false,
				key, value, Common::String(), true, false);
        }
        return;
    }

    switch (key) {
    case Common::KEYCODE_h:
        cycleHead();
        break;
    case Common::KEYCODE_b:
        cycleBody();
        break;
    case Common::KEYCODE_k:
        if (_parent) {
			g_events->postMenuResult(_parent->getName(), true,
				key, 0, Common::String(), true, false);
        } else {
            debug(6, "SetPortrait::handleMenuResult - ERROR: No parent set!");
        }
        break;
    default:
        debug(6, "SetPortrait::handleMenuResult - unknown key %d", key);
        break;
    }
}

} // namespace Dialogs
} // namespace Views
} // namespace Classic
} // namespace Goldbox
