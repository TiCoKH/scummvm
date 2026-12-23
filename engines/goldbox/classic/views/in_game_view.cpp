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

#include "goldbox/classic/views/dialogs/in_game_main_screen_dialog.h"
#include "goldbox/classic/views/dialogs/dialog.h"
#include "goldbox/classic/views/dialogs/in_game_panel_dialog.h"
#include "goldbox/classic/views/dialogs/in_game_state_area_dialog.h"
#include "goldbox/classic/views/dialogs/party_list.h"
#include "goldbox/classic/views/dialogs/text_box_dialog.h"
#include "goldbox/classic/views/dialogs/in_game_menu_dialog.h"
#include "goldbox/classic/views/dialogs/camp_menu_dialog.h"
#include "goldbox/classic/views/dialogs/door_dialog.h"
#include "goldbox/classic/views/dialogs/horizontal_menu.h"
#include "goldbox/classic/views/dialogs/prompt_message.h"
#include "goldbox/classic/views/dialogs/shop_base_dialog.h"
#include "goldbox/classic/views/dialogs/spell_book_dialog.h"
#include "goldbox/classic/views/dialogs/store_dialog.h"
#include "goldbox/classic/views/dialogs/temple_dialog.h"
#include "goldbox/classic/views/dialogs/treasure_dialog.h"
#include "goldbox/classic/views/in_game_view.h"
#include "goldbox/classic/views/mouse_zones.h"
#include "goldbox/classic/classic_engine.h"
#include "goldbox/classic/spell_preparation.h"
#include "goldbox/data/adnd_character.h"
#include "goldbox/ecl/game_config.h"
#include "goldbox/game_profile.h"
#include "goldbox/data/damage_system.h"
#include "goldbox/combat/damage_utils.h"
#include "goldbox/data/rules/rules_types.h"
#include "goldbox/core/direction.h"
#include "goldbox/runtime/runtime_exchange.h"
#include "goldbox/core/coords.h"
#include "goldbox/vm_interface.h"

