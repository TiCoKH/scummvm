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
#include "common/savefile.h"
#include "common/fs.h"
#include "graphics/palette.h"
//#include "goldbox/keymapping.h"
#include "goldbox/engine.h"
#include "goldbox/game_profile.h"
#include "goldbox/gfx/backend/gfx_backend.h"
#include "goldbox/vm_interface.h"
#include "goldbox/core/menu_item.h"
#include "goldbox/data/rules/rules.h"
#include "goldbox/data/spells/spell.h"
#include "goldbox/classic/classic_engine.h"
#include "goldbox/classic/views/create_character_view.h"

namespace Goldbox {
namespace Classic {
namespace Views {

using Goldbox::Data::ADnDCharacter;
using Goldbox::Data::CombatRoll;

// Local UI constants and helpers
namespace {
const int kWinLeft = 1;
const int kWinTop = 1;
const int kWinRight = 38;
const int kWinBottom = 22;

const int kMenuLeft = 1;
const int kMenuTop = 2;
const int kMenuRight = 38;
const int kMenuBottom = 22;

const byte kMenuHeadColor = 13;
const byte kMenuTextColor = 10;
const byte kMenuSelectColor = 15;

template <typename T>
inline void detachAndDelete(T *&ptr) {
	if (ptr) {
		ptr->setParent(nullptr);
		delete ptr;
		ptr = nullptr;
	}
}

static Common::Path getLegacySavePath() {
	if (Goldbox::g_engine)
		return Goldbox::g_engine->resolveSavePath();

	warning("Goldbox engine unavailable while resolving legacy save path");
	return Common::Path();
}
} // anonymous namespace


CreateCharacterView::CreateCharacterView() : View("CreatCharacter"), _stage(CC_STATE_RACE) {
	_newCharacter = nullptr;
}

CreateCharacterView::~CreateCharacterView() {
	setActiveSubView(nullptr);
	detachAndDelete(_profileDialog);
	detachAndDelete(_nameInput);
	detachAndDelete(_yesNoPrompt);
	detachAndDelete(_portraitSelector);
	detachAndDelete(_iconSelector);
	detachAndDelete(_listmenu);
	delete _menuItems; _menuItems = nullptr;
	delete _newCharacter; _newCharacter = nullptr;
}

void CreateCharacterView::nextStage() {
	if (_stage < CC_STATE_DONE)
		setStage(static_cast<CharacterCreateState>(_stage + 1));
}

void CreateCharacterView::setStage(CharacterCreateState stage) {
	_stage = stage;
	switch (_stage) {
	case CC_STATE_RACE:
		chooseRace();
		break;
	case CC_STATE_GENDER:
		chooseGender();
		break;
	case CC_STATE_CLASS:
		chooseClass();
		break;
	case CC_STATE_ALIGNMENT:
		chooseAlignment();
		break;
	case CC_STATE_ROLLSTATS:
		// Deactivate the menu but don't delete it yet - let pending HorizontalMenu events complete
		if (_activeSubView == static_cast<Dialogs::Dialog *>(_listmenu)) {
			setActiveSubView(nullptr);
		}
		// First time entering profile: roll initial stats BEFORE showing profile
		if (!_hasRolled && _newCharacter) {
			initializeRollStatsOnce();
		}
		// Now show the profile dialog with freshly computed values
		showProfileDialog();
		// Always attach the Yes/No prompt for this stage
		attachKeepCharacterPrompt();
		break;
	case CC_STATE_NAME:
		// Deactivate and delete yes/no prompt
		if (_yesNoPrompt) {
			if (_activeSubView == static_cast<Dialogs::Dialog *>(_yesNoPrompt)) {
				setActiveSubView(nullptr);
			}
			detachAndDelete(_yesNoPrompt);
		}
		// Menu is already inactive; just ensure it's not active
		if (_activeSubView == static_cast<Dialogs::Dialog *>(_listmenu))
			setActiveSubView(nullptr);
		if (!_profileDialog)
			showProfileDialog();
		chooseName();
		break;
	case CC_STATE_PORTRAIT:
		// Remove text input
		if (_nameInput) {
			if (_activeSubView == static_cast<Dialogs::Dialog *>(_nameInput)) {
				setActiveSubView(nullptr);
			}
			detachAndDelete(_nameInput);
		}
		// Menu is already inactive; just ensure it's not active
		if (_activeSubView == static_cast<Dialogs::Dialog *>(_listmenu))
			setActiveSubView(nullptr);
		if (!_profileDialog)
			showProfileDialog();
		choosePortrait();
		break;
	case CC_STATE_ICON:
		if (_nameInput) {
			if (_activeSubView == static_cast<Dialogs::Dialog *>(_nameInput))
				setActiveSubView(nullptr);
			detachAndDelete(_nameInput);
		}
		if (_portraitSelector) {
			if (_activeSubView == static_cast<Dialogs::Dialog *>(_portraitSelector)) {
				setActiveSubView(nullptr);
			}
			detachAndDelete(_portraitSelector);
		}
		// Menu is already inactive; just ensure it's not active
		if (_activeSubView == static_cast<Dialogs::Dialog *>(_listmenu))
			setActiveSubView(nullptr);
		// Profile is hidden for icon selection
		if (_profileDialog) {
			_profileDialog->deactivate();
		}
		chooseIcon();
		break;
	case CC_STATE_SAVE:
		if (_profileDialog)
			_profileDialog->activate();
		else
			showProfileDialog();
		attachPrompt(VmInterface::getString("create.save") + _newCharacter->name + "? ");
		break;
	case CC_STATE_OVERWRITE:
		attachPrompt(Common::String::format(
			VmInterface::getString("create.overwrite").c_str(),
			_newCharacter->name.c_str()));
		break;
	case CC_STATE_RENAME:
		// SaveChar: the new file name becomes the character's name.
		attachNameInput(VmInterface::getString("create.newfile"), 8);
		break;
	case CC_STATE_DONE:
		saveCharacter();
		replaceView("Mainmenu");
		break;
	default:
		debug(4, "CreateCharacterView: setStage(%d) unknow stage", (int)stage);
	}
}

void CreateCharacterView::draw() {
	// In CC_STATE_ICON, let SetIcon handle all drawing (including custom background)
	if (_stage != CC_STATE_ICON) {
		drawWindow(kWinLeft, kWinTop, kWinRight, kWinBottom);
	}
	if (_stage != CC_STATE_ICON && _profileDialog && _profileDialog->isActive()) {
		_profileDialog->draw();
	} else if (_stage != CC_STATE_ICON) {
		// CreateCharacterMenu: the character creation palette.
		::Goldbox::g_engine->getGfx().setPaletteMode(::Goldbox::Gfx::GfxBackend::kPaletteCharacter);
	}
	if (_activeSubView && _activeSubView != static_cast<Dialogs::Dialog *>(_profileDialog)) {
		_activeSubView->draw();
	} else {
		debug(4, "CreateCharacterView::draw() - No active subview to draw");
	}
}

bool CreateCharacterView::msgFocus(const FocusMessage &msg) {
	// CreateCharacterMenu: the character creation palette.
	::Goldbox::g_engine->getGfx().setPaletteMode(::Goldbox::Gfx::GfxBackend::kPaletteCharacter);
	// The game's character type is made on first use, not at engine start.
	if (!_newCharacter) {
		_newCharacter = Goldbox::g_engine->profile().createCharacter();
		_newCharacter->initializeNewCharacter();
		chooseRace();
	} else if (_stage != CC_STATE_RACE) {
		resetState();
	}
	return true;
}

bool CreateCharacterView::msgUnfocus(const UnfocusMessage &msg) {
	return true;
}

void CreateCharacterView::timeout() {
}

bool CreateCharacterView::msgKeypress(const KeypressMessage &msg) {
	// Let active dialogs handle the keypress first (including ESC if appropriate)
	if (_stage == CC_STATE_ROLLSTATS || _stage == CC_STATE_SAVE
			|| _stage == CC_STATE_OVERWRITE) {
		// If the Yes/No prompt is active, route the key directly to it and consume
		if (_yesNoPrompt && _activeSubView == static_cast<Dialogs::Dialog *>(_yesNoPrompt)) {
			_yesNoPrompt->msgKeypress(msg);
			return true;
		}
	}
	// In all other cases, if we have an active subview (e.g., name input or menu),
	// forward the keypress to the concrete dialog instance.
	if (_activeSubView) {
		if (_activeSubView == static_cast<Dialogs::Dialog *>(_nameInput) && _nameInput) {
			static_cast<Dialogs::HorizontalInput *>(_nameInput)->msgKeypress(msg);
			return true;
		}
	}
	// Global immediate exit on Escape from any stage (except DONE which already returns)
	// This happens AFTER active dialogs have had their chance to handle the key
	if (msg.keycode == Common::KEYCODE_ESCAPE) {
		// Proactively reset internal state so that re-opening the view does not
		// reference stale dialogs or deleted objects.
		resetState();
		replaceView("Mainmenu");
		return true;
	}
	return View::msgKeypress(msg);
}

void CreateCharacterView::chooseRace() {
	if (_menuItems) { delete _menuItems; }
	_menuItems = new Goldbox::MenuItemList();
	// Race id 6 (half-orc) currently not playable -> exclude it
	static const int kRacesByNumber[] = {1, 2, 3, 4, 5, 7};
	const int *raceIndices = Goldbox::g_engine->profile().creationFlow().raceOrder;
	if (!raceIndices)
		raceIndices = kRacesByNumber;
	_indexMap.clear();
	for (int i = 0; i < 6; ++i)
		_indexMap.push_back(raceIndices[i]);
	Dialogs::VerticalMenu::fillMenuItemsFromYml(_menuItems, "stats.races", raceIndices, 6);
	buildAndShowMenu(VmInterface::getString("create.pickrace"));
}

void CreateCharacterView::chooseGender() {
	if (_menuItems) { delete _menuItems; }
	_menuItems = new Goldbox::MenuItemList();
	static const int genderIndices[] = {0, 1};
	_indexMap.clear();
	for (int i = 0; i < 2; ++i) _indexMap.push_back(genderIndices[i]);
	Dialogs::VerticalMenu::fillMenuItemsFromYml(_menuItems, "stats.gender", genderIndices, 2);
	buildAndShowMenu(VmInterface::getString("create.pickgender"));
}

void CreateCharacterView::chooseClass() {
	if (_menuItems) { delete _menuItems; }
	_menuItems = new Goldbox::MenuItemList();
	// Build class list filtered by race using Rules
	_indexMap.clear();
	Common::Array<int> allowed;
	uint8 raceId = 0;
	if (_newCharacter) raceId = _newCharacter->race; // already mapped
	const uint8 clsCount = Goldbox::Data::Rules::classEnumCount();
	for (int cid = 0; cid < clsCount; ++cid) {
		if (Goldbox::Data::Rules::isClassAllowed(raceId, (uint8)cid))
			allowed.push_back(cid);
	}
	if (allowed.empty()) {
		// Fallback: show all classes to avoid dead-end if tables are placeholders
		for (int cid = 0; cid < clsCount; ++cid) allowed.push_back(cid);
	}
	for (uint i = 0; i < allowed.size(); ++i) _indexMap.push_back(allowed[i]);
	// Prepare C-array for helper
	int *indices = nullptr;
	if (!allowed.empty()) {
		indices = new int[allowed.size()];
		for (uint i = 0; i < allowed.size(); ++i) indices[i] = allowed[i];
		Dialogs::VerticalMenu::fillMenuItemsFromYml(_menuItems, "stats.classes", indices, (int)allowed.size());
		delete[] indices;
	}
	buildAndShowMenu(VmInterface::getString("create.pickclass"));
}

void CreateCharacterView::chooseAlignment() {
	if (_menuItems) { delete _menuItems; }
	_menuItems = new Goldbox::MenuItemList();
	// Filter alignments based on selected class using Rules
	_indexMap.clear();
	Common::Array<int> allowed;
	uint8 classId = 0;
	if (_newCharacter) classId = _newCharacter->classType;
	const uint8 alignCount = Goldbox::Data::Rules::alignmentEnumCount();
	for (int aid = 0; aid < alignCount; ++aid) {
		if (Goldbox::Data::Rules::isAlignmentAllowed(classId, (uint8)aid))
			allowed.push_back(aid);
	}
	if (allowed.empty()) {
		for (int aid = 0; aid < alignCount; ++aid) allowed.push_back(aid);
	}
	for (uint i = 0; i < allowed.size(); ++i) _indexMap.push_back(allowed[i]);
	int *indices = nullptr;
	if (!allowed.empty()) {
		indices = new int[allowed.size()];
		for (uint i = 0; i < allowed.size(); ++i) indices[i] = allowed[i];
		Dialogs::VerticalMenu::fillMenuItemsFromYml(_menuItems, "stats.alignments", indices, (int)allowed.size());
		delete[] indices;
	}
	buildAndShowMenu(VmInterface::getString("create.pickalignment"));
}

void CreateCharacterView::showProfileDialog() {
	// Set the selected character so CharacterProfile can fetch it
	VmInterface::setSelectedCharacter(_newCharacter);
	if (_activeSubView == static_cast<Dialogs::Dialog *>(_profileDialog))
		setActiveSubView(nullptr);
	detachAndDelete(_profileDialog);
	_profileDialog = Classic::g_engine->createCharacterProfile("CharacterProfile");
	attachDialog(_profileDialog);
	_profileDialog->activate();
	// Do not attach input handlers here; profile is reused across stages.
}

void CreateCharacterView::attachKeepCharacterPrompt() {
	attachPrompt(VmInterface::getString(
		Goldbox::g_engine->profile().creationFlow().askReroll ? "create.reroll" : "create.keep"));
}

// Attach a Yes/No prompt under the profile and make it active
void CreateCharacterView::attachPrompt(const Common::String &text) {
	// Clean any previous prompt
	if (_activeSubView == _yesNoPrompt)
		setActiveSubView(nullptr);
	detachAndDelete(_yesNoPrompt);
	// All 5 fields must be given explicitly: default member initializer on
	// backgroundColor makes this a non-aggregate under C++11 aggregate rules.
	Dialogs::HorizontalYesNoConfig ynCfg { text, kMenuHeadColor, kMenuTextColor, kMenuSelectColor, 0 };
	_yesNoPrompt = new Dialogs::HorizontalYesNo("ProfileYN", ynCfg);
	if (_profileDialog)
		setDialogParent(_yesNoPrompt, _profileDialog);
	setActiveSubView(static_cast<Dialogs::Dialog *>(_yesNoPrompt));
}

void CreateCharacterView::chooseName() {
	attachNameInput(VmInterface::getString("create.name"), 15);
}

void CreateCharacterView::attachNameInput(const Common::String &prompt,
		uint8 maxLength) {
	using namespace Goldbox::Classic::Views::Dialogs;
	detachAndDelete(_nameInput);
	HorizontalInputConfig cfg { prompt, 13, maxLength };
	_nameInput = new HorizontalInput("NameInput", cfg);
	// Attach the input dialog under the profile dialog so the profile stays visible
	if (_profileDialog)
		setDialogParent(_nameInput, _profileDialog);
	setActiveSubView(static_cast<Dialogs::Dialog *>(_nameInput));
}

void CreateCharacterView::choosePortrait() {
	using namespace Goldbox::Classic::Views::Dialogs;
	// Portrait selection does not use the vertical menu; remove it from the hierarchy
	if (_activeSubView == static_cast<Dialogs::Dialog *>(_listmenu))
		setActiveSubView(nullptr);
	detachAndDelete(_listmenu);
	detachAndDelete(_portraitSelector);
	if (!_newCharacter)
		_newCharacter = Goldbox::g_engine->profile().createCharacter();
	_portraitSelector = new SetPortrait("SetPortrait", _newCharacter, _profileDialog);
	attachDialog(_portraitSelector);
	setActiveSubView(_portraitSelector);
}

void CreateCharacterView::chooseIcon() {
	using namespace Goldbox::Classic::Views::Dialogs;
	// Icon selection does not use the vertical menu or profile; remove them from the hierarchy
	if (_activeSubView == static_cast<Dialogs::Dialog *>(_listmenu))
		setActiveSubView(nullptr);
	detachAndDelete(_listmenu);
	detachAndDelete(_iconSelector);
	if (!_newCharacter)
		_newCharacter = Goldbox::g_engine->profile().createCharacter();
	_iconSelector = new SetIcon("SetIcon", _newCharacter);
	attachDialog(_iconSelector);
	setActiveSubView(_iconSelector);
}

void CreateCharacterView::buildAndShowMenu(const Common::String &topline) {
	_menuPromptOptions.clear();
	if (Goldbox::g_engine->profile().creationFlow().selectOption)
		_menuPromptOptions.push_back(VmInterface::getString("labels.select"));
	_menuPromptOptions.push_back(VmInterface::getString("labels.exit"));
    Dialogs::VerticalMenuConfig menuConfig = {
        "",                  // promptTxt
        &_menuPromptOptions, // promptOptions (pointer)
        _menuItems,          // menuItemList (initialized later)
		kMenuHeadColor,      // headColor
		kMenuTextColor,      // textColor
		kMenuSelectColor,    // selectColor
		kMenuLeft, kMenuTop, kMenuRight, kMenuBottom, // bounds
		topline,	         // title
        false                // addExit
    };
	if (_listmenu) {
		_listmenu->rebuild(_menuItems, topline);
		setActiveSubView(_listmenu);
		// Reused menu keeps _needsRedraw cleared; force repaint of the new list
		redraw();
	} else {
		_listmenu = new Dialogs::VerticalMenu("CreateCharMenu", menuConfig);
		attachDialog(_listmenu);
		setActiveSubView(_listmenu);
	}
}

void CreateCharacterView::initializeRollStatsOnce() {
	_newCharacter->rollCreation();
	_hasRolled = true;
}

void CreateCharacterView::setActiveSubView(Dialogs::Dialog *dlg) {
	switchActiveDialog(_activeSubView, dlg);
}

void CreateCharacterView::handleMenuResult(const MenuResultMessage &result) {
	short value = result._hasIntValue ? (short)result._intValue : 0;
	bool success = result._success;
	Common::KeyCode key = result._keyCode;

	if (_stage == CC_STATE_NAME &&
		result._success &&
		result._keyCode == Common::KEYCODE_RETURN &&
		result._hasStringValue) {
		_enteredName = result._stringValue;
		if (!_newCharacter)
			_newCharacter = Goldbox::g_engine->profile().createCharacter();
		_newCharacter->name = _enteredName;
		if (_profileDialog)
			_profileDialog->drawName();
		if (_activeSubView == static_cast<Dialogs::Dialog *>(_nameInput))
			setActiveSubView(nullptr);
		detachAndDelete(_nameInput);
		setStage(Goldbox::g_engine->profile().creationFlow().pickPortrait
			? CC_STATE_PORTRAIT : CC_STATE_ICON);
		return;
	}

	if (!success) {
		replaceView("Mainmenu");
		return;
	}

	switch (_stage) {
	case CC_STATE_RACE:
		if (key == Common::KEYCODE_ESCAPE || key == Common::KEYCODE_e) {
			resetState();
			replaceView("Mainmenu");
		} else if (isPickKey(key)) {
			if (!_newCharacter) _newCharacter = Goldbox::g_engine->profile().createCharacter();
			if (value >= 0 && value < (int)_indexMap.size()) {
				_newCharacter->race = (uint8)_indexMap[value];
				_newCharacter->applyCreationRace();
				nextStage();
			}
		}
		break;
	case CC_STATE_GENDER:
		if (key == Common::KEYCODE_ESCAPE || key == Common::KEYCODE_e) {
			resetState();
			replaceView("Mainmenu");
		} else if (isPickKey(key)) {
			if (!_newCharacter) _newCharacter = Goldbox::g_engine->profile().createCharacter();
			if (value >= 0 && value < (int)_indexMap.size()) {
				_newCharacter->gender = (Goldbox::Data::Gender)_indexMap[value];
				nextStage();
			}
		}
		break;
	case CC_STATE_CLASS:
		if (key == Common::KEYCODE_ESCAPE || key == Common::KEYCODE_e) {
			resetState();
			replaceView("Mainmenu");
		} else if (isPickKey(key)) {
			if (!_newCharacter) _newCharacter = Goldbox::g_engine->profile().createCharacter();
			if (value >= 0 && value < (int)_indexMap.size()) {
				_newCharacter->classType = (uint8)_indexMap[value];
				_newCharacter->applyCreationClass();
			}
			nextStage();
		}
		break;
	case CC_STATE_ALIGNMENT:
		if (key == Common::KEYCODE_ESCAPE || key == Common::KEYCODE_e) {
			resetState();
			replaceView("Mainmenu");
		} else if (isPickKey(key)) {
			if (!_newCharacter) _newCharacter = Goldbox::g_engine->profile().createCharacter();
			if (value >= 0 && value < (int)_indexMap.size()) {
				_newCharacter->alignment = (uint8)_indexMap[value];
				_hasRolled = false;
			}
			setAge();
			nextStage();
		}
		break;
	case CC_STATE_ROLLSTATS: {
		// "Keep this character?" (Pool) or "Reroll stats?" (Curse).
		const bool asksReroll = Goldbox::g_engine->profile().creationFlow().askReroll;
		const Common::KeyCode keepKey = asksReroll ? Common::KEYCODE_n : Common::KEYCODE_y;
		const Common::KeyCode rerollKey = asksReroll ? Common::KEYCODE_y : Common::KEYCODE_n;
		if (key == Common::KEYCODE_ESCAPE || key == Common::KEYCODE_e) {
			resetState();
			replaceView("Mainmenu");
		} else if (key == keepKey) {
			// Proceed to name input. Make sure we don't leave _activeSubView
			// pointing at the prompt which we are about to delete (avoid UAF).
			if (_activeSubView == _yesNoPrompt)
				setActiveSubView(nullptr);
			detachAndDelete(_yesNoPrompt);
			setStage(CC_STATE_NAME);
		} else if (key == rerollKey) {
			// Reroll while keeping the profile view active.
			if (_profileDialog)
				setActiveSubView(_profileDialog);
			_newCharacter->rollCreation();
			if (_profileDialog) {
				_profileDialog->redrawStats();
				_profileDialog->redrawValuables();
				_profileDialog->redrawCombat();
			}
			// After redraw, hand control back to Yes/No prompt for next decision
			if (_yesNoPrompt)
				setActiveSubView(static_cast<Dialogs::Dialog *>(_yesNoPrompt));
		}
		break;
	}
	case CC_STATE_NAME:
		if (key == Common::KEYCODE_ESCAPE) {
			resetState();
			replaceView("Mainmenu");
		} else if (key == Common::KEYCODE_RETURN) {
			Dialogs::HorizontalInput *hi = dynamic_cast<Dialogs::HorizontalInput *>(_nameInput);
			if (hi) {
				_enteredName = hi->getInput();
				if (!_newCharacter) {
					_newCharacter = Goldbox::g_engine->profile().createCharacter();
				}
				_newCharacter->name = _enteredName;
				if (_profileDialog) {
					_profileDialog->drawName();
				}
			}
			if (_activeSubView == static_cast<Dialogs::Dialog *>(_nameInput))
				setActiveSubView(nullptr);
			detachAndDelete(_nameInput);
			setStage(Goldbox::g_engine->profile().creationFlow().pickPortrait
				? CC_STATE_PORTRAIT : CC_STATE_ICON);
		}
		break;
	case CC_STATE_PORTRAIT:
		if (key == Common::KEYCODE_k) {
			if (_activeSubView == _portraitSelector)
				setActiveSubView(nullptr);
			detachAndDelete(_portraitSelector);
			setStage(CC_STATE_ICON);
		}
		break;
	case CC_STATE_ICON:
		if (key == Common::KEYCODE_ESCAPE) {
			resetState();
			replaceView("Mainmenu");
		} else if (success && key == Common::KEYCODE_y) {
			// Icon confirmed (Yes in SetIcon confirm dialog) - save and finish
			if (_activeSubView == _iconSelector)
				setActiveSubView(nullptr);
			detachAndDelete(_iconSelector);
			setStage(Goldbox::g_engine->profile().creationFlow().askSave
				? CC_STATE_SAVE : CC_STATE_DONE);
		}
		// No (KEYCODE_n) is handled inside SetIcon itself - returns to main menu
		break;
	case CC_STATE_SAVE:
		if (key == Common::KEYCODE_y) {
			if (_activeSubView == _yesNoPrompt)
				setActiveSubView(nullptr);
			detachAndDelete(_yesNoPrompt);
			setStage(fileNameTaken() ? CC_STATE_OVERWRITE : CC_STATE_DONE);
		} else if (key == Common::KEYCODE_n) {
			resetState();
			replaceView("Mainmenu");
		}
		break;
	case CC_STATE_OVERWRITE:
		if (key == Common::KEYCODE_y || key == Common::KEYCODE_n) {
			if (_activeSubView == _yesNoPrompt)
				setActiveSubView(nullptr);
			detachAndDelete(_yesNoPrompt);
			setStage(key == Common::KEYCODE_y ? CC_STATE_DONE : CC_STATE_RENAME);
		}
		break;
	case CC_STATE_RENAME: {
		Dialogs::HorizontalInput *input =
			dynamic_cast<Dialogs::HorizontalInput *>(_nameInput);
		if (!input)
			break;
		const Common::String newName = input->getInput();
		setActiveSubView(nullptr);
		detachAndDelete(_nameInput);
		if (key == Common::KEYCODE_RETURN && !newName.empty())
			_newCharacter->name = newName;
		setStage(fileNameTaken() ? CC_STATE_OVERWRITE : CC_STATE_DONE);
		break;
	}
	case CC_STATE_DONE:
		replaceView("Mainmenu");
		break;
	default:
		debug(4, "CreateCharacterView::handleMenuResult - unhandled stage %d", (int)_stage);
		break;
	}
}

bool CreateCharacterView::isPickKey(Common::KeyCode key) const {
	return key == Common::KEYCODE_RETURN || (key == Common::KEYCODE_s
		&& Goldbox::g_engine->profile().creationFlow().selectOption);
}

bool CreateCharacterView::fileNameTaken() const {
	return Goldbox::g_engine->profile().creationFlow().askOverwrite
		&& Classic::g_engine->rosterCharacterExists(_newCharacter->name);
}

void CreateCharacterView::resetState() {
	setActiveSubView(nullptr);
	// Delete subviews safely: detach from parent so redraw traversal doesn't
	// see freed memory.
	detachAndDelete(_profileDialog);
	detachAndDelete(_nameInput);
	detachAndDelete(_yesNoPrompt);
	detachAndDelete(_portraitSelector);
	detachAndDelete(_iconSelector);
	detachAndDelete(_listmenu);
	if (_menuItems) {
		delete _menuItems;
		_menuItems = nullptr;
	}
	// Reset character
	if (_newCharacter) { delete _newCharacter; }
	_newCharacter = Goldbox::g_engine->profile().createCharacter();
	_newCharacter->initializeNewCharacter();
	// Clear selections and flags
	_selectedRace = _selectedGender = _selectedClass = _selectedAlignment = -1;
	_enteredName.clear();
	_indexMap.clear();
	_hasRolled = false;
	_stage = CC_STATE_RACE;
	// Rebuild initial race menu
	if (_menuItems) { delete _menuItems; _menuItems = nullptr; }
	chooseRace();
}

void CreateCharacterView::saveCharacter() {
	if (!_newCharacter)
		return;

	Common::Path savePath = getLegacySavePath();
	if (savePath.empty()) {
		warning("Failed to resolve legacy save directory for character save");
		return;
	}

	_newCharacter->finishCreation();
	Classic::g_engine->saveNewCharacter(_newCharacter, savePath);
}

void CreateCharacterView::setAge() {
	if (!_newCharacter)
		return;
	_newCharacter->rollInitialAge();
}

} // namespace Views
} // namespace Classic
} // namespace Goldbox
