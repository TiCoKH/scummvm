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

#include "goldbox/classic/views/dialogs/items_menu.h"
#include "common/system.h"
#include "goldbox/events.h"
#include "goldbox/data/items/character_item.h"
#include "goldbox/data/items/character_inventory.h"
#include "goldbox/data/player_character.h"
#include "goldbox/data/rules/rules_types.h"
#include "goldbox/data/adnd_character.h"
#include "goldbox/classic/views/dialogs/horizontal_yesno.h"
#include "goldbox/classic/views/dialogs/party_selector.h"
#include "goldbox/classic/views/dialogs/spell_target_picker.h"
#include "goldbox/classic/noncombat_spell_cast.h"
#include "goldbox/classic/ecl/classic_engine_host.h"
#include "goldbox/classic/views/dialogs/vertical_menu.h"
#include "goldbox/classic/views/in_game_view.h"
#include "goldbox/classic/classic_engine.h"
#include "goldbox/classic/views/dialogs/prompt_message.h"
#include "goldbox/runtime/treasure_pool.h"
#include "goldbox/vm_interface.h"
#include "goldbox/spells/spell_casting.h"
#include "goldbox/combat/combat_context.h"
#include "goldbox/combat/combat_params.h"
#include "goldbox/combat/combat_turn.h"
#include "goldbox/ecl/ecl_memory.h"
#include "goldbox/ecl/opcode_handlers.h"
#include "goldbox/core/vm_layout.h"

