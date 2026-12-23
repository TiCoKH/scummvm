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

#include "goldbox/classic/views/dialogs/set_icon.h"
#include "common/util.h"
#include "goldbox/gfx/backend/gfx_backend.h"
#include "goldbox/events.h"
#include "goldbox/gfx/icon.h"
#include "goldbox/gfx/icon_manager.h"
#include "goldbox/vm_interface.h"

namespace Goldbox {
namespace Classic {
namespace Views {
namespace Dialogs {

using Common::String;
using Common::KeyCode;
using Common::Array;
using Goldbox::Data::ADnDCharacter;
using Goldbox::Gfx::Icon;
using Goldbox::Gfx::IconManager;
using Goldbox::Gfx::ICON_KIND_SPRITE;
using Goldbox::Gfx::SLOT_SELECTFRAME;
using Goldbox::Gfx::SLOT_OVERLAY_BUFFER;
using Goldbox::Gfx::SLOT_RESERVED_START;
using Goldbox::Gfx::SLOT_EDITOR_WORKING;

static Common::Array<String> tokenizeString(const Common::String &str) {
    Common::Array<String> labels;
    Common::StringTokenizer tok(str, " ");
    while (!tok.empty())
        labels.push_back(tok.nextToken());
    return labels;
}

SetIcon::SetIcon(const String &name, ADnDCharacter *pc)
    : Dialog(name), _pc(pc) {
    setMouseOwner(true);
    if (_pc) {
        _pc->prepareIcon();
        _backupIconData = _pc->iconData;

        // Load selection frame from COMSPR (block 25 = ready, block 153 = action)
        IconManager *mgr = VmInterface::getIconManager();
        if (mgr) {
            mgr->loadIcon(SLOT_SELECTFRAME, ICON_KIND_SPRITE, 25);
            // Publish initial previews into the global IconManager
            syncIconManagerSlots();
        }
    }

    // Initialize stage-based menu flow
    setStage(ICON_STATE_MAIN_MENU);
}

SetIcon::~SetIcon() {
    if (_menu) {
        _menu->setParent(nullptr);
        delete _menu;
        _menu = nullptr;
    }
    if (_yesNoPrompt) {
        _yesNoPrompt->setParent(nullptr);
        delete _yesNoPrompt;
        _yesNoPrompt = nullptr;
    }
}

uint8 SetIcon::getLowNibble(uint8 byte) const {
    return byte & 0x0F;
}

uint8 SetIcon::getHighNibble(uint8 byte) const {
    return (byte >> 4) & 0x0F;
}

uint8 SetIcon::setLowNibble(uint8 byte, uint8 nibble) const {
    return (byte & 0xF0) | (nibble & 0x0F);
}

uint8 SetIcon::setHighNibble(uint8 byte, uint8 nibble) const {
    return (byte & 0x0F) | ((nibble & 0x0F) << 4);
}

uint8 SetIcon::incrementNibble(uint8 value) {
    return (value + 1) % 16;
}

uint8 SetIcon::decrementNibble(uint8 value) {
    return (value == 0) ? 15 : (value - 1);
}

void SetIcon::cycleColorIndex(uint8 *colorPtr, uint8 maxValue, bool increment) {
    if (!colorPtr)
        return;

    if (increment) {
        *colorPtr = (*colorPtr >= maxValue) ? 0 : (*colorPtr + 1);
    } else {
        *colorPtr = (*colorPtr == 0) ? maxValue : (*colorPtr - 1);
    }
}

uint8 SetIcon::packSubpartColor(SubPartIndex index) const {
    if (!_pc)
        return 0;

    switch (index) {
    case SUBPART_BODY:
        return static_cast<uint8>((_pc->iconData.iconColorBody2 << 4) | (_pc->iconData.iconColorBody1 & 0x0F));
    case SUBPART_ARMS:
        return static_cast<uint8>((_pc->iconData.iconColorArm2 << 4) | (_pc->iconData.iconColorArm1 & 0x0F));
    case SUBPART_LEGS:
        return static_cast<uint8>((_pc->iconData.iconColorLeg2 << 4) | (_pc->iconData.iconColorLeg1 & 0x0F));
    case SUBPART_HEAD_FACE:
        return static_cast<uint8>((_pc->iconData.iconColorFace << 4) | (_pc->iconData.iconColorHair & 0x0F));
    case SUBPART_SHIELD:
        return static_cast<uint8>((_pc->iconData.iconColorShield2 << 4) | (_pc->iconData.iconColorShield1 & 0x0F));
    case SUBPART_WEAPON:
        return static_cast<uint8>((_pc->iconData.iconColorWeapon2 << 4) | (_pc->iconData.iconColorWeapon1 & 0x0F));
    default:
        return 0;
    }
}

void SetIcon::applySubpartColor(SubPartIndex index, uint8 value) {
    if (!_pc)
        return;

    switch (index) {
    case SUBPART_BODY:
        _pc->iconData.setBodyColor(value);
        break;
    case SUBPART_ARMS:
        _pc->iconData.setArmColor(value);
        break;
    case SUBPART_LEGS:
        _pc->iconData.setLegColor(value);
        break;
    case SUBPART_HEAD_FACE:
        _pc->iconData.setHairFaceColor(value);
        break;
    case SUBPART_SHIELD:
        _pc->iconData.setShieldColor(value);
        break;
    case SUBPART_WEAPON:
        _pc->iconData.setWeaponColor(value);
        break;
    default:
        break;
    }
}

void SetIcon::nextStage() {
    setStage(static_cast<IconMenuState>(_stage + 1));
}

void SetIcon::setStage(IconMenuState stage) {
    _stage = stage;

    switch (_stage) {
    case ICON_STATE_MAIN_MENU:
        _menuItems.items.clear();
        {
            Common::Array<String> labels = VmInterface::getStringTokens("iconmenu.1");
            _menuItems.generateMenuItems(labels, true);
            // color-1 -> '1', color-2 -> '2'; "1st-color" has its digit first.
            for (uint i = 1; i <= 2 && i < labels.size(); ++i) {
                if (!Common::isDigit(labels[i][0]))
                    _menuItems.setShortcutToLast(i);
            }
        }
        buildAndShowMenu("");
        break;
    case ICON_STATE_MAJOR_PART:
        _menuItems.items.clear();
        {
            Common::Array<String> labels = VmInterface::getStringTokens("iconmenu.2");
            _menuItems.generateMenuItems(labels, true);
        }
        buildAndShowMenu("");
        break;
    case ICON_STATE_SUB_PART:
        setMenuStage(ICON_STATE_SUB_PART);
        break;
    case ICON_STATE_SIZE_SELECT:
        buildSizeMenu(true);
        break;
    case ICON_PARTS_ADJUSTMENT:
        _menuItems.items.clear();
        {
            Common::Array<String> labels = VmInterface::getStringTokens("iconmenu.5");
            _menuItems.generateMenuItems(labels, true);
        }
        buildAndShowMenu("");
        break;
    case ICON_COLORS_ADJUSTMENT:
        // Save original color before allowing adjustments
        _originalColorByte = packSubpartColor(static_cast<SubPartIndex>(_selectedSubPart));
        _menuItems.items.clear();
        {
            Common::Array<String> labels = VmInterface::getStringTokens("iconmenu.5");
            _menuItems.generateMenuItems(labels, true);
        }
        buildAndShowMenu("");
        break;
    case ICON_STATE_CONFIRM:
        // Clean up menu and create HorizontalYesNo dialog
        if (_menu) {
            _menu->setParent(nullptr);
            delete _menu;
            _menu = nullptr;
        }
        if (_yesNoPrompt) {
            _yesNoPrompt->setParent(nullptr);
            delete _yesNoPrompt;
            _yesNoPrompt = nullptr;
        }
        {
            HorizontalYesNoConfig ynCfg { VmInterface::getString("icon.ok"), kPromptColor, kTextColor, kSelectColor, ::Goldbox::Gfx::combatBackgroundColor() };
            _yesNoPrompt = new HorizontalYesNo(getName() + "_Confirm", ynCfg);
            _yesNoPrompt->setParent(this);
            _yesNoPrompt->activate();
        }
        break;
    }
}

void SetIcon::buildSizeMenu(bool saveInitialSize) {
    if (!_pc)
        return;

    if (saveInitialSize) {
        _initialSizeByte = _pc->iconData.bodyType;
        _hasInitialSize = true;
    }

    _menuItems.items.clear();
    {
        // iconmenu.4 = "Keep Exit", prepend size toggle option
        Common::Array<String> labels;
        labels.push_back(VmInterface::getString((_pc->iconData.bodyType == 2) ? "labels.small" : "labels.large"));
        Common::Array<String> tail = VmInterface::getStringTokens("iconmenu.4");
        for (uint i = 0; i < tail.size(); ++i)
            labels.push_back(tail[i]);
        _menuItems.generateMenuItems(labels, true);
    }
    buildAndShowMenu("");
}

Common::String SetIcon::getSubPartLabel(int index) const {
    // Dynamically choose 'Hair' or 'Face' based on _colorAdjustMode
    switch (index) {
    case SUBPART_BODY:
        return VmInterface::getString("labels.body");
    case SUBPART_ARMS:
        return VmInterface::getString("labels.arm");
    case SUBPART_LEGS:
        return VmInterface::getString("labels.leg");
    case SUBPART_HEAD_FACE:
        // Dynamic: show Hair for color-1, Face for color-2
        return VmInterface::getString((_colorAdjustMode == 0) ? "labels.hair" : "labels.face");
    case SUBPART_SHIELD:
        return VmInterface::getString("labels.shield");
    case SUBPART_WEAPON:
        return VmInterface::getString("labels.weapon");
    default:
        return "";
    }
}

void SetIcon::buildAndShowMenu(const Common::String &prompt) {
    if (_menu) {
        _menu->setParent(nullptr);
        delete _menu;
        _menu = nullptr;
    }
    if (_yesNoPrompt) {
        _yesNoPrompt->setParent(nullptr);
        delete _yesNoPrompt;
        _yesNoPrompt = nullptr;
    }

    HorizontalMenuConfig cfg = {
        prompt,
        &_menuItems,
        kTextColor,
        kSelectColor,
        kPromptColor,
        false,
		true,
        ::Goldbox::Gfx::combatBackgroundColor(),
        false
    };

    _menu = new HorizontalMenu(getName() + "_Menu", cfg);
    _menu->setParent(this);
    _menu->activate();
}

void SetIcon::setMenuStage(IconMenuState stage) {
    if (stage == ICON_STATE_SUB_PART) {
        if (_menu) {
            _menu->setParent(nullptr);
            delete _menu;
            _menu = nullptr;
        }

        _menuItems.items.clear();
        _indexMap.clear();

        // iconmenu.3 = "Weapon Body xxxx Shield Arm Leg Exit"
        // Replace "xxxx" with dynamic Hair/Face label
        Common::String menuStr = VmInterface::getString("iconmenu.3");
        Common::String dynLabel = getSubPartLabel(SUBPART_HEAD_FACE);
        // Replace placeholder with actual label
        Common::String::size_type pos = menuStr.find("xxxx");
        if (pos != Common::String::npos) {
            menuStr = Common::String(menuStr.c_str(), pos) +
                      dynLabel +
                      Common::String(menuStr.c_str() + pos + 4);
        }

        Common::Array<String> labels = tokenizeString(menuStr);
        _menuItems.generateMenuItems(labels, true);

        // Map menu indices to SubPartIndex (order matches iconmenu.3)
        _indexMap.push_back(SUBPART_WEAPON);
        _indexMap.push_back(SUBPART_BODY);
        _indexMap.push_back(SUBPART_HEAD_FACE);
        _indexMap.push_back(SUBPART_SHIELD);
        _indexMap.push_back(SUBPART_ARMS);
        _indexMap.push_back(SUBPART_LEGS);

        HorizontalMenuConfig cfg = {
            "",
            &_menuItems,
            kTextColor,
            kSelectColor,
            kPromptColor,
            false,
			true,
            ::Goldbox::Gfx::combatBackgroundColor(),
            false
        };

        _menu = new HorizontalMenu(getName() + "_SubPart", cfg);
        _menu->setParent(this);
        _menu->activate();
    }
}

void SetIcon::commitChanges() {
    // Update backup to current state
    _backupIconData = _pc->iconData;
    // Sync committed previews into global IconManager
    syncIconManagerSlots();
}

void SetIcon::revertChanges() {
    // Restore icon data from backup
    _pc->iconData = _backupIconData;
    // Reflect reverted state in IconManager
    syncIconManagerSlots();
}

void SetIcon::rebuildNewIcon() {
    // Sync updated previews into global IconManager
    syncIconManagerSlots();
}

// Icon manipulation methods
void SetIcon::cycleHead(bool forward) {
    if (!_pc)
        return;
    if (forward) {
        _pc->iconData.iconHead = Icon::nextHead(_pc->iconData.iconHead);
    } else {
        _pc->iconData.iconHead = Icon::prevHead(_pc->iconData.iconHead);
    }
}

void SetIcon::cycleBody(bool forward) {
    if (!_pc)
        return;
    if (forward) {
        _pc->iconData.iconBody = Icon::nextBody(_pc->iconData.iconBody);
    } else {
        _pc->iconData.iconBody = Icon::prevBody(_pc->iconData.iconBody);
    }
}

void SetIcon::applySpeckle() {
    if (!_pc)
        return;
    // Placeholder: would apply speckle pattern variations
}

void SetIcon::rebuildAllIcons() {
    if (!_pc)
        return;
    syncIconManagerSlots();
}

void SetIcon::syncIconManagerSlots() {
    IconManager *mgr = VmInterface::getIconManager();
    if (!mgr || !_pc)
        return;
    debug(8, "SetIcon::syncIconManagerSlots: backup size=%u head=%u body=%u | working size=%u head=%u body=%u",
          (unsigned)_backupIconData.bodyType,
          (unsigned)_backupIconData.iconHead,
          (unsigned)_backupIconData.iconBody,
          (unsigned)_pc->iconData.bodyType,
          (unsigned)_pc->iconData.iconHead,
          (unsigned)_pc->iconData.iconBody);
    // Publish icons via IconManager
    mgr->loadIcon(SLOT_OVERLAY_BUFFER, _backupIconData, false);
    mgr->loadIcon(SLOT_RESERVED_START, _backupIconData, true);
    mgr->loadIcon(SLOT_EDITOR_WORKING, _pc->iconData, false);
    mgr->loadIcon(static_cast<uint8>(SLOT_RESERVED_START + 1), _pc->iconData, true);
}

void SetIcon::drawIconPair(int x, int y, uint8 slotId) {
    Surface s = getSurface();
    IconManager *mgr = VmInterface::getIconManager();
    if (!mgr)
        return;
    mgr->drawAtPos(&s, x, y, 0, 0, SLOT_SELECTFRAME);
    mgr->drawAtPos(&s, x + 3, y, 0,
        ::Goldbox::g_engine->getGfx().iconEditorActionCursorFrame(), SLOT_SELECTFRAME);
    mgr->drawAtPos(&s, x, y, 0, 0, slotId);
    mgr->drawAtPos(&s, x + 3, y, 0, 1, slotId);
}

bool SetIcon::msgKeypress(const KeypressMessage &msg) {
    if (_menu) {
        return _menu->msgKeypress(msg);
    }
    if (_yesNoPrompt) {
        return _yesNoPrompt->msgKeypress(msg);
    }

    return true;
}

bool SetIcon::msgMouseDown(const MouseDownMessage &msg) {
    if (_menu)
        return _menu->send(msg);
    return _yesNoPrompt && _yesNoPrompt->send(msg);
}

bool SetIcon::msgMouseUp(const MouseUpMessage &msg) {
    if (_menu)
        return _menu->send(msg);
    return _yesNoPrompt && _yesNoPrompt->send(msg);
}

void SetIcon::draw() {
    // CustomizeIcon: the character creation palette.
    ::Goldbox::Gfx::GfxBackend &gfx = ::Goldbox::g_engine->getGfx();
    if (_savedPaletteMode < 0)
        _savedPaletteMode = gfx.paletteMode();
    gfx.setPaletteMode(::Goldbox::Gfx::GfxBackend::kPaletteCharacter);
    drawEditorText();
    drawEditorIcons();
}

void SetIcon::restorePalette() {
    if (_savedPaletteMode < 0)
        return;
    ::Goldbox::g_engine->getGfx().setPaletteMode(
        static_cast< ::Goldbox::Gfx::GfxBackend::PaletteMode>(_savedPaletteMode));
    _savedPaletteMode = -1;
}

void SetIcon::drawEditorText() {
    Surface s = getSurface();
    s.clearBox(0, 0, 40, 25, ::Goldbox::Gfx::combatBackgroundColor());
    drawFrame(Common::Rect(kWindowLeft - 1, kWindowTop - 1, kWindowRight + 1, kWindowBottom + 1), ::Goldbox::Gfx::combatBackgroundColor());
    s.clearBox(kWindowLeft, kWindowTop, kWindowRight, kWindowBottom, ::Goldbox::Gfx::combatBackgroundColor());

    // Static labels and layout
	s.writeStringC(8, 6, 15, VmInterface::getString("icon.old"));
	s.writeStringC(3, 10, 15, VmInterface::getString("icon.readyaction"));
	s.writeStringC(8, 12, 15, VmInterface::getString("icon.new"));
	s.writeStringC(3, 16, 15, VmInterface::getString("icon.readyaction"));
}

void SetIcon::drawEditorIcons() {
    // Draw icons using drawIconPair helper
    // OLD ICON: Committed state
    drawIconPair(1, 2, SLOT_OVERLAY_BUFFER);

    // NEW ICON: Working edits
    drawIconPair(1, 4, SLOT_EDITOR_WORKING);

    // Dynamic content: menus and dialogs. drawEditorText cleared the whole
    // screen, so the prompt line must be repainted every time.
    if (_menu) {
        _menu->setRedraw();
        _menu->draw();
    }
    if (_yesNoPrompt) {
        _yesNoPrompt->setRedraw();
        _yesNoPrompt->draw();
    }
}

void SetIcon::redrawWorkingIcons() {
    Surface s = getSurface();
    // Clear only the "new" icon region.
    // Icon coords (1,4) and (4,4) map to char coords:
    // charX = iconX * 3 + 1, charY = iconY * 3 + 1. Each icon spans 3 chars.
    // First icon: x 4..6, second icon: x 13..15, y 13..15.
    s.clearBox(4, 13, 15, 15, ::Goldbox::Gfx::combatBackgroundColor());
    drawIconPair(1, 4, SLOT_EDITOR_WORKING);
}

void SetIcon::handleMenuResult(const MenuResultMessage &result) {
	bool success = result._success;
	Common::KeyCode key = result._keyCode;
	short value = result._hasIntValue ? (short)result._intValue : 0;
    if (!success) {
        // Cancel pressed - revert changes
        revertChanges();
        restorePalette();
        if (_parent) {
			g_events->postMenuResult(_parent->getName(), false,
				key, value, Common::String(), true, false);
        }
        return;
    }

    switch (_stage) {
    case ICON_STATE_MAIN_MENU: {
        // "Parts color-1 color-2 Size Exit"
        switch (key) {
        case Common::KEYCODE_p:
            // Enter major part selection
            setStage(ICON_STATE_MAJOR_PART);
            break;
        case Common::KEYCODE_c: {
            // Disambiguate color-1 vs color-2 by current selection index
            int sel = _menuItems.currentSelection;
            if (sel == 1) {
                _colorAdjustMode = 0;
                setStage(ICON_STATE_SUB_PART);
            } else if (sel == 2) {
                _colorAdjustMode = 1;
                setStage(ICON_STATE_SUB_PART);
            }
            break;
        }
        case Common::KEYCODE_1:
            // Color-1 (Hair/Shield1/etc)
            _colorAdjustMode = 0;
            setStage(ICON_STATE_SUB_PART);
            break;
        case Common::KEYCODE_2:
            // Color-2 (Face/Shield2/etc)
            _colorAdjustMode = 1;
            setStage(ICON_STATE_SUB_PART);
            break;
        case Common::KEYCODE_s:
            // Size menu
            setStage(ICON_STATE_SIZE_SELECT);
            break;
        case Common::KEYCODE_e:
            // Exit - go to confirmation first
            setStage(ICON_STATE_CONFIRM);
            break;
        default: {
            // Fallback: use selection index to resolve color items
            int sel = _menuItems.currentSelection;
            if (sel == 1) {
                _colorAdjustMode = 0;
                setStage(ICON_STATE_SUB_PART);
            } else if (sel == 2) {
                _colorAdjustMode = 1;
                setStage(ICON_STATE_SUB_PART);
            }
            break;
        }
        }
        break;
    }

    case ICON_STATE_MAJOR_PART: {
        // "Head Weapon Exit"
        switch (key) {
        case Common::KEYCODE_h:
            _selectedMajorPart = 0;
            setStage(ICON_PARTS_ADJUSTMENT);
            break;
        case Common::KEYCODE_w:
            _selectedMajorPart = 1;
            setStage(ICON_PARTS_ADJUSTMENT);
            break;
        case Common::KEYCODE_e:
            setStage(ICON_STATE_MAIN_MENU);
            break;
        }
        break;
    }

    case ICON_STATE_SUB_PART: {
        // Dynamic sub-part menu
        switch (key) {
        case Common::KEYCODE_b:
            _selectedSubPart = SUBPART_BODY;
            break;
        case Common::KEYCODE_a:
            _selectedSubPart = SUBPART_ARMS;
            break;
        case Common::KEYCODE_l:
            _selectedSubPart = SUBPART_LEGS;
            break;
        case Common::KEYCODE_h:
        case Common::KEYCODE_f:
            _selectedSubPart = SUBPART_HEAD_FACE;
            break;
        case Common::KEYCODE_s:
            _selectedSubPart = SUBPART_SHIELD;
            break;
        case Common::KEYCODE_w:
            _selectedSubPart = SUBPART_WEAPON;
            break;
        case Common::KEYCODE_e:
            setStage(ICON_STATE_MAIN_MENU);
            return;
        }

        // Enter color adjustment stage for this sub-part
        setStage(ICON_COLORS_ADJUSTMENT);
        break;
    }

    case ICON_STATE_SIZE_SELECT: {
        // "(Large|Small) Keep Exit"
        switch (key) {
        case Common::KEYCODE_l:
            // Set large, redraw, and regenerate first option to opposite.
            _pc->iconData.bodyType = 2;
            rebuildNewIcon();
            redrawWorkingIcons();
            buildSizeMenu(false);
            break;
        case Common::KEYCODE_s:
            // Set small, redraw, and regenerate first option to opposite.
            _pc->iconData.bodyType = 1;
            rebuildNewIcon();
            redrawWorkingIcons();
            buildSizeMenu(false);
            break;
        case Common::KEYCODE_k:
            // Keep current working size.
            _hasInitialSize = false;
            setStage(ICON_STATE_MAIN_MENU);
            break;
        case Common::KEYCODE_e:
            // Exit without keeping size changes made in this stage.
            if (_hasInitialSize) {
                _pc->iconData.bodyType = _initialSizeByte;
                rebuildNewIcon();
                redrawWorkingIcons();
            }
            _hasInitialSize = false;
            setStage(ICON_STATE_MAIN_MENU);
            break;
        }
        break;
    }

    case ICON_PARTS_ADJUSTMENT: {
        // "Next Prev Keep Exit" - for head/weapon parts
        switch (key) {
        case Common::KEYCODE_n:
            // Cycle part forward
            if (_selectedMajorPart == 0) {
                cycleHead(true);
            } else {
                cycleBody(true);
            }
            rebuildNewIcon();
            redrawWorkingIcons();
            break;
        case Common::KEYCODE_p:
            // Cycle part backward
            if (_selectedMajorPart == 0) {
                cycleHead(false);
            } else {
                cycleBody(false);
            }
            rebuildNewIcon();
            redrawWorkingIcons();
            break;
        case Common::KEYCODE_k:
            // Keep selection and return to major part menu
            setStage(ICON_STATE_MAJOR_PART);
            break;
        case Common::KEYCODE_e:
            // Exit adjustment and return to main menu
            setStage(ICON_STATE_MAIN_MENU);
            break;
        }
        break;
    }

    case ICON_COLORS_ADJUSTMENT: {
        // "Next Prev Keep Exit" - for color values
        switch (key) {
        case Common::KEYCODE_n: {
            // Adjust color nibbles forward
            uint8 colorByte = packSubpartColor(static_cast<SubPartIndex>(_selectedSubPart));
            uint8 nibbleVal;
            if (_colorAdjustMode == 0) {
                // color-1 -> low nibble
                nibbleVal = getLowNibble(colorByte);
                nibbleVal = incrementNibble(nibbleVal);
                colorByte = setLowNibble(colorByte, nibbleVal);
            } else {
                // color-2 -> high nibble
                nibbleVal = getHighNibble(colorByte);
                nibbleVal = incrementNibble(nibbleVal);
                colorByte = setHighNibble(colorByte, nibbleVal);
            }
            applySubpartColor(static_cast<SubPartIndex>(_selectedSubPart), colorByte);
            rebuildNewIcon();
            redrawWorkingIcons();
            break;
        }
        case Common::KEYCODE_p: {
            // Adjust color nibbles backward
            uint8 colorByte = packSubpartColor(static_cast<SubPartIndex>(_selectedSubPart));
            uint8 nibbleVal;
            if (_colorAdjustMode == 0) {
                // color-1 -> low nibble
                nibbleVal = getLowNibble(colorByte);
                nibbleVal = decrementNibble(nibbleVal);
                colorByte = setLowNibble(colorByte, nibbleVal);
            } else {
                // color-2 -> high nibble
                nibbleVal = getHighNibble(colorByte);
                nibbleVal = decrementNibble(nibbleVal);
                colorByte = setHighNibble(colorByte, nibbleVal);
            }
            applySubpartColor(static_cast<SubPartIndex>(_selectedSubPart), colorByte);
            rebuildNewIcon();
            redrawWorkingIcons();
            break;
        }
        case Common::KEYCODE_k:
            // Keep selection and return to sub-part menu
            setStage(ICON_STATE_SUB_PART);
            break;
        case Common::KEYCODE_e:
            // Exit adjustment - restore original color and return to sub-part menu
            applySubpartColor(static_cast<SubPartIndex>(_selectedSubPart), _originalColorByte);
            rebuildNewIcon();
            redrawWorkingIcons();
            setStage(ICON_STATE_SUB_PART);
            break;
        }
        break;
    }

    case ICON_STATE_CONFIRM: {
        // HorizontalYesNo: Yes = commit and exit, No = go back to main menu
        if (key == Common::KEYCODE_y || (success && value == 1)) {
            commitChanges();
            restorePalette();
            if (_parent)
				g_events->postMenuResult(_parent->getName(), true,
					key, 1, Common::String(), true, false);
        } else {
            setStage(ICON_STATE_MAIN_MENU);
        }
        break;
    }

    default:
        break;
    }
}

} // namespace Dialogs
} // namespace Views
} // namespace Classic
} // namespace Goldbox

