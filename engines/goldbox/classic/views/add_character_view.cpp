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

#include "common/system.h"
#include "common/file.h"
#include "common/fs.h"
#include "common/path.h"
#include "graphics/palette.h"
#include "goldbox/engine.h"
#include "goldbox/vm_interface.h"
#include "goldbox/classic/views/add_character_view.h"
#include "goldbox/classic/views/dialogs/vertical_menu.h"
#include "goldbox/data/adnd_character.h"
#include "goldbox/classic/classic_engine.h"

namespace Goldbox {
namespace Classic {
namespace Views {

namespace {

static Common::Path getCharacterSavePath() {
    if (Goldbox::g_engine)
        return Goldbox::g_engine->resolveSavePath();

    return Common::Path();
}

} // namespace

AddCharacterView::AddCharacterView()
        : View("AddCharacter"),
            _rosterList(new Goldbox::MenuItemList()),
            _rosterMenu(nullptr) {

    loadRosterList();
    _promptOptions.push_back(VmInterface::getString("labels.add"));
    _promptOptions.push_back(VmInterface::getString("labels.exit"));

    Dialogs::VerticalMenuConfig menuConfig = {
        VmInterface::getString("addchar.prompt"),  // promptTxt
        &_promptOptions,     // promptOptions (pointer)
        _rosterList,         // menuItemList (initialized later)
        13,                  // headColor
        10,                  // textColor
        15,                  // selectColor
        1, 2, 38, 22,        // bounds
        "",                  // title
        false                // addExit
    };
    _rosterMenu = new Dialogs::VerticalMenu("RosterMenu", menuConfig);
    subView(_rosterMenu);
}

AddCharacterView::~AddCharacterView() {
    delete _rosterMenu;
    delete _rosterList;
}

void AddCharacterView::draw() {
	Surface s = getSurface();

	drawWindow(1, 1, 38, 22);

    if (_rosterMenu) {
        _rosterMenu->draw();
    }

	delaySeconds(10);

}

bool AddCharacterView::msgFocus(const FocusMessage &msg) {
    loadRosterList();
    showRosterMenu();
	return true;
}

bool AddCharacterView::msgUnfocus(const UnfocusMessage &msg) {
    if (_rosterMenu) {
        _rosterMenu->deactivate();
    }
	return true;
}

void AddCharacterView::timeout() {
//	replaceView("Codewheel");
}

void AddCharacterView::showRosterMenu() {
    if (!_rosterMenu)
        return;
    _rosterMenu->rebuild(_rosterList, "");
    _rosterMenu->activate();
    redraw();
}

void AddCharacterView::handleMenuResult(const MenuResultMessage &result) {
    short value = result._hasIntValue ? (short)result._intValue : 0;
    Common::KeyCode key = result._keyCode;

	switch (key) {
	case Common::KEYCODE_RETURN:
	case Common::KEYCODE_a:
		loadCharacter(value);
		break;

	case Common::KEYCODE_ESCAPE:
	case Common::KEYCODE_e:
		replaceView("Mainmenu");
		break;

	default:
		break;
	}
}

Common::String AddCharacterView::formatFilename(const Common::String &name) {
    Common::String formattedName;

    for (uint i = 0; i < name.size() && formattedName.size() < 8; ++i) {
        if (name[i] != ' ') {
            formattedName += name[i];
        }
    }
    return formattedName;
}

void AddCharacterView::loadCharacter(int selectedIndex) {
    if (!_rosterList || selectedIndex < 0 ||
            selectedIndex >= (int)_rosterList->items.size()) {
        warning("Invalid roster selection index: %d", selectedIndex);
        return;
    }

    Common::String characterName = _rosterList->items[selectedIndex].text;
    if (characterName.hasPrefix("*")) {
        debug(4, "Character already added: %s", characterName.c_str());
        return;
    }

    if (_characterDataPath.empty())
        _characterDataPath = getCharacterSavePath();

    Common::String errorMessage;
    Goldbox::Data::ADnDCharacter *character =
        loadEntry(selectedIndex, characterName, errorMessage);
    if (!character) {
        warning("Cannot add %s: %s", characterName.c_str(), errorMessage.c_str());
        g_system->displayMessageOnOSD(Common::U32String(errorMessage));
        return;
    }

    if (!admitCharacter(*character)) {
        delete character;
        return;
    }
    Classic::g_engine->addPartyMember(character);

    // Mark as loaded
    _rosterList->items[selectedIndex].text = "* " + characterName;
    _rosterMenu->redrawLine(selectedIndex);

    if (partyComplete())
        replaceView("Mainmenu");
}

bool AddCharacterView::admitCharacter(const Data::ADnDCharacter &character) {
    (void)character;
    return true;
}

bool AddCharacterView::partyComplete() const {
    return Goldbox::VmInterface::getParty()->size() >= MAX_PC_IN_PARTY;
}
Goldbox::Data::ADnDCharacter *AddCharacterView::loadEntry(int index,
        const Common::String &name, Common::String &errorMessage) {
    (void)index;
    return Classic::g_engine->loadRosterCharacter(_characterDataPath,
        formatFilename(name), errorMessage);
}

void AddCharacterView::loadRosterList() {
    _rosterList->items.clear();

    _characterDataPath = getCharacterSavePath();
    if (_characterDataPath.empty()) {
        warning("Failed to resolve legacy save directory for CHARLIST.TXT");
        return;
    }

    Common::FSNode saveNode(_characterDataPath);
    if (!saveNode.exists() || !saveNode.isDirectory()) {
        warning("Legacy save directory missing: %s",
            _characterDataPath.toString().c_str());
        return;
    }

    Common::StringArray rosterNames;
    if (Classic::g_engine->listRoster(_characterDataPath, rosterNames)) {
        for (uint i = 0; i < rosterNames.size(); ++i) {
            Goldbox::MenuItem item;
            item.text = rosterNames[i];
            item.active = true;
            _rosterList->items.push_back(item);
        }
        return;
    }

    const Common::String listName =
        Classic::g_engine->rosterListFile();
    Common::Path charListPath = _characterDataPath / listName;
    Common::File charListFile;
    if (!charListFile.open(Common::FSNode(charListPath))) {
        Common::String lowerName = listName;
        lowerName.toLowercase();
        charListPath = _characterDataPath / lowerName;
        if (!charListFile.open(Common::FSNode(charListPath))) {
            warning("Failed to open CHARLIST.TXT in legacy save directory: %s",
                _characterDataPath.toString().c_str());
            return;
        }
    }

    while (!charListFile.eos()) {
        Common::String line = charListFile.readLine();
        line.trim();
        if (line.empty())
            continue;

        Goldbox::MenuItem item;
        item.text = line;
        item.active = true;
        _rosterList->items.push_back(item);
    }
    charListFile.close();

    debug(4, "Loaded CHARLIST.TXT from %s (%d entries)",
        charListPath.toString().c_str(),
        (int)_rosterList->items.size());
}

} // namespace Views
} // namespace Classic
} // namespace Goldbox