namespace Goldbox {
namespace Classic {
namespace Views {
namespace Dialogs {

using Common::String;
using Common::KeyCode;

ItemsMenu::ItemsMenu(const String &name)
	: Dialog(name),
	  _character(nullptr),
	  _resultFlag(nullptr),
	  _verticalMenu(nullptr),
	  _partySelector(nullptr),
	  _pendingTradeItem(nullptr) {

	_menuConfig.promptTxt = "";
	_menuConfig.promptOptions = &_horizontalMenuLabels;
	_menuConfig.menuItemList = &_itemsMenuList;
	_menuConfig.headColor = 0;
	_menuConfig.textColor = 10;
	_menuConfig.selectColor = 15;
	_menuConfig.xStart = 1;
	_menuConfig.yStart = 5;
	_menuConfig.xEnd = 38;
	_menuConfig.yEnd = 20;
	_menuConfig.title = "";
	_menuConfig.addExit = false;

	_verticalMenu = new VerticalMenu("ItemsVerticalMenu", _menuConfig);
	subView(_verticalMenu);
	_verticalMenu->deactivate();

	_targetPicker = new SpellTargetPicker("ItemsSpellTarget");
	subView(_targetPicker);
	_targetPicker->deactivate();
}

ItemsMenu::~ItemsMenu() {
	if (_verticalMenu) {
		_verticalMenu->setParent(nullptr);
		delete _verticalMenu;
		_verticalMenu = nullptr;
	}
	if (_removeConfirm) {
		_removeConfirm->setParent(nullptr);
		delete _removeConfirm;
		_removeConfirm = nullptr;
	}
	if (_activePrompt) {
		_activePrompt->setParent(nullptr);
		delete _activePrompt;
		_activePrompt = nullptr;
	}
	if (_partySelector) {
		_partySelector->setParent(nullptr);
		delete _partySelector;
		_partySelector = nullptr;
	}
	if (_scrollSpellMenu) {
		_scrollSpellMenu->setParent(nullptr);
		delete _scrollSpellMenu;
		_scrollSpellMenu = nullptr;
	}
}

void ItemsMenu::activate() {
	debug(7, "ItemsMenu::activate() called");
	Dialog::activate();

	// Default outcome until a command maps it. A plain
	// activate()/exit with no action is a cancel.
	_actionResult = IAR_CANCELLED;

	_character = static_cast<Goldbox::Data::ADnDCharacter *>(
		VmInterface::getSelectedCharacter()
	);

	if (_character)
		_character->recalcCombatStats();

	buildActionMenu();
	buildItemList();
	buildItemsListMenu();

	if (_verticalMenu) {
		// Regenerate horizontal menu items from updated action labels
		_verticalMenu->setPromptOptions(&_horizontalMenuLabels);

		_verticalMenu->rebuild(&_itemsMenuList, "");
		_verticalMenu->activate();
	}

	// Reset to main stage
	setStage(STAGE_ITEM_SELECTION);

	// Exit immediately if character has no items (mirrors original early return)
	if (!_character || !_character->hasItems()) {
		handleExit();
	}
}

void ItemsMenu::deactivate() {
	debug(7, "ItemsMenu::deactivate() called");
	Dialog::deactivate();

	// Deactivate main vertical menu
	if (_verticalMenu) {
		_verticalMenu->deactivate();
	}

	// Return to main stage (cleans up subdialogs)
	setStage(STAGE_ITEM_SELECTION);

	// Clear pending items and result flag
	_pendingRemoveItem = nullptr;
	_pendingTradeItem = nullptr;
	_pendingUseItem = nullptr;
	_pendingSellItem = nullptr;
	_pendingSellValue = 0;
	_pendingIdentifyItem = nullptr;
	_resultFlag = nullptr;

	if (_scrollSpellMenu) {
		detachDialog(_scrollSpellMenu);
		delete _scrollSpellMenu;
		_scrollSpellMenu = nullptr;
	}
}

void ItemsMenu::draw() {

	if (!isActive()) {
		debug(7, "ItemsMenu::draw() - NOT ACTIVE, skipping draw");
		return;
	}

	if (!_character) {
		debug(7, "ItemsMenu::draw() - no character set");
		return;
	}

	// ItemTradeMenu: DisplayNoncombatInterface, then SelectChar on the
	// party list of the game screen.
	if (_stage == STAGE_SELECT_TRADE_TARGET && _partySelector) {
		InGameView *inGame = ::Goldbox::Classic::g_engine && !isCharacterInCombat()
			? dynamic_cast<InGameView *>(
				::Goldbox::Classic::g_engine->findView("InGame"))
			: nullptr;
		if (inGame)
			inGame->drawNoncombatInterface();
		_partySelector->draw();
		return;
	}

	Surface s = getSurface();

	drawWindow(1, 1, 38, 22);
	s.writeStringC(1, 1, 11, _character->name);
	s.writeString("'s");
	s.writeStringC(1 + _character->name.size() + 3, 1, 10, VmInterface::getString("items.title"));

	// Draw column headers at row 5 (one row above menu which starts at yStart=6)
	drawWindow(1, 3, 38, 22);
	s.writeStringC(1, 3, 15, VmInterface::getString("items.ready"));

	if (_verticalMenu)
		_verticalMenu->draw();

}

bool ItemsMenu::msgKeypress(const KeypressMessage &msg) {
	if (!isActive()) {
		return false;
	}

	debug(7, "ItemsMenu::msgKeypress() keycode=%d ascii=%d", (int)msg.keycode,
		(int)msg.ascii);

	// The modal target pick owns the keyboard; the hidden item menus would
	// otherwise take the keys.
	if (_targetPicker && _targetPicker->isActive())
		return _targetPicker->send(msg);

	if (_removeConfirm && _removeConfirm->isActive()) {
		return View::msgKeypress(msg);
	}

	// SelectChar owns the keyboard; the hidden item list must not move.
	if (_stage == STAGE_SELECT_TRADE_TARGET && _partySelector
			&& _partySelector->isActive())
		return _partySelector->send(msg);

	// Let child menus handle keypress and bubble valid actions through
	// handleMenuResult().
	return View::msgKeypress(msg);
}

void ItemsMenu::handleMenuResult(const MenuResultMessage &result) {
	debug(7, "ItemsMenu::handleMenuResult() stage=%d success=%d key=%d hasInt=%d int=%d sel=%d",
		(int)_stage, (int)result._success, (int)result._keyCode, (int)result._hasIntValue,
		(int)(result._hasIntValue ? result._intValue : -1),
		(int)_itemsMenuList.currentSelection);

	// Handle stage-specific results
	switch (_stage) {
	case STAGE_CONFIRM_DROP:
		handleDropConfirmResult(result);
		return;
	case STAGE_CONFIRM_SELL:
		handleSellConfirmResult(result);
		return;
	case STAGE_SELECT_TRADE_TARGET:
		handleTradeSelectionResult(result);
		return;
	case STAGE_SELECT_SCROLL_SPELL:
		handleScrollSpellResult(result);
		return;
	case STAGE_CONFIRM_IDENTIFY:
		handleIdentifyConfirmResult(result);
		return;
	case STAGE_ITEM_SELECTION:
		// Fall through to main item action handling
		break;
	default:
		break;
	}

	bool success = result._success;
	Common::KeyCode key = result._keyCode;

	// NOTE: result._intValue is propagated by VerticalMenu as current ITEM index,
	// not horizontal ACTION index. Action must be resolved from key.
	debug(7, "ItemsMenu::handleMenuResult() itemIndex(from int)=%d",
		(int)(result._hasIntValue ? result._intValue : -1));

	if (!success) {
		if (key == Common::KEYCODE_ESCAPE || key == Common::KEYCODE_e) {
			debug(7, "ItemsMenu::handleMenuResult() cancel/exit -> handleExit()");
			handleExit();
		}
		return;
	}

	Goldbox::Data::Items::CharacterItem *selectedItem = nullptr;
	if (_itemsMenuList.currentSelection >= 0 &&
		_itemsMenuList.currentSelection < (int)_itemList.size()) {
		selectedItem = _itemList[_itemsMenuList.currentSelection];
	}

	// Any command below that is not Use (and not Exit) returns
	// without acting — the combat turn continues and the menu reopens. Use
	// overrides this to IAR_ACTION_CONSUMED only on a confirmed, turn-ending
	// cast (see executeItemUse). Ready/unready/view/trade/drop/etc. keep
	// IAR_RETURNED: no invented action cost.
	_actionResult = IAR_RETURNED;

	switch (key) {
	case Common::KEYCODE_r:
		debug(7, "ItemsMenu::handleMenuResult() action=Ready");
		handleReadyItem(selectedItem);
		break;
	case Common::KEYCODE_u:
		debug(7, "ItemsMenu::handleMenuResult() action=Use");
		handleUseItem(selectedItem);
		break;
	case Common::KEYCODE_t:
		debug(7, "ItemsMenu::handleMenuResult() action=Trade");
		handleTradeItem(selectedItem);
		break;
	case Common::KEYCODE_d:
		debug(7, "ItemsMenu::handleMenuResult() action=Drop");
		handleDropItem(selectedItem);
		break;
	case Common::KEYCODE_h:
		debug(7, "ItemsMenu::handleMenuResult() action=Halve");
		handleHalveItem(selectedItem);
		break;
	case Common::KEYCODE_j:
		debug(7, "ItemsMenu::handleMenuResult() action=Join");
		handleJoinItem(selectedItem);
		break;
	case Common::KEYCODE_s:
		debug(7, "ItemsMenu::handleMenuResult() action=Sell");
		handleSellItem(selectedItem);
		break;
	case Common::KEYCODE_i:
		debug(7, "ItemsMenu::handleMenuResult() action=Identify");
		handleIdentifyItem(selectedItem);
		break;
	case Common::KEYCODE_ESCAPE:
	case Common::KEYCODE_e:
		debug(7, "ItemsMenu::handleMenuResult() action=Exit");
		_actionResult = IAR_CANCELLED; // explicit exit, no action taken
		handleExit();
		return; // skip recalc on exit
	default:
		debug(7, "ItemsMenu::handleMenuResult() unhandled key=%d", (int)key);
		return;
	}

	// Recalculate combat stats after every action (mirrors original loop end).
	if (_character)
		_character->recalcCombatStats();
}

void ItemsMenu::buildActionMenu() {
	_horizontalMenuLabels.clear();

	if (!_character)
		return;
	_horizontalMenuLabels.push_back(VmInterface::getString("labels.ready"));

	const int gameStatus = Goldbox::VmInterface::getGameStatus();

	// No-combat-items (zone1[NO_COMBAT_ITEMS]) gates whether item use
	// is offered at all in combat; no-magic (G_NoMagicFlag) independently gates
	// spell-origin use (enforced per-item in handleUseItem/executeItemUse). The
	// two restrictions stay separate so each disables the correct actions.
	const bool noCombatItems = readNoCombatItemsFlag();

	// can_use comes from the character's per-turn CombatAction state.
	const bool combatAllowsUse = (_character->combatState != nullptr) &&
		_character->combatState->canUse;

	if (_character->enabled &&
		((gameStatus == GS_CAMPING) ||
		 (gameStatus == GS_WILDERNESS_MAP) ||
		 (gameStatus == GS_DUNGEON_MAP) ||
		 ((gameStatus == GS_COMBAT) && combatAllowsUse &&
		  itemUseAllowed(noCombatItems)))) {
		_horizontalMenuLabels.push_back(VmInterface::getString("labels.use"));
	}

	// Trade/Sell eligibility: npc < 0x80 (player) OR disabled OR animated.
	// Preserves the original numeric NPC condition: bit 7 of npc byte.
	const bool tradeEligible =
		(!_character->isNpc() || !_character->enabled ||
		 (_character->healthStatus == Goldbox::Data::S_ANIMATED));

	if (tradeEligible && gameStatus != GS_COMBAT)
		_horizontalMenuLabels.push_back(VmInterface::getString("labels.trade"));

	const bool deposits = VmInterface::getTreasurePool().keepsDrops();
	_horizontalMenuLabels.push_back(VmInterface::getString(
		deposits ? "labels.deposit" : "labels.drop"));

	// Halve only when inventory has room for the split result (item_num < 16).
	if (_character->numOfItems < 16)
		_horizontalMenuLabels.push_back(VmInterface::getString("labels.halve"));

	_horizontalMenuLabels.push_back(VmInterface::getString("labels.join"));

	if (tradeEligible && gameStatus == GS_SHOP && !deposits)
		_horizontalMenuLabels.push_back(VmInterface::getString("labels.sell"));

	if (gameStatus == GS_SHOP && !deposits)
		_horizontalMenuLabels.push_back(VmInterface::getString("labels.id"));

	_horizontalMenuLabels.push_back(VmInterface::getString("labels.exit"));
}

void ItemsMenu::buildItemList() {
	_itemList.clear();

	if (!_character || !_character->hasItems()) {
		debug(7, "ItemsMenu::buildItemList - no character or no items");
		return;
	}

	// Build a list of pointers to character's items
	for (auto &item : _character->inventory.items()) {
		_itemList.push_back(&item);
	}
	debug(7, "ItemsMenu::buildItemList - built list with %u items", (unsigned)_itemList.size());
}

void ItemsMenu::buildItemsListMenu() {
	const int previousSelection = _itemsMenuList.currentSelection;
	_itemsMenuList.items.clear();
	_itemsMenuList.currentSelection = 0;

	if (!_character || _itemList.empty()) {
		debug(7, "ItemsMenu::buildItemsListMenu - no character or empty item list");
		return;
	}

	debug(7, "ItemsMenu::buildItemsListMenu - building menu for %u items", (unsigned)_itemList.size());

	Common::Array<Common::String> itemLabels;
	for (auto &item : _itemList) {
		if (item) {
			// Use CharacterItem helper to keep list formatting logic centralized.
			itemLabels.push_back(
				item->getListDisplayText(true, partyIdentifyActive()));
		} else {
			itemLabels.push_back("");
		}
	}

	// Inventory rows are display text, not command labels; keep text literal.
	_itemsMenuList.generateMenuItems(itemLabels, false);

	debug(7, "ItemsMenu::buildItemsListMenu - generated %u menu items", (unsigned)_itemsMenuList.items.size());

	if (_itemsMenuList.items.empty()) {
		_itemsMenuList.currentSelection = 0;
	} else if (previousSelection < 0) {
		_itemsMenuList.currentSelection = 0;
	} else if (previousSelection >= (int)_itemsMenuList.items.size()) {
		_itemsMenuList.currentSelection = _itemsMenuList.items.size() - 1;
	} else {
		_itemsMenuList.currentSelection = previousSelection;
	}

	// The list menu caches the item count; resync it with the new list.
	if (_verticalMenu)
		_verticalMenu->refreshItems();
}

void ItemsMenu::handleReadyItem(Goldbox::Data::Items::CharacterItem *item) {
	if (!item || !_character)
		return;

	const Goldbox::Data::Items::CharacterItem *conflictingItem = nullptr;
	const Goldbox::Data::ADnDCharacter::ReadyItemResult result =
		_character->toggleReadyItem(item, &conflictingItem);

	if (result == Goldbox::Data::ADnDCharacter::RIR_SUCCESS) {
		updateReadyItemDisplay(item);
		_character->resolveEquippedItems();
		return;
	}

	// Hands-full message is suppressed for AI-controlled characters in combat.
	// Original: if (BYTE_GAME_STATE != GS_COMBAT || character->ai_control == 0)
	if (result == Goldbox::Data::ADnDCharacter::RIR_HANDS_FULL) {
		if (!isCharacterInCombat() || !_character->ai_control)
			displayMessage(VmInterface::getString("items.handsfull"));
		return;
	}

	if (result == Goldbox::Data::ADnDCharacter::RIR_CURSED) {
		displayMessage(VmInterface::getString("items.cursed"));
		return;
	}

	displayEquipError(static_cast<uint8>(result),
		conflictingItem ? conflictingItem : item);
}

void ItemsMenu::handleUseItem(Goldbox::Data::Items::CharacterItem *item) {
	if (!item || !_character)
		return;

	if (!isItemReadied(item)) {
		displayMessage(VmInterface::getString("items.mustready"));
		return;
	}

	// Original eligibility: missile/scroll OR (effects[1] != 0 && effects[2] < 0x80).
	if (!item->isMissileOrScroll() && (item->effect2 == 0 || item->effect3 >= 0x80))
		return;

	// Every usable combat item (wand/scroll/potion) casts a spell, so
	// Use is spell-origin. Block it when magic is suppressed, independently of
	// the no-combat-items gate that hides the Use command entirely.
	if (isCharacterInCombat() &&
		!spellOriginUseAllowed(readNoMagicFlag(), readNoCombatItemsFlag())) {
		displayMessage(VmInterface::getString("items.nomagic"));
		return;
	}

	if (item->isMissileOrScroll()) {
		_pendingUseItem = item;
		setStage(STAGE_SELECT_SCROLL_SPELL);
		return;
	}

	const uint8 spellId = item->getMagicItemSpellId();
	if (spellId == 0)
		return;

	executeItemUse(item, spellId);

	// Outside combat the result flag is always cleared (loop continues).
	// In combat, executeItemUse may have set it via the spell system.
	if (isCharacterInCombat()) {
		if (_resultFlag && *_resultFlag)
			handleExit();
	} else {
		if (_resultFlag)
			*_resultFlag = false;
	}
}

void ItemsMenu::handleTradeItem(Goldbox::Data::Items::CharacterItem *item) {
	if (!item || !_character)
		return;

	if (!isFreeToRemove(item)) {
		redraw();
		return;
	}

	_pendingTradeItem = item;
	setStage(STAGE_SELECT_TRADE_TARGET);
	redraw();
}

void ItemsMenu::handleDropItem(Goldbox::Data::Items::CharacterItem *item) {
	if (!item || !_character)
		return;

	if (!isFreeToRemove(item))
		return;

	Runtime::TreasurePool &pool = VmInterface::getTreasurePool();
	if (pool.keepsDrops()) {
		Goldbox::Data::Items::CharacterItem stored = *item;
		if (!_character->removeItem(item))
			return;
		pool.depositItem(stored);
		buildItemList();
		buildItemsListMenu();
		displayMessage(Common::String::format(
			VmInterface::getString("vault.left").c_str(),
			stored.getDisplayName().c_str()));
		redraw();
		return;
	}

	_pendingRemoveItem = item;
	setStage(STAGE_CONFIRM_DROP);
}

void ItemsMenu::handleHalveItem(Goldbox::Data::Items::CharacterItem *item) {
	if (!item || !_character)
		return;

	if (!_character->inventory.halveItem(item)) {
		displayMessage(VmInterface::getString("items.nohalve"));
		return;
	}

	buildItemList();
	buildItemsListMenu();
	redraw();
}

void ItemsMenu::handleJoinItem(Goldbox::Data::Items::CharacterItem *item) {
	if (!item || !_character)
		return;

	_character->inventory.joinItem(item);

	buildItemList();
	buildItemsListMenu();
	redraw();
}

void ItemsMenu::handleSellItem(Goldbox::Data::Items::CharacterItem *item) {
	if (!item || !_character)
		return;

	if (!isFreeToRemove(item))
		return;

	// Calculate sale value: half the item's listed value.
	// For stacks > 1: (stack * halfValue) / 20.
	uint16 saleValue = 0;
	if (item->value != 0)
		saleValue = item->value >> 1;
	if (item->stackSize > 1)
		saleValue = (uint16)((item->stackSize * saleValue) / 20);

	_pendingSellItem = item;
	_pendingSellValue = saleValue;
	setStage(STAGE_CONFIRM_SELL);
}

void ItemsMenu::handleIdentifyItem(Goldbox::Data::Items::CharacterItem *item) {
	if (!item || !_character)
		return;

	_pendingIdentifyItem = item;
	setStage(STAGE_CONFIRM_IDENTIFY);
}

void ItemsMenu::handleExit() {
	debug(7, "ItemsMenu::handleExit() parent=%s", _parent ? _parent->getName().c_str() : "<null>");
	deactivate();
	// Notify parent view that we're done
	if (_parent) {
		g_events->postMenuResult(_parent->getName(), false,
			Common::KEYCODE_ESCAPE, 0, Common::String(), true, false);
	}
}

bool ItemsMenu::isCharacterInCombat() const {
	return Goldbox::VmInterface::getGameStatus() == GS_COMBAT;
}

bool ItemsMenu::readNoMagicFlag() const {
	// G_NoMagicFlag (kVmFieldNoMagicFlag). Authoritative in combat via the
	// active combat context's VM memory; allowed (false) with no context.
	Goldbox::Combat::CombatContext *cc = Goldbox::VmInterface::getCombatContext();
	if (!cc || !cc->params.eclMemory)
		return false;
	const ECL::EclLayoutAccess layout = ECL::getOpcodeLayout();
	const uint16 addr = layout.vmField(kVmFieldNoMagicFlag).vmAddr;
	return cc->params.eclMemory->read8(addr) != 0;
}

bool ItemsMenu::readNoCombatItemsFlag() const {
	// zone1[NO_COMBAT_ITEMS] (kVmGlobalFieldNoItemCombatFlag). Kept independent
	// of the no-magic flag; allowed (false) with no combat context.
	Goldbox::Combat::CombatContext *cc = Goldbox::VmInterface::getCombatContext();
	if (!cc || !cc->params.eclMemory)
		return false;
	const ECL::EclLayoutAccess layout = ECL::getOpcodeLayout();
	const uint16 addr =
		layout.vmGlobalField(kVmGlobalFieldNoItemCombatFlag).vmAddr;
	return cc->params.eclMemory->read8(addr) != 0;
}

bool ItemsMenu::partyIdentifyActive() const {
	// The party-wide temporary Identify spell effect is not modeled in the data
	// layer yet; this is the single documented read site where it would be
	// consulted. Returns the real (currently always-off) state rather than a
	// scattered bare literal, so item displays stay consistent once wired.
	return false;
}

bool ItemsMenu::isCharacterAnimated() const {
	if (!_character) return false;
	return _character->healthStatus == Goldbox::Data::S_ANIMATED;
}

bool ItemsMenu::isItemReadied(const Goldbox::Data::Items::CharacterItem *item) const {
	if (!item) return false;
	return item->readied != 0;
}

bool ItemsMenu::isFreeToRemove(Goldbox::Data::Items::CharacterItem *item) {
	if (!item || !_character)
		return false;

	if (item->readied != 0) {
		displayMessage(VmInterface::getString("items.mustunready"));
		return false;
	}

	return true;
}

bool ItemsMenu::canSellItem(const Goldbox::Data::Items::CharacterItem *item) const {
	if (!item || !_character) return false;
	if (Goldbox::VmInterface::getGameStatus() != GS_SHOP) return false;
	if (item->cursed) return false;
	return true;
}

void ItemsMenu::displayEquipError(uint8 errorCode, const Goldbox::Data::Items::CharacterItem *item) {
	if (!item) {
		return;
	}

	Common::String message;

	switch (errorCode) {
	case 1:
		message = VmInterface::getString("items.wrongclass");
		break;
	case 2: {
		// "Already using [item name]"
		const Goldbox::Data::Items::ItemProperty &prop = item->prop();
		const Goldbox::Data::Items::Slot slot = static_cast<Goldbox::Data::Items::Slot>(prop.slotID);

		Goldbox::Data::Items::CharacterItem *equippedItem = nullptr;
		if (slot == Goldbox::Data::Items::Slot::S_RING1 ||
		    slot == Goldbox::Data::Items::Slot::S_RING2) {
			// Find which ring is equipped
			if (_character->equippedItems.slots[(int)Goldbox::Data::Items::Slot::S_RING1]) {
				equippedItem = _character->equippedItems.slots[(int)Goldbox::Data::Items::Slot::S_RING1];
			} else if (_character->equippedItems.slots[(int)Goldbox::Data::Items::Slot::S_RING2]) {
				equippedItem = _character->equippedItems.slots[(int)Goldbox::Data::Items::Slot::S_RING2];
			}
		} else {
			equippedItem = _character->equippedItems.slots[(int)slot];
		}

		if (equippedItem) {
			message = Common::String::format(VmInterface::getString("items.alreadyusing").c_str(), equippedItem->getDisplayName().c_str());
		} else {
			message = VmInterface::getString("items.slotused");
		}
		break;
	}
	case 3:
		// Hands-full is handled directly in handleReadyItem with combat/AI suppression.
		// This case should not be reached.
		break;
	default:
		message = VmInterface::getString("items.noequip");
		break;
	}

	displayMessage(message);
}

void ItemsMenu::displayMessage(const Common::String &message) {
	// Clean up old prompt if any
	if (_activePrompt) {
		detachDialog(_activePrompt);
		delete _activePrompt;
		_activePrompt = nullptr;
	}

	// Create and display new prompt message
	PromptMessageConfig cfg;
	cfg.message = message;
	cfg.textColor = 10;      // Light green (standard message color)
	cfg.backgroundColor = 0; // Black

	_activePrompt = new PromptMessage("ItemsPromptMsg", cfg);
	attachDialog(_activePrompt);
	_activePrompt->activate();
}

void ItemsMenu::executeItemUse(Goldbox::Data::Items::CharacterItem *item,
		uint8 spellId) {
	if (!item || !_character || spellId == 0)
		return;

	if (!Goldbox::Spells::g_spellCasting) {
		debug(3, "ItemsMenu::executeItemUse: no SpellCastingService");
		return;
	}

	const Goldbox::Data::Spells::Spells spellEnum =
		static_cast<Goldbox::Data::Spells::Spells>(spellId);
	const bool inCombat = isCharacterInCombat();

	// The cast is the source-defined success point. Nothing is
	// committed (charge/payload/action cost) until it reports success, so a
	// cancelled target selection preserves the resource.
	bool castSucceeded = false;
	bool turnEnded = false;

	if (inCombat) {
		// Route the combat item cast through ACTION_UseSpell (Combat::useSpell)
		// with fromMagicItem=true so it uses the interactive combat targeter
		// (COMBAT_spellTargetSelection via the CombatView aimer) rather than
		// the automatic non-combat picker. useSpell returns true only on a
		// confirmed CAST_OK; a cancelled aim aborts and returns false.
		// ViewChar.UseItem announces wands and the like, not scrolls.
		if (_castDelegate && !item->isMissileOrScroll())
			_castDelegate->showItemUse(_character, item->getDisplayName());
		castSucceeded = Goldbox::Combat::useSpell(
			_character, spellId, /*aiControl=*/false, _castDelegate,
			/*fromMagicItem=*/true);

		if (castSucceeded) {
			// COMBAT_endActorTurn: a spell with a casting time consumes the
			// actor action. An instant-cast item leaves the turn active.
			const Goldbox::Spells::SpellDefinition *def =
				Goldbox::Spells::g_spellCasting->registry()
					.getDefinition(spellEnum);
			if (def && def->entry && def->entry->castTime != 0) {
				if (_character->combatState)
					_character->combatState->endTurn();
				turnEnded = true;
			}
		}
	} else {
		// ViewChar.UseItem: "uses an item" with the item below, not for
		// scrolls.
		Goldbox::Data::Effects::EffectHostBridge *bridge =
			getEffectHostBridge();
		if (bridge && !item->isMissileOrScroll()) {
			bridge->postEffectMessage(_character, VmInterface::getString("items.usesitem"), false);
			bridge->postEffectMessage(nullptr, item->getDisplayName(), true);
		}

		// Each item use starts a fresh castTarget.
		if (_targetPicker)
			_targetPicker->resetCastTarget();
		Goldbox::Classic::NoncombatSpellCast cast(_character, true,
			_targetPicker);
		const Goldbox::Spells::SpellCastResult castResult =
			cast.cast(spellEnum);
		castSucceeded = (castResult.status == Goldbox::Spells::CAST_OK);
	}

	if (!castSucceeded) {
		// Cancelled / aborted: preserve the charge and scroll payload, leave
		// the turn active (returned without action).
		_actionResult = IAR_RETURNED;
		return;
	}

	// ACTION_UseSpell succeeded: set the legacy useResult and the typed result.
	if (_resultFlag)
		*_resultFlag = true;
	_actionResult = itemUseResult(/*castSucceeded=*/true, turnEnded);

	// Commit the resource exactly once, now that the cast confirmed success.
	if (item->isMissileOrScroll()) {
		_character->inventory.removeEffectTag(*item, spellId,
			&_character->equippedItems.slots);
	} else {
		_character->inventory.consumeItemUse(*item,
			&_character->equippedItems.slots);
	}

	buildItemList();
	buildItemsListMenu();
	redraw();
}

void ItemsMenu::handleIdentifyConfirmResult(const MenuResultMessage &result) {
	const bool confirmed = result._success &&
		(result._keyCode == Common::KEYCODE_y ||
		 (result._hasIntValue && result._intValue == 1));

	Goldbox::Data::Items::CharacterItem *item = _pendingIdentifyItem;
	_pendingIdentifyItem = nullptr;

	setStage(STAGE_ITEM_SELECTION);

	if (!confirmed || !item || !_character)
		return;

	// CHARACTER_sumMoneyValue: character pays first.
	const uint32 charGold = _character->valuableItems.getGoldValue();
	bool isPaid = false;

	if (charGold >= 200) {
		_character->valuableItems.setFromGoldValue(charGold - 200);
		isPaid = true;
	} else {
		// COINPOOL_SumGoldValue: fall back to party pool.
		Goldbox::Runtime::TreasurePool &pool =
			VmInterface::getTreasurePool();
		const uint32 poolGold = pool.poolGoldValue();
		if (poolGold >= 200) {
			pool.setPoolFromGoldValue(poolGold - 200);
			isPaid = true;
		} else {
			displayMessage(VmInterface::getString("items.nomoney"));
		}
	}

	if (!isPaid)
		return;

	// _resultFlag is the combat loop-exit flag; identify only controls redraw.
	if (item->hidden == 0) {
		displayMessage(Common::String::format("%s: nothing new.",
			item->getDisplayName().c_str()));
	} else {
		item->hidden = 0;
		displayMessage(item->getListDisplayText(false, true));
	}

	buildItemList();
	buildItemsListMenu();
	redraw();
}

void ItemsMenu::handleScrollSpellResult(const MenuResultMessage &result) {
	Goldbox::Data::Items::CharacterItem *item = _pendingUseItem;
	_pendingUseItem = nullptr;

	setStage(STAGE_ITEM_SELECTION);

	if (!result._success || !item)
		return;

	// result._intValue carries the legacy spell index (1-based).
	if (!result._hasIntValue || result._intValue < 0)
		return;

	const uint8 spellId = static_cast<uint8>(result._intValue + 1);
	executeItemUse(item, spellId);

	// Apply same resultFlag semantics as the non-scroll Use path.
	if (isCharacterInCombat()) {
		if (_resultFlag && *_resultFlag)
			handleExit();
	} else {
		if (_resultFlag)
			*_resultFlag = false;
	}

	if (_character)
		_character->recalcCombatStats();
}

void ItemsMenu::handleDropConfirmResult(const MenuResultMessage &result) {
	const bool confirmed = result._success &&
		(result._keyCode == Common::KEYCODE_y ||
		 (result._hasIntValue && result._intValue == 1));

	Goldbox::Data::Items::CharacterItem *itemToRemove = _pendingRemoveItem;
	_pendingRemoveItem = nullptr;

	// Return to item selection stage
	setStage(STAGE_ITEM_SELECTION);

	// Process the drop if confirmed
	if (confirmed && itemToRemove && _character &&
		_character->removeItem(itemToRemove)) {
		buildItemList();
		buildItemsListMenu();
		redraw();
	}
}

void ItemsMenu::handleSellConfirmResult(const MenuResultMessage &result) {
	const bool confirmed = result._success &&
		(result._keyCode == Common::KEYCODE_y ||
		 (result._hasIntValue && result._intValue == 1));

	Goldbox::Data::Items::CharacterItem *item = _pendingSellItem;
	_pendingSellItem = nullptr;
	const uint16 saleValue = _pendingSellValue;
	_pendingSellValue = 0;

	setStage(STAGE_ITEM_SELECTION);

	if (!confirmed || !item || !_character)
		return;

	// Remove the item first.
	if (!_character->removeItem(item))
		return;

	// Convert sale value: platinum = saleValue / 5, gold = saleValue % 5.
	const uint16 platAmount = saleValue / 5;
	const uint16 goldAmount = saleValue % 5;

	// Overload check: can the character carry platAmount + goldAmount coin weight?
	// Uses the same 1500 + capacityModifier encumbrance limit as receiveItemLegacy.
	const int capacity = 1500 + _character->getCapacityModifier();
	const int currentEnc = (int)_character->encumbrance;
	const int coinWeight = (int)(platAmount + goldAmount);
	const bool willOverload = (currentEnc + coinWeight) > capacity;

	if (willOverload) {
		// Credit only as much platinum as fits; overflow goes to party pool.
		const int freeCapacity = capacity - currentEnc;
		const uint16 platCapacity = (freeCapacity > 0) ?
			(uint16)MIN<int>(freeCapacity, platAmount) : 0;

		if (platAmount < platCapacity) {
			_character->valuableItems[Goldbox::Data::VAL_PLATINUM] += platAmount;
		} else {
			_character->valuableItems[Goldbox::Data::VAL_PLATINUM] += platCapacity;
			Goldbox::VmInterface::getTreasurePool().addCoinWide(
				Goldbox::Data::VAL_PLATINUM,
				(uint32)(platAmount - platCapacity));
		}
		displayMessage(VmInterface::getString("items.overloaded"));
	} else {
		_character->valuableItems[Goldbox::Data::VAL_PLATINUM] += platAmount;
	}
	_character->valuableItems[Goldbox::Data::VAL_GOLD] += goldAmount;

	_character->recalcCombatStats();
	buildItemList();
	buildItemsListMenu();
	redraw();
}

void ItemsMenu::handleTradeSelectionResult(const MenuResultMessage &result) {
	Goldbox::Data::Items::CharacterItem *itemToTrade = _pendingTradeItem;
	_pendingTradeItem = nullptr;

	setStage(STAGE_ITEM_SELECTION);

	if (!result._success || !result._hasIntValue || !itemToTrade || !_character)
		return;

	const int targetIndex = result._intValue;
	Common::List<Goldbox::Data::PlayerCharacter *> *party = VmInterface::getParty();
	if (!party || targetIndex < 0 || targetIndex >= (int)party->size())
		return;

	Goldbox::Data::ADnDCharacter *tradeTarget = nullptr;
	int idx = 0;
	for (Goldbox::Data::PlayerCharacter *member : *party) {
		if (idx == targetIndex) {
			tradeTarget =
				static_cast<Goldbox::Data::ADnDCharacter *>(member);
			break;
		}
		++idx;
	}

	if (!tradeTarget || tradeTarget == _character)
		return;

	// Persist selected recipient (mirrors PTR_TO_CHARACTER = targetCharacter).
	VmInterface::setTargetCharacter(tradeTarget);

	// CHARACTER_checkItemFit: true means item cannot be accepted.
	if (tradeTarget->cannotAcceptItem(*itemToTrade)) {
		displayMessage(VmInterface::getString("items.overloaded2"));
		return;
	}

	// ITEM_moveTo then ITEM_takeFrom — order matches original.
	tradeTarget->inventory.appendCopy(*itemToTrade);
	if (!_character->removeItem(itemToTrade)) {
		warning("Trade: appendCopy succeeded but source removal failed");
		return;
	}

	// CHARACTER_recalcCombatStats for recipient only (original does not recalc source here).
	tradeTarget->recalcCombatStats();

	// The item menu loop ends when no items remain.
	if (!_character->hasItems()) {
		handleExit();
		return;
	}

	buildItemList();
	buildItemsListMenu();
	redraw();
}

bool ItemsMenu::hasTradeTarget() const {
	if (!_character)
		return false;

	Common::List<Goldbox::Data::PlayerCharacter *> *party = VmInterface::getParty();
	if (!party)
		return false;

	for (Goldbox::Data::PlayerCharacter *pc : *party) {
		if (pc && pc != _character)
			return true;
	}

	return false;
}

void ItemsMenu::prepareTradeSelectionBackdrop() {
	const int gameStatus = Goldbox::VmInterface::getGameStatus();

	// Modern equivalent of legacy GAME_ScreenByState layout prep.
	switch (gameStatus) {
	case GS_SHOP:
	case GS_CAMPING:
	case GS_DUNGEON_MAP:
	case GS_AFTER_COMBAT:
	case GS_COMBAT:
		drawMainScreenWindows(true);
		break;
	case GS_WILDERNESS_MAP:
		drawMainScreenWindows(false);
		break;
	default:
		// Keep ItemsMenu base layout in unknown states.
		drawWindow(1, 1, 38, 22);
		break;
	}

	redraw();
}

void ItemsMenu::setStage(ItemsMenuStage stage) {
	debug(7, "ItemsMenu::setStage() - changing from %d to %d", (int)_stage, (int)stage);
	_stage = stage;

	switch (_stage) {
	case STAGE_ITEM_SELECTION: {
		debug(7, "ItemsMenu::setStage() - ITEM_SELECTION stage");
		// Clean up any active subdialogs
		if (_removeConfirm) {
			detachDialog(_removeConfirm);
			_removeConfirm->clear();
			delete _removeConfirm;
			_removeConfirm = nullptr;
		}
		if (_partySelector) {
			detachDialog(_partySelector);
			delete _partySelector;
			_partySelector = nullptr;
		}
		// Main vertical menu should already be active from activate()
		if (_verticalMenu)
			_verticalMenu->show();
		redraw();
		break;
	}
	case STAGE_CONFIRM_DROP: {
		debug(7, "ItemsMenu::setStage() - CONFIRM_DROP stage");
		if (_removeConfirm) {
			detachDialog(_removeConfirm);
			_removeConfirm->clear();
			delete _removeConfirm;
			_removeConfirm = nullptr;
		}
		// Create and show drop confirmation dialog
		if (_character && _pendingRemoveItem) {
			HorizontalYesNoConfig ynCfg = {VmInterface::getString("items.drop"), 13, 10, 15, 0};
			_removeConfirm = new HorizontalYesNo("ItemsRemoveConfirm", ynCfg);
			attachDialog(_removeConfirm);
			_removeConfirm->activate();
			redraw();
		}
		break;
	}
	case STAGE_CONFIRM_SELL: {
		debug(7, "ItemsMenu::setStage() - CONFIRM_SELL stage");
		if (_removeConfirm) {
			detachDialog(_removeConfirm);
			_removeConfirm->clear();
			delete _removeConfirm;
			_removeConfirm = nullptr;
		}
		if (_character && _pendingSellItem) {
			Common::String prompt = Common::String::format(
				VmInterface::getString("items.sell").c_str(), (unsigned)_pendingSellValue);
			HorizontalYesNoConfig ynCfg = {prompt, 13, 10, 15, 0};
			_removeConfirm = new HorizontalYesNo("ItemsSellConfirm", ynCfg);
			attachDialog(_removeConfirm);
			_removeConfirm->activate();
			redraw();
		}
		break;
	}
	case STAGE_SELECT_TRADE_TARGET: {
		debug(7, "ItemsMenu::setStage() - SELECT_TRADE_TARGET stage");
		if (_partySelector) {
			detachDialog(_partySelector);
			delete _partySelector;
			_partySelector = nullptr;
		}

		prepareTradeSelectionBackdrop();

		// The item list stays active but must not draw over the game screen.
		if (_verticalMenu)
			_verticalMenu->hide();

		// Create and show party selector
		PartySelectorConfig config;
		config.promptText = VmInterface::getString("items.tradewho");
		config.allowExit = true;
		config.excludedCharacter = _character;
		_partySelector = new PartySelector("ItemsTradeSelector", config);
		attachDialog(_partySelector);
		_partySelector->activate();
		redraw();
		break;
	}
	case STAGE_CONFIRM_IDENTIFY: {
		debug(7, "ItemsMenu::setStage() - CONFIRM_IDENTIFY stage");
		if (_removeConfirm) {
			detachDialog(_removeConfirm);
			_removeConfirm->clear();
			delete _removeConfirm;
			_removeConfirm = nullptr;
		}
		if (_character && _pendingIdentifyItem) {
			const Common::String prompt = Common::String::format(
				VmInterface::getString("items.identify").c_str(),
				_pendingIdentifyItem->getDisplayName().c_str());
			HorizontalYesNoConfig ynCfg = {prompt, 13, 10, 15, 0};
			_removeConfirm = new HorizontalYesNo("ItemsIdentifyConfirm", ynCfg);
			attachDialog(_removeConfirm);
			_removeConfirm->activate();
			redraw();
		}
		break;
	}
	case STAGE_SELECT_SCROLL_SPELL: {
		debug(7, "ItemsMenu::setStage() - SELECT_SCROLL_SPELL stage");
		if (_scrollSpellMenu) {
			detachDialog(_scrollSpellMenu);
			delete _scrollSpellMenu;
			_scrollSpellMenu = nullptr;
		}
		if (_pendingUseItem) {
			_scrollSpellMenu = new SpellsMenu("ItemsScrollSpellMenu");
			_scrollSpellMenu->configure(
				SpellsMenu::SL_ON_SCROLL,
				SpellsMenu::SA_CAST);
			Common::Array<Goldbox::Data::Items::CharacterItem *> scrollList;
			scrollList.push_back(_pendingUseItem);
			_scrollSpellMenu->setScrollItems(&scrollList);
			attachDialog(_scrollSpellMenu);
			_scrollSpellMenu->activate();
			redraw();
		}
		break;
	}
	default:
		break;
	}
}

void ItemsMenu::updateReadyItemDisplay(Goldbox::Data::Items::CharacterItem *item) {
	if (!item) {
		return;
	}

	// Find the item's index in _itemList
	int itemIndex = -1;
	for (int i = 0; i < (int)_itemList.size(); ++i) {
		if (_itemList[i] == item) {
			itemIndex = i;
			break;
		}
	}

	if (itemIndex >= 0 && itemIndex < (int)_itemsMenuList.items.size()) {
		// Update display text (ready status + name formatting in CharacterItem)
		_itemsMenuList.items[itemIndex].text =
			item->getListDisplayText(true, partyIdentifyActive());

		// Redraw menu
		if (_verticalMenu) {
			_verticalMenu->redrawLine(itemIndex);
		}
	}
}

} // namespace Dialogs
} // namespace Views
} // namespace Classic
} // namespace Goldbox
