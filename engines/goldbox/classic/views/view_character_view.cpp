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

#include "goldbox/vm_interface.h"
#include "goldbox/events.h"
#include "goldbox/data/rules/rules_types.h"
#include "goldbox/data/adnd_character.h"
#include "goldbox/classic/views/dialogs/items_menu.h"
#include "goldbox/classic/views/dialogs/spells_menu.h"
#include "goldbox/classic/views/view_character_view.h"
#include "goldbox/classic/classic_engine.h"

namespace Goldbox {
namespace Classic {
namespace Views {

ViewCharacterView::ViewCharacterView()
        : View("ViewCharacter"),
            _character(nullptr),
            _horizontalMenu(nullptr),
            _profileDialog(nullptr),
            _itemsMenu(nullptr),
            _spellsMenu(nullptr),
            _activeSubView(nullptr) {

    Dialogs::HorizontalMenuConfig menuConfig = {
        VmInterface::getString("charview.prompt"), // promptTxt
        &_menuList,
        10, // textColor
        15, // selectColor
        13, // promptColor
        false, // allowNumPad
        true, 0, false
    };
    _horizontalMenu = new Dialogs::HorizontalMenu("CharacterHorizontalMenu", menuConfig);
    _profileDialog = Classic::g_engine->createCharacterProfile("CharacterProfile");
    _itemsMenu = new Dialogs::ItemsMenu("ItemsMenu");
    _spellsMenu = new Dialogs::SpellsMenu("SpellsMenu");
    attachDialog(_profileDialog);
    attachDialog(_horizontalMenu);
    // Don't add ItemsMenu as subView yet - only when activated

    // Don't call setStage here - defer to activate() when character data is available
}

ViewCharacterView::~ViewCharacterView() {
    if (_horizontalMenu) {
        delete _horizontalMenu;
        _horizontalMenu = nullptr;
    }
    if (_profileDialog) {
        delete _profileDialog;
        _profileDialog = nullptr;
    }
    if (_itemsMenu) {
        delete _itemsMenu;
        _itemsMenu = nullptr;
    }
    if (_spellsMenu) {
        delete _spellsMenu;
        _spellsMenu = nullptr;
    }
}

void ViewCharacterView::buildMenu() {
    _menuList.items.clear();
    _menuList.currentSelection = 0;

    if (!_character)
        return;

    Common::Array<Common::String> labels;

    // Add Items if character has any
    if (_character->hasItems()) {
        labels.push_back(VmInterface::getString("labels.items"));
    }

    // Check for memorized spells
    const bool hasMemoSpells = _character->haveMemorizedSpell();

    // Check for valuables using proper API
    const bool hasValuables = _character->hasValuables();

    // Add Spells if character has any memorized spells
    if (hasMemoSpells) {
        labels.push_back(VmInterface::getString("labels.spells"));
    }

    // Add Trade if: has valuables AND not in combat AND
    // (npc < 0x80 OR enabled == 0 OR status == STATUS_ANIMATED)
    const bool tradeAllowed = !_character->isNpc() || (!_character->enabled) ||
        (_character->healthStatus == Goldbox::Data::S_ANIMATED);
    if (hasValuables && tradeAllowed) {
        if (Goldbox::VmInterface::getGameStatus() != GS_COMBAT) {
            labels.push_back(VmInterface::getString("labels.trade"));
        }
    }

    // Add Drop if character has valuables
    if (hasValuables) {
        labels.push_back(VmInterface::getString("labels.drop"));
    }
/* Addendum: For now, always show Rename for player characters, as it doesn't require a working prompt dialog yet
    // Add Rename if character is not NPC
    if (!_character->isNpc()) {
        labels.push_back(VmInterface::getString("labels.rename"));
    }
*/
    labels.push_back(VmInterface::getString("labels.exit"));

    _menuList.generateMenuItems(labels, true);
    if (_horizontalMenu) {
        _horizontalMenu->setRedraw();
    }
}

void ViewCharacterView::syncSelectedCharacter(bool forceRefresh) {
    Goldbox::Data::ADnDCharacter *selectedCharacter =
        static_cast<Goldbox::Data::ADnDCharacter *>(
            VmInterface::getSelectedCharacter()
        );

    if (!forceRefresh && selectedCharacter == _character) {
        return;
    }

    _character = selectedCharacter;
    if (_character)
        _character->recalcCombatStats();
    buildMenu();
    if (_profileDialog) {
        _profileDialog->activate();
    }
    if (_horizontalMenu) {
        _horizontalMenu->setRedraw();
    }
}

void ViewCharacterView::onEnter(Goldbox::GameState state) {
    View::onEnter(state);
    // Setup moved to msgFocus() for view-load handling
}

bool ViewCharacterView::msgFocus(const FocusMessage &msg) {
    View::msgFocus(msg);

    // Setup when view gets focus (called by replaceView/addView)
    syncSelectedCharacter(true);
    setStage(VC_STATE_PROFILE);

    return true;
}

bool ViewCharacterView::msgUnfocus(const UnfocusMessage &msg) {
    clearSurface();
    return View::msgUnfocus(msg);
}

void ViewCharacterView::draw() {
	syncSelectedCharacter(false);
    if (!_character) {
		return;
	}

    debug(6, "ViewCharacterView::draw() - stage=%d", _stage);

    if (_stage == VC_STATE_ITEMS && _itemsMenu && !_itemsMenu->isActive()) {
        debug(6, "ViewCharacterView::draw() - ItemsMenu not active, switching to PROFILE");
        setStage(VC_STATE_PROFILE);
    }

    if (_stage == VC_STATE_SPELLS && _spellsMenu && !_spellsMenu->isActive()) {
        debug(6, "ViewCharacterView::draw() - SpellsMenu not active, switching to PROFILE");
        setStage(VC_STATE_PROFILE);
    }

    if (_stage == VC_STATE_ITEMS) {
        debug(6, "ViewCharacterView::draw() - drawing ItemsMenu");
        if (_itemsMenu) {
            _itemsMenu->draw();
        }
        return;
    }

    if (_stage == VC_STATE_SPELLS) {
        debug(6, "ViewCharacterView::draw() - drawing SpellsMenu");
        if (_spellsMenu) {
            _spellsMenu->draw();
        }
        return;
    }

    debug(6, "ViewCharacterView::draw() - drawing PROFILE stage");
    // Profile stage: draw both profile and menu.
    if (_profileDialog) {
        _profileDialog->draw();
    }
    // Only draw horizontal menu in PROFILE stage
    if (_horizontalMenu) {
        _horizontalMenu->draw();
    }
}

bool ViewCharacterView::msgKeypress(const KeypressMessage &msg) {
    if (_activeSubView && _activeSubView->send(msg)) {
        return true;
    }
    return View::msgKeypress(msg);
}

void ViewCharacterView::handleMenuResult(const MenuResultMessage &result) {
	short value = result._hasIntValue ? (short)result._intValue : 0;
    bool success = result._success;
    Common::KeyCode keyCode = result._keyCode;
    Common::String action;

    if (result._hasIntValue && value >= 0 && value < (short)_menuList.items.size()) {
        action = _menuList.items[value].text;
    }

    debug(6, "ViewCharacterView::handleMenuResult() stage=%d success=%d key=%d hasInt=%d int=%d action='%s'",
        (int)_stage, (int)success, (int)keyCode, (int)result._hasIntValue,
        (int)(result._hasIntValue ? result._intValue : -1), action.c_str());

    // Handle Exit from ItemsMenu locally (one level back to PROFILE)
    if (!success && _stage == VC_STATE_ITEMS &&
        (keyCode == Common::KEYCODE_ESCAPE || keyCode == Common::KEYCODE_e)) {
        debug(6, "ViewCharacterView::handleMenuResult() consume ITEMS exit locally");
        setStage(VC_STATE_PROFILE);
        return;
    }

    // Handle SpellsMenu results locally until spell execution is wired up
    if (_stage == VC_STATE_SPELLS) {
        if (!success &&
                (keyCode == Common::KEYCODE_ESCAPE ||
                 keyCode == Common::KEYCODE_e)) {
            debug(6, "ViewCharacterView::handleMenuResult() consume SPELLS exit locally");
            setStage(VC_STATE_PROFILE);
            return;
        }

        if (success && _spellsMenu) {
            debug(6, "ViewCharacterView::handleMenuResult() spell selected legacy=%d spell=%d name='%s'",
                _spellsMenu->getSelectedLegacyIndex(),
                (int)_spellsMenu->getSelectedSpell(),
                _spellsMenu->getSelectedSpellName().c_str());
            setStage(VC_STATE_PROFILE);
            return;
        }
    }

    // Forward cancellation from this view's own menu to parent
    if (!success) {
        if (_stage == VC_STATE_PROFILE &&
            (keyCode == Common::KEYCODE_ESCAPE || keyCode == Common::KEYCODE_e)) {
            debug(6, "ViewCharacterView::handleMenuResult() consume PROFILE exit locally");
            handleExit();
            return;
        }

        if (_parent) {
			g_events->postMenuResult(_parent->getName(), false,
				keyCode, value, Common::String(), true, false);
        }
        return;
    }

    if (!_character)
        return;

    if (action == VmInterface::getString("labels.items")) {
        handleViewItems();
        return;
    }
    if (action == VmInterface::getString("labels.spells")) {
        handleViewSpells();
        return;
    }
    if (action == VmInterface::getString("labels.trade")) {
        handleTradeValuables();
        return;
    }
    if (action == VmInterface::getString("labels.drop")) {
        handleDropValuables();
        return;
    }
    if (action == VmInterface::getString("labels.exit")) {
        handleExit();
        return;
    }

    switch (keyCode) {
    case Common::KEYCODE_i:
        handleViewItems();
        break;
    case Common::KEYCODE_s:
        handleViewSpells();
        break;
    case Common::KEYCODE_t:
        handleTradeValuables();
        break;
    case Common::KEYCODE_d:
        handleDropValuables();
        break;
/*     case Common::KEYCODE_r:
        handleRenameCharacter();
        break; */
    case Common::KEYCODE_ESCAPE:
    case Common::KEYCODE_e:
        handleExit();
        break;
    default:
        break;
    }
}

void ViewCharacterView::setStage(ViewCharacterState stage) {
    debug(6, "ViewCharacterView::setStage() - changing from %d to %d", _stage, stage);
    _stage = stage;

    switch (_stage) {
    case VC_STATE_PROFILE:
        debug(6, "ViewCharacterView::setStage() - setting PROFILE stage");
        buildMenu();
        if (_itemsMenu) {
            detachDialog(_itemsMenu);
        }
        if (_spellsMenu) {
            detachDialog(_spellsMenu);
        }
        if (_profileDialog)
            _profileDialog->activate();
        if (_profileDialog)
            _profileDialog->redraw();
        if (_horizontalMenu)
            _horizontalMenu->setRedraw();
        setActiveSubView(_horizontalMenu);
        redraw();
        break;
    case VC_STATE_ITEMS:
        debug(6, "ViewCharacterView::setStage() - setting ITEMS stage");
        if (_profileDialog)
            _profileDialog->deactivate();
        if (_spellsMenu) {
            detachDialog(_spellsMenu);
        }
        if (_itemsMenu) {
            attachDialog(_itemsMenu);
        }
        setActiveSubView(_itemsMenu);
        redraw();
        break;
    case VC_STATE_SPELLS:
        debug(6, "ViewCharacterView::setStage() - setting SPELLS stage");
        if (_profileDialog)
            _profileDialog->deactivate();
        if (_itemsMenu) {
            detachDialog(_itemsMenu);
        }
        if (_spellsMenu) {
            attachDialog(_spellsMenu);
        }
        setActiveSubView(_spellsMenu);
        redraw();
        break;
    }
}

void ViewCharacterView::setActiveSubView(Dialogs::Dialog *dlg) {
    switchActiveDialog(_activeSubView, dlg);
}

void ViewCharacterView::handleViewItems() {
    setStage(VC_STATE_ITEMS);
}

void ViewCharacterView::handleViewSpells() {
    if (_spellsMenu) {
        _spellsMenu->configure(Dialogs::SpellsMenu::SL_IN_MEMORY,
            Dialogs::SpellsMenu::SA_CAST);
    }
    setStage(VC_STATE_SPELLS);
}

void ViewCharacterView::handleTradeValuables() {
    // TODO: Implement DIALOG_TradeValuables equivalent
    // This should allow trading/managing valuables
}

void ViewCharacterView::handleDropValuables() {
    // TODO: Implement DIALOG_DropValuables equivalent
    // This should allow dropping valuables
    if (_profileDialog) {
        _profileDialog->redrawValuables();
    }
}

void ViewCharacterView::handleRenameCharacter() {
    // Prompt for new character name
    Common::String prompt = Common::String::format(VmInterface::getString("charview.newname").c_str(), _character->name.c_str());
    // TODO: Implement PromptLine_TextInput equivalent
    // Should update character name and redraw profile
    if (_profileDialog) {
        _profileDialog->redrawName();
    }
}

void ViewCharacterView::handleExit() {
    close();
}

} // namespace Views
} // namespace Classic
} // namespace Goldbox