namespace Goldbox {
namespace Classic {
namespace Views {

// -----------------------------------------------------------------------

InGameView::InGameView() : View("InGame") {
	_mainScreenDialog =
		new Dialogs::InGameMainScreenDialog("InGameMainScreenDialog");
	attachDialog(_mainScreenDialog);

	_partyList = new Dialogs::PartyList("InGamePartyList");
	attachDialog(_partyList);

	_stateAreaDialog = new Dialogs::InGameStateAreaDialog("InGameStateArea");
	attachDialog(_stateAreaDialog);

	_shopPanelDialog = new Dialogs::InGamePanelDialog("InGameShopPanel", "Shop");
	_shopPanelDialog->setRuntimeMode(Dialogs::InGamePanelDialog::kRuntimeShop);
	_shopPanelDialog->deactivate();
	attachDialog(_shopPanelDialog);

	// CampMenuDialog handles camping picture + menu directly.
	_campingPanelDialog = nullptr;

	_afterCombatPanelDialog = new Dialogs::InGamePanelDialog("InGameAfterCombatPanel", "AfterFight");
	_afterCombatPanelDialog->setRuntimeMode(Dialogs::InGamePanelDialog::kRuntimeAfterCombat);
	_afterCombatPanelDialog->deactivate();
	attachDialog(_afterCombatPanelDialog);

	_textBoxDialog = new Dialogs::TextBoxDialog("InGameTextBox");
	attachDialog(_textBoxDialog);

	_inGameMenuDialog = new Dialogs::InGameMenuDialog("InGameMenu");
	_inGameMenuDialog->deactivate();

	_campMenuDialog = new Dialogs::CampMenuDialog("CampMenu");
	_campMenuDialog->deactivate();
	attachDialog(_campMenuDialog);

	_doorDialog = new Dialogs::DoorDialog("DoorDialog");
	_doorDialog->deactivate();
	attachDialog(_doorDialog);

	_shopDialog = g_engine->createServiceDialog(Dialogs::SHOP_STORE);
	_shopDialog->deactivate();
	attachDialog(_shopDialog);

	_templeDialog = g_engine->createServiceDialog(Dialogs::SHOP_TEMPLE);
	_templeDialog->deactivate();
	attachDialog(_templeDialog);

	_treasureDialog = g_engine->createServiceDialog(Dialogs::SHOP_TREASURE);
	_treasureDialog->deactivate();
	attachDialog(_treasureDialog);

	_vaultDialog = g_engine->createServiceDialog(Dialogs::SHOP_VAULT);
	if (_vaultDialog) {
		_vaultDialog->deactivate();
		attachDialog(_vaultDialog);
	}

	// Unique name: menu results are routed by name and the camp owns a
	// "SpellBook" of its own.
	_mapCastDialog = new Dialogs::SpellBookDialog("MapCast");
	_mapCastDialog->deactivate();
	attachDialog(_mapCastDialog);

	// Attached on demand: PromptMessage detaches itself on timeout.
	Dialogs::PromptMessageConfig notHereCfg;
	notHereCfg.message = VmInterface::getString("prompts.nothere");
	notHereCfg.textColor = 14;
	_notHerePrompt = new Dialogs::PromptMessage("InGameNotHere", notHereCfg);
	_notHerePrompt->deactivate();
}

InGameView::~InGameView() {
	if (_mainScreenDialog) {
		delete _mainScreenDialog;
		_mainScreenDialog = nullptr;
	}

	if (_afterCombatPanelDialog) {
		delete _afterCombatPanelDialog;
		_afterCombatPanelDialog = nullptr;
	}

	if (_shopPanelDialog) {
		delete _shopPanelDialog;
		_shopPanelDialog = nullptr;
	}

	if (_stateAreaDialog) {
		delete _stateAreaDialog;
		_stateAreaDialog = nullptr;
	}

	if (_partyList) {
		delete _partyList;
		_partyList = nullptr;
	}

	if (_textBoxDialog) {
		delete _textBoxDialog;
		_textBoxDialog = nullptr;
	}

	if (_inGameMenuDialog) {
		delete _inGameMenuDialog;
		_inGameMenuDialog = nullptr;
	}

	if (_campMenuDialog) {
		delete _campMenuDialog;
		_campMenuDialog = nullptr;
	}

	if (_doorDialog) {
		delete _doorDialog;
		_doorDialog = nullptr;
	}

	if (_shopDialog) {
		delete _shopDialog;
		_shopDialog = nullptr;
	}

	if (_templeDialog) {
		delete _templeDialog;
		_templeDialog = nullptr;
	}

	if (_treasureDialog) {
		delete _treasureDialog;
		_treasureDialog = nullptr;
	}

	if (_vaultDialog) {
		delete _vaultDialog;
		_vaultDialog = nullptr;
	}

	if (_notHerePrompt) {
		delete _notHerePrompt;
		_notHerePrompt = nullptr;
	}

	if (_mapCastDialog) {
		delete _mapCastDialog;
		_mapCastDialog = nullptr;
	}
}

// -----------------------------------------------------------------------
// Public interface

void InGameView::onEnter(GameState state) {
	applyScreenByState(state);
}

InGameView::InGameCommand InGameView::consumePendingCommand() {
	InGameCommand cmd = _pendingCommand;
	_pendingCommand = kCmdNone;
	return cmd;
}

void InGameView::applyScreenByState(GameState state) {
	_state = state;
	configureByState(state);
	syncMainScreenDialog();
	syncDialogs();
	if (_stateAreaDialog)
		_stateAreaDialog->setState(_state);

	// Enter/exit camp dialog based on state.
	if (state == GS_CAMPING) {
		enterCamp();
	} else if (_campMenuDialog && _campMenuDialog->isActive()) {
		_campMenuDialog->deactivate();
	}

	redraw();
}

void InGameView::onUpdate() {
	// Safety-net polling path: primary state routing is event-driven via
	// EclVmMessage(ST_GAME_STATE).
	const GameState runtimeState = VmInterface::getGameStatus();
	if (runtimeState != _state)
		applyScreenByState(runtimeState);
}

void InGameView::configureByState(GameState state) {
	// Original GAME_screenByState mappings (DOS + m68k variants):
	//  - SHOP         -> main windows with inner frame, portrait area, no state area
	//  - CAMPING      -> main windows with inner frame + show party + state area
	//  - DUNGEON_MAP  -> main windows with inner frame + MAP_3DColorUpdate +
	//                    show party + state area
	//  - WILDERNESS   -> main windows without inner frame + MAP_3DColorUpdate +
	//                    show party + state area
	//  - AFTER_COMBAT -> main windows with inner frame + show party
	// Dialog orchestration (legacy intent):
	//  - DIALOG_ShowParty in CAMPING/DUNGEON/WILDERNESS/AFTER_COMBAT
	//  - DIALOG_StateArea in CAMPING/DUNGEON/WILDERNESS
	_showPartyPanel = false;
	_showStateArea = false;

	switch (state) {
	case GS_SHOP:
		_showPartyPanel = true;
		break;
	case GS_CAMPING:
		_showPartyPanel = true;
		_showStateArea = true;
		break;
	case GS_DUNGEON_MAP:
		_showPartyPanel = true;
		_showStateArea = true;
		break;
	case GS_WILDERNESS_MAP:
		_showPartyPanel = true;
		_showStateArea = true;
		break;
	case GS_AFTER_COMBAT:
		_showPartyPanel = true;
		break;
	case GS_COMBAT:
		_showPartyPanel = true;
		break;
	default:
		break;
	}
}

void InGameView::syncMainScreenDialog() {
	if (!_mainScreenDialog)
		return;

	Dialogs::InGameMainScreenDialog::DrawMode mode =
		Dialogs::InGameMainScreenDialog::kModeNone;

	switch (_state) {
	case GS_SHOP:
		mode = Dialogs::InGameMainScreenDialog::kModeShop;
		break;
	case GS_CAMPING:
		mode = Dialogs::InGameMainScreenDialog::kModeCamping;
		break;
	case GS_DUNGEON_MAP:
		mode = Dialogs::InGameMainScreenDialog::kModeDungeon;
		break;
	case GS_WILDERNESS_MAP:
		mode = Dialogs::InGameMainScreenDialog::kModeWilderness;
		break;
	case GS_AFTER_COMBAT:
		mode = Dialogs::InGameMainScreenDialog::kModeAfterCombat;
		break;
	case GS_COMBAT:
		mode = Dialogs::InGameMainScreenDialog::kModeCombat;
		break;
	default:
		break;
	}

	// The loot menu runs in C_Ifc.LOOT: windows with the inner frame and the
	// PIC 1 picture, whatever map state the combat left.
	if (_activeShopDialog && _activeShopDialog == _treasureDialog)
		mode = Dialogs::InGameMainScreenDialog::kModeAfterCombat;

	_mainScreenDialog->setDrawMode(mode);
	if (!_mainScreenDialog->isActive())
		_mainScreenDialog->activate();
}

void InGameView::syncPartyDialog() {
	if (!_partyList)
		return;

	if (_showPartyPanel) {
		if (!_partyList->isActive())
			_partyList->activate();
	} else if (_partyList->isActive()) {
		_partyList->deactivate();
	}
}

void InGameView::syncLeftPanelDialog() {
	Dialogs::Dialog *nextDialog = nullptr;

	switch (_state) {
	case GS_SHOP:
		nextDialog = _shopPanelDialog;
		break;
	case GS_CAMPING:
		// CampMenuDialog handles the campfire picture directly.
		nextDialog = nullptr;
		break;
	case GS_AFTER_COMBAT:
		nextDialog = _afterCombatPanelDialog;
		break;
	default:
		break;
	}

	switchActiveDialog(_activeLeftPanelDialog, nextDialog);
}

void InGameView::syncStateAreaDialog() {
	Dialogs::Dialog *nextDialog = _showStateArea ? static_cast<Dialogs::Dialog *>(_stateAreaDialog) : nullptr;
	switchActiveDialog(_activeStateAreaDialog, nextDialog);
}

void InGameView::syncDialogs() {
	syncPartyDialog();
	syncLeftPanelDialog();
	syncStateAreaDialog();
}

bool InGameView::showsBigPicture() const {
	return _state == GS_DUNGEON_MAP
		&& !(_activeShopDialog && _activeShopDialog->isActive())
		&& g_engine && g_engine->getPictureDisplayCache().isBigPicture();
}

void InGameView::syncPanelVisibility() {
	const bool visible = !showsBigPicture();
	Dialogs::Dialog *const panels[] = { _partyList, _stateAreaDialog };
	for (Dialogs::Dialog *panel : panels) {
		if (!panel || !panel->isActive() || panel->isVisible() == visible)
			continue;
		if (visible)
			panel->show();
		else
			panel->hide();
		redraw();
	}
}

// -----------------------------------------------------------------------
// View lifecycle

bool InGameView::msgFocus(const FocusMessage &msg) {
	View::msgFocus(msg);
	if (!_wasMenuActiveBeforeUnfocus && _inGameMenuDialog
			&& _inGameMenuDialog->isActive())
		_inGameMenuDialog->deactivate();
	_wasMenuActiveBeforeUnfocus = false;
	applyScreenByState(_state);

	// Returning from a pushed child (ViewCharacter / nested
	// selection) is a REFOCUS, not a genuine entry. resumeChild() rebuilds the
	// menu and resumes the owning stage WITHOUT re-running the once-on-entry
	// reset, so pooled money survives a View round-trip.
	if (_activeShopDialog && !_activeShopDialog->isActive())
		_activeShopDialog->resumeChild();

	return true;
}

bool InGameView::msgUnfocus(const UnfocusMessage &msg) {
	_wasMenuActiveBeforeUnfocus = _inGameMenuDialog
			&& _inGameMenuDialog->isActive();
	if (_activeLeftPanelDialog)
		_activeLeftPanelDialog->deactivate();
	if (_activeStateAreaDialog)
		_activeStateAreaDialog->deactivate();
	if (_partyList && _partyList->isActive())
		_partyList->deactivate();
	if (_activeShopDialog && _activeShopDialog->isActive())
		_activeShopDialog->deactivate();
	return true;
}

// -----------------------------------------------------------------------
// Drawing

void InGameView::draw() {
	if (_mainScreenDialog)
		_mainScreenDialog->draw();

	// Camp dialog takes over left panel + menu when active.
	if (_campMenuDialog && _campMenuDialog->isActive()) {
		// Tick campfire animation from the view's draw cycle.
		if (g_engine) {
			::Goldbox::Gfx::PictureDisplayCache &cache =
				g_engine->getPictureDisplayCache();
			if (cache.tickAnimation())
				_mainScreenDialog->draw(); // Redraw viewport with new frame.
		}
		_campMenuDialog->draw();
		if (_campMenuDialog->coversScreen())
			return;

		if (_showPartyPanel && _partyList && _partyList->isActive())
			_partyList->draw();

		if (_showStateArea && _stateAreaDialog && _stateAreaDialog->isActive()) {
			_stateAreaDialog->setState(_state);
			_stateAreaDialog->draw();
		}
		return;
	}

	// Map cast menu: the spell list covers the play area, except while the
	// spell's messages show on the game screen.
	if (_mapCastDialog && _mapCastDialog->isActive()
			&& !_mapCastDialog->showsGameScreen()) {
		_mapCastDialog->draw();
		return;
	}

	// Shop/Temple/Treasure dialog active.
	if (_activeShopDialog && _activeShopDialog->isActive()) {
		if (_showPartyPanel && _partyList && _partyList->isActive())
			_partyList->draw();

		_activeShopDialog->draw();
		return;
	}

	if (_activeLeftPanelDialog && _activeLeftPanelDialog->isActive())
		_activeLeftPanelDialog->draw();

	if (_showPartyPanel && _partyList && _partyList->isActive())
		_partyList->draw();

	if (_showStateArea && _stateAreaDialog && _stateAreaDialog->isActive()) {
		_stateAreaDialog->setState(_state);
		_stateAreaDialog->draw();
	}

	if (_textBoxDialog && _textBoxDialog->isActive())
		_textBoxDialog->draw();

	if (_inGameMenuDialog && _inGameMenuDialog->isActive())
		_inGameMenuDialog->draw();

	if (_doorDialog && _doorDialog->isActive())
		_doorDialog->draw();
}

void InGameView::drawNoncombatInterface() {
	// The panels are hidden while another view has focus; draw them once
	// without changing their state.
	auto drawPanel = [](Dialogs::Dialog *dlg) {
		if (!dlg)
			return;
		const bool wasVisible = dlg->isVisible();
		dlg->show();
		dlg->redraw();
		dlg->draw();
		if (!wasVisible)
			dlg->hide();
	};

	drawPanel(_mainScreenDialog);
	drawPanel(_activeLeftPanelDialog);
	if (_showStateArea && _stateAreaDialog && !showsBigPicture()) {
		_stateAreaDialog->setState(_state);
		drawPanel(_stateAreaDialog);
	}
}

// -----------------------------------------------------------------------
// Input

bool InGameView::msgKeypress(const KeypressMessage &msg) {
	// PrintAndPause blocks input until the message is cleared.
	if (_notHerePrompt && _notHerePrompt->isActive())
		return true;

	// The cast menu owns the keyboard until it closes.
	if (_mapCastDialog && _mapCastDialog->isActive()) {
		_mapCastDialog->msgKeypress(msg);
		finishMapCast();
		redraw();
		return true;
	}

	// The camp and its dialogs get the key first; one they leave
	// unhandled bubbles up to the party list.
	if (_campMenuDialog && _campMenuDialog->isActive()) {
		if (!_campMenuDialog->msgKeypress(msg) && _showPartyPanel
				&& _partyList && _partyList->isActive())
			_partyList->msgKeypress(msg);
		redraw();
		return true;
	}

	// Shop/Temple/Treasure dialog: shop gets first pass at keys.
	// Unhandled keys (e.g. HOME/END at base menu) fall through to party list.
	if (_activeShopDialog && _activeShopDialog->isActive()) {
		if (_activeShopDialog->msgKeypress(msg)) {
			redraw();
			return true;
		}
		if (_showPartyPanel && _partyList && _partyList->isActive()) {
			if (_partyList->msgKeypress(msg)) {
				redraw();
				return true;
			}
		}
		return true;
	}

	// Text box gets priority when waiting for key (overflow prompt).
	if (_textBoxDialog && _textBoxDialog->isActive()
			&& _textBoxDialog->msgKeypress(msg)) {
		redraw();
		return true;
	}

	// Legacy DIALOG_ShowParty navigation stays active in states that show it.
	if (_showPartyPanel && _partyList && _partyList->isActive()) {
		if (_partyList->msgKeypress(msg)) {
			redraw();
			return true;
		}
	}

	if (_activeLeftPanelDialog && _activeLeftPanelDialog->send(msg))
		return true;

	if (_activeStateAreaDialog && _activeStateAreaDialog->send(msg))
		return true;

	// Propagate to children first (ECL async menus during ONINIT).
	for (Common::Array<UIElement *>::iterator it = _children.begin();
			it != _children.end(); ++it) {
		if ((*it)->send(msg))
			return true;
	}

	// In-game menu: explicitly forward keypresses when active.
	// Not in the child tree — only active after ONINIT completes.
	if (_doorDialog && _doorDialog->isActive()) {
		if (_doorDialog->send(msg)) {
			redraw();
			return true;
		}
	}

	if (_inGameMenuDialog && _inGameMenuDialog->isActive()) {
		if (_inGameMenuDialog->send(msg)) {
			redraw();
			return true;
		}
	}

	// Fallback: map keys only when no in-game menu and not suspended.
	// MapMainMenu runs only on the 3D and wilderness maps.
	if ((_state == GS_DUNGEON_MAP || _state == GS_WILDERNESS_MAP)
			&& !VmInterface::isRuntimeSuspended()
			&& !(_inGameMenuDialog && _inGameMenuDialog->isActive()))
		if (handleDungeonKeypress(msg))
			return true;

	return false;
}

bool InGameView::msgMouseUp(const MouseUpMessage &msg) {
	if (msg._button != MouseMessage::MB_LEFT)
		return false;
	if (_showPartyPanel && _partyList && Dialogs::PartyList::clickAllowed()
			&& _partyList->selectAt(msg._pos)) {
		redraw();
		return true;
	}
	if (!mapMenuOwnsMouse())
		return false;

	// The keys MapMainMenu reads for the numpad directions.
	Common::KeyCode key;
	switch (MouseZones::viewZone(MouseZones::cellAt(msg._pos))) {
	case '8':
		key = Common::KEYCODE_UP;
		break;
	case '2':
		key = Common::KEYCODE_DOWN;
		break;
	case '4':
		key = Common::KEYCODE_LEFT;
		break;
	case '6':
		key = Common::KEYCODE_RIGHT;
		break;
	default:
		return false;
	}
	g_events->queueKey(Common::KeyState(key));
	return true;
}

bool InGameView::msgMouseMove(const MouseMoveMessage &msg) {
	if (!mapMenuOwnsMouse())
		return false;
	const Common::Point cell = MouseZones::cellAt(msg._pos);
	g_events->setCursor(_state == GS_DUNGEON_MAP ? MouseZones::pointer3D(cell)
		: MouseZones::pointerWilderness(cell));
	return true;
}

bool InGameView::mapMenuOwnsMouse() const {
	return (_state == GS_DUNGEON_MAP || _state == GS_WILDERNESS_MAP)
		&& _inGameMenuDialog && _inGameMenuDialog->menu()
		&& g_events->mouseOwner() == _inGameMenuDialog->menu();
}

bool InGameView::handleDungeonKeypress(const KeypressMessage &msg) {
	char key;
	switch (msg.keycode) {
	case Common::KEYCODE_UP:
		key = '8';
		break;
	case Common::KEYCODE_DOWN:
		key = '2';
		break;
	case Common::KEYCODE_LEFT:
		key = '4';
		break;
	case Common::KEYCODE_RIGHT:
		key = '6';
		break;
	case Common::KEYCODE_a:
		key = 'A';
		break;
	case Common::KEYCODE_c:
		key = 'C';
		break;
	case Common::KEYCODE_e:
		key = 'E';
		break;
	case Common::KEYCODE_l:
		key = 'L';
		break;
	case Common::KEYCODE_s:
		key = 'S';
		break;
	case Common::KEYCODE_v:
		key = 'V';
		break;
	default:
		return false;
	}

	return handleInGameMenuKey(key);
}

void InGameView::applyDamageMessage(Goldbox::Data::PlayerCharacter *ch,
		uint8 baseDamage, Goldbox::Data::DamageModifier modifier,
		bool applyModifier) {
	if (!ch)
		return;

	Goldbox::Data::DamageSystem damageSystem(nullptr);
	const Goldbox::Data::DamageResult r = damageSystem.applyLegacy(*ch,
		baseDamage, modifier, applyModifier);

	if (r.applied <= 0)
		return;

	if (_textBoxDialog) {
		if (!_textBoxDialog->isActive())
			_textBoxDialog->activate();
		_textBoxDialog->setText(r.message, true);
	}

	if (r.interruptedSpell)
		printToTextBox(r.spellLostMessage, false);

	if (r.wentDown)
		printToTextBox(r.downMessage, false);
}

void InGameView::printToTextBox(const Common::String &text, bool clearBox) {
	if (_textBoxDialog) {
		if (!_textBoxDialog->isActive())
			_textBoxDialog->activate();
		_textBoxDialog->setText(text, clearBox);
	}
}

void InGameView::clearTextBox() {
	if (_textBoxDialog) {
		if (!_textBoxDialog->isActive())
			_textBoxDialog->activate();
		_textBoxDialog->clearText();
	}
}

bool InGameView::isTextBoxBusy() const {
	return _textBoxDialog && _textBoxDialog->isBusy();
}

void InGameView::handleMenuResult(const MenuResultMessage &result) {
	if (result._hasStringValue &&
			result._stringValue == "EffectStatusChanged") {
		onUpdate();
		redraw();
		return;
	}

	// Door dialog result.
	if (result._hasStringValue &&
			result._stringValue == "DoorResult") {
		if (result._hasIntValue &&
				result._intValue == Dialogs::DoorDialog::kDoorOpened) {
			// Door opened: the engine commits the step (and its sounds).
			queueCommand(kCmdMove);
		} else {
			// Door blocked — play blocked sound.
			if (g_engine)
				g_engine->playSfx(kSfxImpact);
		}
		redraw();
		return;
	}

	// Camp exit result. CampMenuDialog deactivates before this queued result
	// arrives, so match on the state; camp keys never reach the map menu.
	if (_state == GS_CAMPING) {
		if (result._success && result._keyCode == Common::KEYCODE_e)
			exitCamp(result._hasIntValue && result._intValue != 0);
		return;
	}

	// Shop/Temple/Treasure exit result from ShopBaseDialog.
	if (result._success && result._keyCode == Common::KEYCODE_e
			&& _activeShopDialog) {
		exitShop();
		return;
	}

	// Shop dialog View action.
	if (result._success && result._keyCode == Common::KEYCODE_v
			&& _activeShopDialog) {
		addView("ViewCharacter");
		return;
	}

	if (!result._success)
		return;

	Common::KeyCode key = result._keyCode;

	// Navigation keys.
	switch (key) {
	case Common::KEYCODE_UP:
	case Common::KEYCODE_KP8:
		handleInGameMenuKey('8');
		return;
	case Common::KEYCODE_DOWN:
	case Common::KEYCODE_KP2:
		handleInGameMenuKey('2');
		return;
	case Common::KEYCODE_LEFT:
	case Common::KEYCODE_KP4:
		handleInGameMenuKey('4');
		return;
	case Common::KEYCODE_RIGHT:
	case Common::KEYCODE_KP6:
		handleInGameMenuKey('6');
		return;
	default:
		break;
	}

	// Shortcut letter keys.
	char ascii = static_cast<char>(key);
	if (ascii >= 'a' && ascii <= 'z')
		ascii = ascii - 32;
	if (ascii >= 'A' && ascii <= 'Z')
		handleInGameMenuKey(ascii);
}

bool InGameView::handleInGameMenuKey(char key) {
	// MapMainMenu only exists on the 3D and wilderness maps.
	if (_state != GS_DUNGEON_MAP && _state != GS_WILDERNESS_MAP)
		return false;

	const bool wilderness = (_state == GS_WILDERNESS_MAP);

	switch (key) {
	case '8':
	case '2':
	case '4':
	case '6':
		if (wilderness) {
			travelWilderness(key);
		} else if (key == '8') {
			// MoveForward: ONMOVE runs even when facing a wall.
			endMapMenu(kCmdMove);
		} else if (key == '2') {
			// Turning around makes no sound.
			_mapDir = (_mapDir + 4) % 8;
			syncDirectionAndRedraw();
		} else {
			_mapDir = (_mapDir + (key == '4' ? 6 : 2)) % 8;
			playTurnSound();
			syncDirectionAndRedraw();
		}
		break;
	case 'A':
		// The wilderness menu has no Area entry.
		if (wilderness)
			return false;
		toggleAreaMap();
		break;
	case 'C':
		castFromMap();
		break;
	case 'E':
		endMapMenu(kCmdEncamp);
		break;
	case 'S':
		// Search toggle stays inside the menu loop.
		_searchMode = !_searchMode;
		queueCommand(kCmdSearch);
		break;
	case 'L':
		endMapMenu(kCmdLook);
		break;
	case 'V':
		addView("ViewCharacter");
		return true;
	default:
		return false;
	}

	redraw();
	return true;
}

void InGameView::travelWilderness(char key) {
	switch (key) {
	case '2':
		_mapDir = DIR_S;
		break;
	case '4':
		_mapDir = DIR_W;
		break;
	case '6':
		_mapDir = DIR_E;
		break;
	default:
		_mapDir = DIR_N;
		break;
	}

	syncDirectionAndRedraw();
	endMapMenu(kCmdWildernessMove);
}

void InGameView::toggleAreaMap() {
	if (!g_engine->areaMapAvailable()) {
		if (_notHerePrompt && !_notHerePrompt->isActive()) {
			attachDialog(_notHerePrompt);
			_notHerePrompt->activate();
		}
		return;
	}

	_areaMapMode = !_areaMapMode;
}

void InGameView::endMapMenu(InGameCommand cmd) {
	// MapMainMenu clears a leftover script message when the loop ends.
	if (_scriptMessageShown && !isTextBoxBusy()) {
		clearTextBox();
		_scriptMessageShown = false;
	}

	queueCommand(cmd);
}

void InGameView::castFromMap() {
	if (!g_engine)
		return;

	Goldbox::Data::ADnDCharacter *sel = static_cast<Goldbox::Data::ADnDCharacter *>(
		g_engine->getSelectedCharacter());

	bool antimagic = false;
	const ECL::AddressSpace *mem = g_engine->getEclMemory();
	if (mem) {
		antimagic = mem->read8(g_engine->profile().gameConfig().getVmLayout()
			.field(kVmFieldNoMagicFlag).vmAddr) != 0;
	}

	const char *refusal = nullptr;
	switch (SpellPreparation(sel).checkNoncombatCast(
			_state != GS_WILDERNESS_MAP, antimagic)) {
	case SpellPreparation::NCC_NOT_OKAY:
		return;
	case SpellPreparation::NCC_ANTIMAGIC_AREA:
		refusal = "spellbook.casthere";
		break;
	case SpellPreparation::NCC_NO_CONDITION:
		refusal = "spellbook.nocast";
		break;
	case SpellPreparation::NCC_NOTHING_MEMORIZED:
		refusal = "spellbook.nomemorized";
		break;
	case SpellPreparation::NCC_ALLOWED:
	default:
		break;
	}

	if (refusal) {
		showTimedNameMessage(sel, VmInterface::getString(refusal));
		return;
	}

	// The cast menu replaces the map menu; the map state is unchanged.
	if (!_mapCastDialog)
		return;
	if (_inGameMenuDialog && _inGameMenuDialog->isActive())
		_inGameMenuDialog->deactivate();
	_mapCastDialog->beginCastOnly();
	_inMapCast = true;
	redraw();
}

void InGameView::finishMapCast() {
	if (!_inMapCast || !_mapCastDialog || _mapCastDialog->isActive())
		return;

	_inMapCast = false;
	// DisplayNoncombatInterface after the cast menu.
	setInGameMenuVisible(true);
	redraw();

	if (_mapCastDialog->castListEmptied() && g_engine)
		showTimedNameMessage(g_engine->getSelectedCharacter(),
			VmInterface::getString("spellbook.nomemorized"));
}

void InGameView::showTimedNameMessage(Goldbox::Data::PlayerCharacter *ch,
		const Common::String &text) {
	if (!_textBoxDialog)
		return;
	if (!_textBoxDialog->isActive())
		_textBoxDialog->activate();
	_textBoxDialog->clearText();
	_textBoxDialog->showMessage(ch, text, 18, true);
	_localTextBoxMessage = true;
}

void InGameView::syncDirectionAndRedraw() {
	if (!g_engine)
		return;

	VmInterface::syncViewDirection(static_cast<uint8>((_mapDir / 2) & 0x03));
}

void InGameView::playTurnSound() {
	if (g_engine && _state != GS_WILDERNESS_MAP)
		g_engine->playSfx(kSfxStep);
}

bool InGameView::isInGameMenuVisible() const {
	return _inGameMenuDialog && _inGameMenuDialog->isActive();
}

void InGameView::setInGameMenuVisible(bool visible) {
	if (!_inGameMenuDialog)
		return;
	if (visible) {
		Dialogs::InGameMenuDialog::MapMode menuMode;
		if (_state == GS_CAMPING)
			menuMode = Dialogs::InGameMenuDialog::kModeCamping;
		else if (_state == GS_WILDERNESS_MAP)
			menuMode = Dialogs::InGameMenuDialog::kModeWilderness;
		else
			menuMode = Dialogs::InGameMenuDialog::kModeDungeon;
		_inGameMenuDialog->setMode(menuMode);
		if (!_inGameMenuDialog->isActive()) {
			_inGameMenuDialog->activate();
			redraw();
		}
	} else {
		if (_inGameMenuDialog->isActive()) {
			_inGameMenuDialog->deactivate();
			redraw();
		}
	}
}

bool InGameView::tick() {
	// Detect textbox busy->idle transition and signal RuntimeExchange.
	const bool busy = _textBoxDialog && _textBoxDialog->isBusy();
	if (_textBoxWasBusy && !busy && !_localTextBoxMessage) {
		RuntimeExchange *exchange = g_engine
			? g_engine->getRuntimeExchange() : nullptr;
		if (exchange)
			exchange->signalAsync(RuntimeExchange::kAsyncTextBoxDone);
	}
	if (!busy)
		_localTextBoxMessage = false;
	_textBoxWasBusy = busy;

	if (!_textBoxWaiter.empty() && !busy
			&& !(_textBoxDialog && _textBoxDialog->isPausing())) {
		g_events->postMenuResult(_textBoxWaiter, true, Common::KEYCODE_INVALID,
			0, Common::String(textBoxDoneEvent()), false, true);
		_textBoxWaiter.clear();
	}

	finishMapCast();
	syncPanelVisibility();

	// Keep view dirty while camp animation is active.
	if (_campMenuDialog && _campMenuDialog->isActive() && g_engine
			&& g_engine->getPictureDisplayCache().isAnimated())
		redraw();

	if (_activeShopDialog && _activeShopDialog->animatesPicture()
			&& g_engine
			&& g_engine->getPictureDisplayCache().tickAnimation())
		redraw();

	return UIElement::tick();
}

void InGameView::handleEclVmMessage(const EclVmMessage &msg) {
	if (!g_engine)
		return;

	if (msg._kind == EclVmMessage::MK_STATE) {
		switch (msg._tag) {
		case EclVmMessage::ST_GAME_STATE:
			applyScreenByState(static_cast<GameState>(msg.asUint8()));
			return;
		case EclVmMessage::ST_POSITION_DIRTY: {
			RuntimeMapSnapshot snapshot;
			if (VmInterface::captureRuntimeMapSnapshot(snapshot) && snapshot.valid) {
				setMapPosition(snapshot.dungeonPos.x, snapshot.dungeonPos.y,
					static_cast<uint8>((snapshot.dungeonDir & 0x03) * 2));
				_searchMode = snapshot.searchActive;
				if (!g_engine->areaMapAvailable())
					_areaMapMode = false;
				if (snapshot.gameState != _state)
					applyScreenByState(snapshot.gameState);
				else
					redraw();
			}
			return;
		}
		case EclVmMessage::ST_SCREEN_REFRESH:
		case EclVmMessage::ST_SKYBOX_DIRTY:
		case EclVmMessage::ST_CHARACTER_DIRTY:
		case EclVmMessage::ST_STATUS_DIRTY:
			redraw();
			return;
		case EclVmMessage::ST_INGAME_MENU_VISIBLE:
			setInGameMenuVisible(msg.asUint8() != 0);
			return;
		case EclVmMessage::ST_ENTER_SHOP:
			enterShop(msg.asUint8());
			return;
		default:
			break;
		}
	}

	if (msg._kind == EclVmMessage::MK_SYSCALL) {
		switch (msg._tag) {
		case EclVmMessage::SC_MAP_DATA_READY:
			redraw();
			return;
		case EclVmMessage::SC_PRINT_ASYNC:
			if (_textBoxDialog) {
				if (!_textBoxDialog->isActive())
					_textBoxDialog->activate();
				_textBoxDialog->setText(msg._stringPayload,
					msg._result != 0);
				_textBoxWasBusy = true;
				_localTextBoxMessage = false;
				_scriptMessageShown = true;
			}
			redraw();
			return;
		case EclVmMessage::SC_CLEAR_TEXTBOX:
			if (_textBoxDialog) {
				if (!_textBoxDialog->isActive())
					_textBoxDialog->activate();
				_textBoxDialog->clearText();
			}
			_scriptMessageShown = false;
			redraw();
			return;
		case EclVmMessage::SC_PRINT:
		case EclVmMessage::SC_DISPLAY_PICTURE:
		case EclVmMessage::SC_LOAD_GEO:
		case EclVmMessage::SC_LOAD_WALLSET:
		case EclVmMessage::SC_LOAD_ICON:
		case EclVmMessage::SC_SPRITE_OFF:
			redraw();
			return;
		case EclVmMessage::SC_START_COMBAT:
		case EclVmMessage::SC_EXECUTE_PROGRAM:
			onUpdate();
			redraw();
			return;
		default:
			break;
		}
	}

	if (msg._kind == EclVmMessage::MK_OPCODE &&
			msg._phase == EclVmMessage::OP_EXIT) {
		switch (msg._opcode) {
		case 0x0E:
		case 0x11:
		case 0x12:
		case 0x21:
		case 0x31:
		case 0x37:
		case 0x3D:
			redraw();
			return;
		case 0x24:
		case 0x38:
			onUpdate();
			redraw();
			return;
		default:
			break;
		}
	}

	if (msg._kind == EclVmMessage::MK_MEMORY_WRITE) {
		const Goldbox::VmGlobalLayout &globalLayout =
			g_engine->profile().gameConfig().getVmGlobalLayout();
		const uint16 xAddr = globalLayout.field(kVmGlobalFieldDungeonX).vmAddr;
		const uint16 yAddr = globalLayout.field(kVmGlobalFieldDungeonY).vmAddr;
		const uint16 dirAddr =
			globalLayout.field(kVmGlobalFieldDungeonDir).vmAddr;
		const uint16 searchAddr =
			globalLayout.field(kVmGlobalFieldSearchFlags).vmAddr;

		if (msg._address == xAddr) {
			_mapX = msg.asUint8();
			redraw();
			return;
		}

		if (msg._address == yAddr) {
			_mapY = msg.asUint8();
			redraw();
			return;
		}

		if (msg._address == dirAddr) {
			_mapDir = static_cast<uint8>((msg.asUint8() & 0x03) * 2);
			redraw();
			return;
		}

		if (msg._address == searchAddr) {
			_searchMode = ((msg.asUint8() & 1) != 0);
			redraw();
			return;
		}
	}
}

void InGameView::openDoor() {
	RuntimeGeoBlock &rtGeo = VmInterface::getRuntimeGeo();
	if (!rtGeo.isLoaded())
		return;

	const Direction wireDir = static_cast<Direction>(_mapDir & 0x06);
	uint8 doorFlag = rtGeo.getWallFlag(
		MapPos(static_cast<int8>(_mapX), static_cast<int8>(_mapY)), wireDir);

	if (doorFlag < 2)
		return; // No locked door (0=wall, 1=open).

	// Hide in-game menu while door dialog is active.
	if (_inGameMenuDialog && _inGameMenuDialog->isActive())
		_inGameMenuDialog->deactivate();

	if (_doorDialog)
		_doorDialog->openDoor(doorFlag);
}

void InGameView::enterCamp() {
	// Hide normal in-game menu.
	if (_inGameMenuDialog && _inGameMenuDialog->isActive())
		_inGameMenuDialog->deactivate();

	// Activate camp dialog — it owns picture + menu + key handling.
	if (_campMenuDialog) {
		if (!_campMenuDialog->isActive())
			_campMenuDialog->activate();
		else
			_campMenuDialog->resumeAfterView();
	}

	redraw();
}

void InGameView::exitCamp(bool wasInterrupted) {
	if (_campMenuDialog && _campMenuDialog->isActive())
		_campMenuDialog->deactivate();

	// The engine restores the caller's map state and runs ONRESTINTR.
	_campInterrupted = wasInterrupted;
	queueCommand(kCmdLeaveCamp);
}

void InGameView::enterShop(uint8 shopType) {
	// Hide normal in-game menu.
	if (_inGameMenuDialog && _inGameMenuDialog->isActive())
		_inGameMenuDialog->deactivate();

	// Deactivate any previously active shop dialog.
	if (_activeShopDialog && _activeShopDialog->isActive())
		_activeShopDialog->deactivate();

	// Clear text box area (ECL prompt leftover from Y/N question).
	if (_textBoxDialog && _textBoxDialog->isActive()) {
		_textBoxDialog->clearText();
		_textBoxDialog->deactivate();
	}

	// Shop/temple/treasure show party panel but hide state area.
	_showPartyPanel = true;
	_showStateArea = false;
	syncDialogs();

	switch (shopType) {
	case Dialogs::SHOP_STORE:
		_activeShopDialog = _shopDialog;
		break;
	case Dialogs::SHOP_TEMPLE:
		_activeShopDialog = _templeDialog;
		break;
	case Dialogs::SHOP_TREASURE:
		_activeShopDialog = _treasureDialog;
		break;
	case Dialogs::SHOP_VAULT:
		_activeShopDialog = _vaultDialog;
		break;
	default:
		_activeShopDialog = _shopDialog;
		break;
	}
	syncMainScreenDialog();

	// This is a GENUINE session entry. beginSession() captures the
	// caller LocationContext + selected character, sets the service interface
	// mode and performs the once-on-entry pool reset EXACTLY ONCE. A refocus
	// (msgFocus) calls resumeChild() instead so the reset never re-runs.
	if (_activeShopDialog) {
		LocationContext caller;
		if (g_engine)
			caller = g_engine->getLocationContext();

		// Stable selected-character id: 1-based party position of the current
		// selection (0 when none), used for the session's saved-character id.
		uint16 selectedCharId = 0;
		if (g_engine) {
			Goldbox::Data::PlayerCharacter *sel =
				g_engine->getSelectedCharacter();
			Common::List<Goldbox::Data::PlayerCharacter *> &party =
				g_engine->getParty();
			uint16 pos = 1;
			for (Common::List<Goldbox::Data::PlayerCharacter *>::iterator it =
					party.begin(); it != party.end(); ++it, ++pos) {
				if (*it == sel) {
					selectedCharId = pos;
					break;
				}
			}
		}

		_activeShopDialog->beginSession(caller, selectedCharId);
	}

	redraw();
}

void InGameView::exitShop() {
	// EndSession() resets every child/transaction stage and marks
	// the host request completed exactly once. The kAsyncShopDone signal and
	// the caller-location restore below run here (once per exit).
	if (_activeShopDialog)
		_activeShopDialog->endSession();
	_activeShopDialog = nullptr;
	syncMainScreenDialog();

	// Signal the engine host that the shop interaction is complete.
	RuntimeExchange *exchange = g_engine
		? g_engine->getRuntimeExchange() : nullptr;
	if (exchange)
		exchange->signalAsync(RuntimeExchange::kAsyncShopDone);

	// A shop/temple EXIT returns to the CALLER's location, not
	// unconditionally GS_DUNGEON_MAP. The service sub-loop did not change the
	// location context, so the map state follows the location kind.
	if (g_engine) {
		g_engine->setGameState(
			ClassicEngine::mapStateForLocation(g_engine->getLocationContext()));
		if (g_events) {
			g_events->postEclStateMessage(EclVmMessage::ST_INGAME_MENU_VISIBLE,
				1, EclVmMessage::VT_UINT8);
		}
	}
}

bool InGameView::isShopActive() const {
	return _activeShopDialog && _activeShopDialog->isActive();
}

} // namespace Views
} // namespace Classic
} // namespace Goldbox
