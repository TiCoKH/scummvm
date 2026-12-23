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
#include "goldbox/classic/classic_engine.h"
#include "goldbox/data/adnd_character.h"
#include "goldbox/game_profile.h"
#include "goldbox/gfx/backend/gfx_backend.h"
#include "goldbox/classic/training_rules.h"
#include "goldbox/classic/views/dialogs/horizontal_menu.h"
#include "goldbox/classic/views/mainmenu_view.h"

namespace Goldbox {
namespace Classic {
namespace Views {

using Common::String;
using Common::Array;

namespace {

static bool hasPartyMembers() {
    Common::List<Goldbox::Data::PlayerCharacter *> *party =
        Goldbox::VmInterface::getParty();
    return party && party->size() > 0;
}

class EngineDice : public TrainingRules::RngSource {
public:
    int rollDice(int number, int sides) override {
        return VmInterface::rollDice(number, sides);
    }
};

} // anonymous namespace

MainmenuView::MainmenuView() : View("Mainmenu") {
    Array<String> menuOptions;

    const Common::Array<String> shortcuts = VmInterface::getStringTokens("mainmenu.0");
    for (uint i = 0; i < shortcuts.size(); ++i) {
        const String descriptionKey = "mainmenu." + shortcuts[i];
        const String description = VmInterface::getString(descriptionKey);
        menuOptions.push_back(description);
    }
    _menuItemList.generateMenuItems(menuOptions, true);
    setCommandActive(kPartyCreate, true);
    setCommandActive(kPartyExit, true);
    _isList = Classic::g_engine && Classic::g_engine->profile().partyMenuIsList();

    _partyList = new Dialogs::PartyList();
    _partyList->deactivate();
    _partyList->setParent(nullptr);

    _loadSaveDialog = new Dialogs::LoadSaveDialog("LoadSaveDialog");
    _loadSaveDialog->deactivate();
    _loadSaveDialog->setParent(nullptr);

    Dialogs::HorizontalYesNoConfig exitCfg = { VmInterface::getString("prompts.quitdos"),
        (uint8)(_isList ? 14 : 13), 10, 15, 0 };
    _exitConfirmDialog = new Dialogs::HorizontalYesNo("MainmenuExitConfirm", exitCfg);
    _exitConfirmDialog->deactivate();
    _exitConfirmDialog->setParent(nullptr);

    Dialogs::HorizontalYesNoConfig trainCfg = { VmInterface::getString("training.confirm"), 13, 10, 15, 0 };
    _trainConfirmDialog = new Dialogs::HorizontalYesNo("MainmenuTrainConfirm", trainCfg);
    _trainConfirmDialog->deactivate();
    _trainConfirmDialog->setParent(nullptr);

    _learnSpellMenu = new Dialogs::SpellsMenu("MainmenuLearnSpell");
    _learnSpellMenu->configure(Dialogs::SpellsMenu::SL_TO_CHOOSE_FROM,
        Dialogs::SpellsMenu::SA_LEARN);
    _learnSpellMenu->deactivate();
    _learnSpellMenu->setParent(nullptr);

    if (!_isList)
        return;
    Dialogs::PartySelectorConfig pickCfg;
    pickCfg.promptText = VmInterface::getString("partymenu.pick");
    _memberPicker = new Dialogs::PartySelector("MainmenuPickMember", pickCfg);
    _memberPicker->deactivate();
    _memberPicker->setParent(nullptr);

    Dialogs::HorizontalYesNoConfig questionCfg = { String(), 14, 10, 15, 0 };
    _questionDialog = new Dialogs::HorizontalYesNo("MainmenuQuestion", questionCfg);
    _questionDialog->deactivate();
    _questionDialog->setParent(nullptr);

    Dialogs::HorizontalInputConfig nameCfg = { VmInterface::getString("create.newfile"), 13, 8 };
    _fileNameInput = new Dialogs::HorizontalInput("MainmenuNewFile", nameCfg);
    _fileNameInput->deactivate();
    _fileNameInput->setParent(nullptr);
}

MainmenuView::~MainmenuView() {
    if (_activeSubView) {
        _activeSubView->deactivate();
        _activeSubView->setParent(nullptr);
        _activeSubView = nullptr;
    }
    if (_partyList) {
        delete _partyList;
        _partyList = nullptr;
    }
    if (_loadSaveDialog) {
        delete _loadSaveDialog;
        _loadSaveDialog = nullptr;
    }
    if (_exitConfirmDialog) {
        delete _exitConfirmDialog;
        _exitConfirmDialog = nullptr;
    }
    delete _trainConfirmDialog;
    _trainConfirmDialog = nullptr;
    delete _learnSpellMenu;
    _learnSpellMenu = nullptr;
    delete _memberPicker;
    _memberPicker = nullptr;
    delete _questionDialog;
    _questionDialog = nullptr;
    delete _fileNameInput;
    _fileNameInput = nullptr;
}

bool MainmenuView::msgFocus(const FocusMessage &msg) {
    View::msgFocus(msg);
    refreshPartyState();
    return true;
}

bool MainmenuView::msgUnfocus(const UnfocusMessage &msg) {
    return true;
}

void MainmenuView::refreshPartyState() {
    _party = Goldbox::VmInterface::getParty();
    updateMenuState();
    if (_partyList) {
        if (_party && _party->size() > 0) {
            _partyList->activate();
        } else {
            _partyList->deactivate();
        }
    }
}

void MainmenuView::draw() {
    Surface s = getSurface();

    drawWindow(1, 1, 38, 22);
    if (_state == MM_STATE_TRAIN_CONFIRM) {
        drawTrainingPage();
    } else if (_partyList && _partyList->isActive()) {
        _partyList->draw();
    }
    drawMenu();
    drawPrompt();
    if (_activeSubView && _activeSubView->isActive())
        _activeSubView->draw();
}

bool MainmenuView::msgKeypress(const KeypressMessage &msg) {
    if (!_message.empty()) {
        _message.clear();
        redraw();
    }

    // Keep active dialog pointer in sync.
    if (_activeSubView && !_activeSubView->isActive()) {
        if (_state == MM_STATE_EXIT_CONFIRM)
            _state = MM_STATE_NORMAL;
        _activeSubView = nullptr;
    }

    // Forward to active dialog first.
    if (_activeSubView) {
        // In EXIT_SAVE state, ESC on load/save dialog means quit without saving.
        if (_state == MM_STATE_EXIT_SAVE && _activeSubView == _loadSaveDialog &&
                msg.keycode == Common::KEYCODE_ESCAPE) {
            setActiveSubView(nullptr);
            _state = MM_STATE_NORMAL;
            requestQuit();
            return true;
        }

        // Ignore repeated 'E' while exit confirm is open.
        if (_activeSubView == _exitConfirmDialog &&
                (msg.keycode == Common::KEYCODE_e ||
                 msg.ascii == 'e' || msg.ascii == 'E')) {
            return true;
        }

        const bool handled = _activeSubView->send(msg);
        if (handled)
            return true;
    }

    if (_isList) {
        listKeypress(msg);
        return true;
    }

    if (_partyList && _partyList->isActive() && _partyList->send(msg))
        return true;

    // Keep command availability in sync with runtime state.
    _party = Goldbox::VmInterface::getParty();
    updateMenuState();

    runCommand(msg.keycode);
    return true;
}

void MainmenuView::runCommand(Common::KeyCode key) {
    switch (key) {
        case Common::KEYCODE_c:
            if (isCommandActive(kPartyCreate))
                replaceView("CreatCharacter");
            break;
        case Common::KEYCODE_d:
            if (isCommandActive(kPartyDrop)) {
                // DROP: distinct roster workflow. Routes through the shared
                // active-party removal ownership op, which updates
                // selection + counts atomically. The disk-character
                // distinction between DROP and REMOVE is OPEN (see
                // training_rules.cpp); both use the confirmable active-party
                // removal here.
                Goldbox::Data::PlayerCharacter *sel =
                    VmInterface::getSelectedCharacter();
                if (sel)
                    RosterActions::removeSelectedFromParty(
                        sel, RosterActions::ACTION_DROP);
                refreshPartyState();
                redraw();
            }
            break;
        case Common::KEYCODE_m:
            if (isCommandActive(kPartyModify))
                addView("ModifyCharacter");
            break;
        case Common::KEYCODE_t:
            if (isCommandActive(kPartyTrain))
                startTraining();
            break;
        case Common::KEYCODE_v:
            if (isCommandActive(kPartyView))
                addView("ViewCharacter");
            break;
        case Common::KEYCODE_a:
            if (isCommandActive(kPartyAdd))
                replaceView("AddCharacter");
            break;
        case Common::KEYCODE_r:
            if (isCommandActive(kPartyRemove)) {
                // REMOVE: distinct roster workflow. Routes through the same
                // shared active-party removal ownership op. The disk-character
                // distinction vs DROP is OPEN (see training_rules.cpp).
                Goldbox::Data::PlayerCharacter *sel =
                    VmInterface::getSelectedCharacter();
                if (sel)
                    RosterActions::removeSelectedFromParty(
                        sel, RosterActions::ACTION_REMOVE);
                refreshPartyState();
                redraw();
            }
            break;
        case Common::KEYCODE_l:
            if (isCommandActive(kPartyLoad) && _loadSaveDialog) {
                _state = MM_STATE_NORMAL;
                _loadSaveDialog->setMode(Dialogs::LoadSaveDialog::kModeLoad);
                setActiveSubView(_loadSaveDialog);
                redraw();
            }
            break;
        case Common::KEYCODE_s:
            if (isCommandActive(kPartySave) && _loadSaveDialog) {
                _state = MM_STATE_NORMAL;
                _loadSaveDialog->setMode(Dialogs::LoadSaveDialog::kModeSave);
                setActiveSubView(_loadSaveDialog);
                redraw();
            }
            break;
        case Common::KEYCODE_b:
            if (isCommandActive(kPartyBegin) && _scriptService) {
                _scriptService = false;
                Classic::g_engine->closePartyMenuService();
            } else if (isCommandActive(kPartyBegin)) {
                // Original: SetView3DColors before GB_EngineMain; DOS
                // (sky 0xB, skyline 0, horizon 7, floor 6), Amiga (11, 4, 14, 5).
                const uint8 *start = Classic::g_engine->getGfx().artColors()
                    .view3D.startColors;
                Classic::g_engine->setColors(start[0], start[1], start[2],
                    start[3]);
                // setGameState triggers onGameStateEnter → initializeMapRuntimeForState → replaceView("InGame")
                VmInterface::setGameStatus(GS_DUNGEON_MAP);
            }
            break;
        case Common::KEYCODE_e:
            if (isCommandActive(kPartyExit) && _exitConfirmDialog) {
                _state = MM_STATE_EXIT_CONFIRM;
                setActiveSubView(_exitConfirmDialog);
                redraw();
            }
            break;
        default:
            break;
    }
}

Common::Array<int> MainmenuView::activeLines() const {
    Common::Array<int> lines;
    for (uint i = 0; i < _menuItemList.items.size(); ++i) {
        if (_menuItemList.items[i].active)
            lines.push_back((int)i);
    }
    return lines;
}

void MainmenuView::listKeypress(const KeypressMessage &msg) {
    _party = Goldbox::VmInterface::getParty();
    updateMenuState();
    const Common::Array<int> lines = activeLines();
    const int count = (int)lines.size();
    if (count == 0)
        return;
    _listLine = CLIP(_listLine, 0, count - 1);

    switch (msg.keycode) {
        case Common::KEYCODE_UP:
        case Common::KEYCODE_KP8:
        case Common::KEYCODE_8:
            _listLine = (_listLine + count - 1) % count;
            redraw();
            break;
        case Common::KEYCODE_DOWN:
        case Common::KEYCODE_KP2:
        case Common::KEYCODE_2:
            _listLine = (_listLine + 1) % count;
            redraw();
            break;
        case Common::KEYCODE_RETURN:
        case Common::KEYCODE_KP_ENTER:
        case Common::KEYCODE_SPACE:
        case Common::KEYCODE_s:
            // S is the Select of the command line, not Save.
            runListCommand(_menuItemList.items[lines[_listLine]].shortcut);
            break;
        default:
            break;
    }
}

void MainmenuView::runListCommand(char command) {
    if (command != kPartySave && command != kPartyExit)
        _gameSaved = false;

    switch (command) {
        case kPartyDrop:
        case kPartyModify:
        case kPartyView:
        case kPartyRemove:
            if (!isCommandActive((PartyCommand)command))
                break;
            _pickedCommand = command;
            _state = MM_STATE_PICK_MEMBER;
            _memberPicker->setInitialCharacter(VmInterface::getSelectedCharacter());
            setActiveSubView(_memberPicker);
            redraw();
            break;
        default:
            runCommand(MouseHotspots::keyForChar(command).keycode);
            break;
    }
}

bool MainmenuView::handleListResult(const MenuResultMessage &result) {
    const bool yes = result._success && result._keyCode == Common::KEYCODE_y;
    Goldbox::Data::ADnDCharacter *pc = dynamic_cast<Goldbox::Data::ADnDCharacter *>(
        VmInterface::getSelectedCharacter());

    switch (_state) {
        case MM_STATE_PICK_MEMBER: {
            Goldbox::Data::PlayerCharacter *picked = nullptr;
            if (result._success && result._hasIntValue && _party) {
                int index = result._intValue;
                for (Goldbox::Data::PlayerCharacter *member : *_party) {
                    if (index-- == 0)
                        picked = member;
                }
            }
            endQuestion(String());
            if (picked) {
                VmInterface::setSelectedCharacter(picked);
                handlePickedMember(dynamic_cast<Goldbox::Data::ADnDCharacter *>(picked));
            }
            return true;
        }
        case MM_STATE_DROP_CONFIRM:
        case MM_STATE_DROP_SURE:
            if (!pc) {
                endQuestion(String());
            } else if (!yes) {
                endQuestion(String::format(
                    VmInterface::getString("partymenu.relief").c_str(), pc->name.c_str()));
            } else if (_state == MM_STATE_DROP_CONFIRM) {
                askQuestion(MM_STATE_DROP_SURE, VmInterface::getString("partymenu.sure"));
            } else {
                const String message = String::format(VmInterface::getString(pc->enabled
                    ? "partymenu.farewell" : "partymenu.dumped").c_str(), pc->name.c_str());
                Classic::g_engine->removeRosterCharacter(pc->name);
                takeOutMember(RosterActions::ACTION_DROP);
                endQuestion(message);
            }
            return true;
        case MM_STATE_OVERWRITE:
            if (yes) {
                removeMember(true);
            } else {
                _state = MM_STATE_NEW_FILE;
                _fileNameInput->clearInput();
                setActiveSubView(_fileNameInput);
                redraw();
            }
            return true;
        case MM_STATE_NEW_FILE:
            // SaveChar: the new file name becomes the character's name.
            if (pc && result._keyCode == Common::KEYCODE_RETURN
                    && !result._stringValue.empty()) {
                pc->name = result._stringValue;
                removeMember(false);
            } else {
                endQuestion(String());
            }
            return true;
        case MM_STATE_EXIT_UNSAVED:
            endQuestion(String());
            if (yes)
                requestQuit();
            else
                runCommand(Common::KEYCODE_s);
            return true;
        default:
            return false;
    }
}

void MainmenuView::handlePickedMember(Goldbox::Data::ADnDCharacter *member) {
    if (!member)
        return;
    switch (_pickedCommand) {
        case kPartyView:
            addView("ViewCharacter");
            break;
        case kPartyModify:
            if (member->canBeModified())
                addView("ModifyCharacter");
            else
                endQuestion(String::format(VmInterface::getString(
                    "partymenu.cantmodify").c_str(), member->name.c_str()));
            break;
        case kPartyRemove:
            if (!member->isNpc()) {
                removeMember(false);
                break;
            }
            // An NPC has no roster file: it can only be dropped.
            // fall through
        case kPartyDrop:
            askQuestion(MM_STATE_DROP_CONFIRM, String::format(
                VmInterface::getString("partymenu.drop").c_str(), member->name.c_str()));
            break;
        default:
            break;
    }
}

void MainmenuView::askQuestion(MainmenuState state, const String &text) {
    _state = state;
    _questionDialog->setPrompt(text, 14);
    setActiveSubView(_questionDialog);
    redraw();
}

void MainmenuView::removeMember(bool overwrite) {
    Goldbox::Data::ADnDCharacter *pc = dynamic_cast<Goldbox::Data::ADnDCharacter *>(
        VmInterface::getSelectedCharacter());
    Goldbox::Classic::ClassicEngine *engine = Classic::g_engine;
    if (!pc || !engine) {
        endQuestion(String());
        return;
    }
    if (!overwrite && engine->rosterCharacterExists(pc->name)) {
        askQuestion(MM_STATE_OVERWRITE, String::format(
            VmInterface::getString("create.overwrite").c_str(), pc->name.c_str()));
        return;
    }
    // The member stays when its file cannot be written.
    if (engine->saveNewCharacter(pc, engine->resolveSavePath()))
        takeOutMember(RosterActions::ACTION_REMOVE);
    else
        warning("Cannot save %s to the roster", pc->name.c_str());
    endQuestion(String());
}

void MainmenuView::takeOutMember(RosterActions::Action action) {
    Goldbox::Data::PlayerCharacter *member = VmInterface::getSelectedCharacter();
    Goldbox::Data::PlayerCharacter *before = nullptr;
    if (_party) {
        for (Goldbox::Data::PlayerCharacter *other : *_party) {
            if (other == member)
                break;
            before = other;
        }
    }
    if (RosterActions::removeSelectedFromParty(member, action) && before)
        VmInterface::setSelectedCharacter(before);
}

void MainmenuView::endQuestion(const String &message) {
    setActiveSubView(nullptr);
    _state = MM_STATE_NORMAL;
    _message = message;
    refreshPartyState();
    redraw();
}

void MainmenuView::listClick(const Common::KeyState &key) {
    if (key.keycode != Common::KEYCODE_RETURN) {
        const Common::Array<int> lines = activeLines();
        for (int i = 0; i < (int)lines.size(); ++i) {
            const char shortcut = _menuItemList.items[lines[i]].shortcut;
            if (MouseHotspots::keyForChar(shortcut).keycode == key.keycode && i != _listLine) {
                _listLine = i;
                redraw();
                return;
            }
        }
    }
    g_events->queueKey(Common::KeyState(Common::KEYCODE_RETURN, Common::ASCII_RETURN));
}

bool MainmenuView::msgMouseDown(const MouseDownMessage &msg) {
    // Only while the main menu itself waits (no load/save or other dialog).
    if (msg._button != MouseMessage::MB_LEFT || g_events->mouseOwner())
        return false;
    return _hotspots.press(Common::Point(msg._pos.x - _bounds.left, msg._pos.y - _bounds.top));
}

bool MainmenuView::msgMouseUp(const MouseUpMessage &msg) {
    if (msg._button != MouseMessage::MB_LEFT || g_events->mouseOwner()) {
        _hotspots.cancel();
        return false;
    }
    if (_partyList && _partyList->selectAt(msg._pos)) {
        _party = Goldbox::VmInterface::getParty();
        updateMenuState();
        redraw();
        return true;
    }
    Common::KeyState key;
    if (_hotspots.release(Common::Point(msg._pos.x - _bounds.left, msg._pos.y - _bounds.top), key)) {
        if (_isList)
            listClick(key);
        else
            g_events->queueKey(key);
        return true;
    }
    return false;
}

void MainmenuView::handleMenuResult(const MenuResultMessage &result) {
    if (_state == MM_STATE_TRAIN_CONFIRM || _state == MM_STATE_TRAIN_LEARN) {
        handleTrainingResult(result);
        return;
    }

    if (_isList && handleListResult(result))
        return;

    // Exit confirm path
    if (_activeSubView == _exitConfirmDialog || (_exitConfirmDialog &&
            _exitConfirmDialog->isActive()) || _state == MM_STATE_EXIT_CONFIRM) {
        if (!result._success) {
            setActiveSubView(nullptr);
            _state = MM_STATE_NORMAL;
            redraw();
            return;
        }

        const bool isNo = (result._keyCode == Common::KEYCODE_n ||
            result._keyCode == Common::KEYCODE_ESCAPE ||
            (result._hasIntValue && result._intValue == 0));
        if (isNo) {
            setActiveSubView(nullptr);
            _state = MM_STATE_NORMAL;
            redraw();
            return;
        }

        const bool isYes = (result._keyCode == Common::KEYCODE_y ||
            (result._hasIntValue && result._intValue == 1));
        if (isYes) {
            setActiveSubView(nullptr);
            if (_isList && hasPartyMembers() && !_gameSaved) {
                askQuestion(MM_STATE_EXIT_UNSAVED,
                    VmInterface::getString("partymenu.unsaved"));
                return;
            }
            if (!_isList && _loadSaveDialog && hasPartyMembers()) {
                _state = MM_STATE_EXIT_SAVE;
                _loadSaveDialog->setMode(Dialogs::LoadSaveDialog::kModeSave);
                setActiveSubView(_loadSaveDialog);
                redraw();
                return;
            }
            _state = MM_STATE_NORMAL;
            requestQuit();
            return;
        }
        return;
    }

    // Load/Save path
    if (!_loadSaveDialog)
        return;

    if (!result._success) {
        if (result._keyCode == Common::KEYCODE_ESCAPE) {
            setActiveSubView(nullptr);
            if (_state == MM_STATE_EXIT_SAVE) {
                _state = MM_STATE_NORMAL;
                requestQuit();
                return;
            }
            redraw();
        }
        return;
    }

    if (!result._hasIntValue)
        return;

    const int slotIndex = result._intValue;
    if (slotIndex < 0 || slotIndex > 9)
        return;

    setActiveSubView(nullptr);

    Goldbox::Classic::ClassicEngine *engine = Classic::g_engine;
    if (!engine) {
        redraw();
        return;
    }

    if (_state == MM_STATE_EXIT_SAVE &&
            _loadSaveDialog->getMode() == Dialogs::LoadSaveDialog::kModeSave) {
        _state = MM_STATE_NORMAL;
        requestQuit();
        return;
    }

    if (_loadSaveDialog->getMode() == Dialogs::LoadSaveDialog::kModeSave)
        _gameSaved = true;

    // After successful load, check if engine transitioned away from START_MENU.
    // loadGameSlotX86 calls setGameState() internally which triggers
    // onGameStateEnter → replaceView("InGame") for non-menu states.
    // If loaded state was GS_START_MENU, we stay in mainmenu with loaded party.
    if (VmInterface::getGameStatus() == GS_START_MENU) {
        // The script that opened the menu is gone.
        if (_loadSaveDialog->getMode() == Dialogs::LoadSaveDialog::kModeLoad)
            _scriptService = false;
        refreshPartyState();
        redraw();
    }
    // Otherwise the engine already replaced this view — nothing to do.
}

void MainmenuView::setActiveSubView(Dialogs::Dialog *dlg) {
    if (_activeSubView && _activeSubView != dlg) {
        _activeSubView->deactivate();
        _activeSubView->setParent(nullptr);
    }
    _activeSubView = dlg;
    if (_activeSubView) {
        _activeSubView->setParent(this);
        _activeSubView->activate();
    }
}

void MainmenuView::requestQuit() {
    Goldbox::Classic::ClassicEngine *engine = Classic::g_engine;
    if (!engine)
        return;
    engine->quitGame();
}

void MainmenuView::timeout() {
}

void MainmenuView::drawMenu() {
    Surface s = getSurface();
    s.clearBox(1, 12, 28, 22, 0);

    _hotspots.clear();
    if (_isList) {
        const Common::Array<int> lines = activeLines();
        if (!lines.empty())
            _listLine = CLIP(_listLine, 0, (int)lines.size() - 1);
        for (int i = 0; i < (int)lines.size(); ++i) {
            const MenuItem &item = _menuItemList.items[lines[i]];
            const String text = Dialogs::HorizontalMenu::optionText(item);
            _hotspots.add(Common::Rect(0, (12 + i) * FONT_H, s.w, (13 + i) * FONT_H),
                MouseHotspots::keyForChar(item.shortcut));
            // The bar is gone while a question waits.
            if (i == _listLine && !_activeSubView)
                s.writeStringInverse(9, 12 + i, 15, text);
            else
                s.writeStringC(9, 12 + i, 10, text);
        }
        return;
    }

    int line_off = 0;
    for (uint i = 0; i < _menuItemList.items.size(); i++) {
        if (_menuItemList.items[i].active) {
            const MenuItem &item = _menuItemList.items[i];
            // VIEW_MainMenu takes a click anywhere on the line's row.
            _hotspots.add(Common::Rect(0, (12 + line_off) * FONT_H, s.w, (13 + line_off) * FONT_H),
                MouseHotspots::keyForChar(item.shortcut));
            s.writeCharC(2, 12 + line_off, 15, item.shortcut);
            // PC-98 Japanese: the option's text from japanese_global_strings.yml.
            const String key = String("japanese.mainmenu.") + item.shortcut;
            s.writeStringC(3, 12 + line_off, 10, Classic::g_engine->_strings.contains(key)
                ? Classic::g_engine->_strings.getVal(key) : item.text);
            line_off++;
        }
    }
}

int MainmenuView::commandIndex(PartyCommand command) const {
    for (uint i = 0; i < _menuItemList.items.size(); ++i) {
        if (_menuItemList.items[i].shortcut == command)
            return (int)i;
    }
    return -1;
}

bool MainmenuView::isCommandActive(PartyCommand command) const {
    const int index = commandIndex(command);
    return index >= 0 && _menuItemList.items[index].active;
}

void MainmenuView::setCommandActive(PartyCommand command, bool active) {
    const int index = commandIndex(command);
    if (index >= 0)
        _menuItemList.items[index].active = active && (!Classic::g_engine
            || Classic::g_engine->partyCommandAvailable(command));
}

void MainmenuView::updateMenuState() {
    int partySize = _party ? _party->size() : 0;

    if (partySize > 0) {
        setCommandActive(kPartyDrop, true);
        setCommandActive(kPartyModify, true);
        // Only where a hall script offers training.
        setCommandActive(kPartyTrain, Classic::g_engine
            && Classic::g_engine->trainingHallClasses() != 0);
        setCommandActive(kPartyView, true);
        setCommandActive(kPartyRemove, true);
        setCommandActive(kPartyLoad, false);
        setCommandActive(kPartySave, true);
        setCommandActive(kPartyBegin, true);
    } else {
        setCommandActive(kPartyDrop, false);
        setCommandActive(kPartyModify, false);
        setCommandActive(kPartyTrain, false);
        setCommandActive(kPartyView, false);
        setCommandActive(kPartyRemove, false);
        setCommandActive(kPartyLoad, true);
        setCommandActive(kPartySave, false);
        setCommandActive(kPartyBegin, false);
    }

    setCommandActive(kPartyAdd, partySize < MAX_PC_IN_PARTY);
    setCommandActive(kPartyChangeClass, partySize > 0);
}

void MainmenuView::drawPrompt() {
    Surface s = getSurface();
    s.clearBox(0, 24, 39, 24, 0);
    if (_isList && _message.empty()) {
        const String prompt = VmInterface::getString("prompts.choosefunction");
        const String select = VmInterface::getString("labels.select");
        s.writeStringC(0, 24, 13, prompt);
        const int col = (int)prompt.size();
        s.writeStringInverse(col, 24, 15, select);
        _hotspots.add(Common::Rect(col * FONT_W, 24 * FONT_H,
            (col + (int)select.size()) * FONT_W, 25 * FONT_H),
            Common::KeyState(Common::KEYCODE_RETURN, Common::ASCII_RETURN));
        return;
    }
    if (!_message.empty())
        s.writeStringC(0, 24, 13, _message);
    else
        s.writeStringC(0, 24, 13, VmInterface::getString("prompts.choosefunction"));
}

void MainmenuView::startTraining() {
    Goldbox::Data::ADnDCharacter *pc =
        dynamic_cast<Goldbox::Data::ADnDCharacter *>(
            VmInterface::getSelectedCharacter());
    Goldbox::Classic::ClassicEngine *engine = Classic::g_engine;
    if (!pc || !engine)
        return;

    switch (_training.begin(pc, engine->trainingHallClasses(),
            engine->isTrainingFree())) {
    case TrainingRules::RESULT_OK:
        break;
    case TrainingRules::RESULT_BLOCKED_STATUS:
        endTraining("training.conscious");
        return;
    case TrainingRules::RESULT_BLOCKED_FUNDS:
        endTraining("training.cost");
        return;
    case TrainingRules::RESULT_BLOCKED_WRONG_HALL:
        endTraining("training.wrongclass");
        return;
    default:
        endTraining("training.noexp");
        return;
    }

    _state = MM_STATE_TRAIN_CONFIRM;
    setActiveSubView(_trainConfirmDialog);
    redraw();
}

void MainmenuView::handleTrainingResult(const MenuResultMessage &result) {
    if (_state == MM_STATE_TRAIN_CONFIRM) {
        const bool yes = result._success && result._hasIntValue &&
            result._intValue == 1;
        setActiveSubView(nullptr);
        if (!yes) {
            _training.decline();
            endTraining(String());
            return;
        }

        EngineDice dice;
        _training.confirm(dice);
        if (_training.phase() == TrainingRules::PHASE_MAGE_SPELL &&
                _learnSpellMenu) {
            _state = MM_STATE_TRAIN_LEARN;
            _learnSpellMenu->resetSelection();
            setActiveSubView(_learnSpellMenu);
            if (_learnSpellMenu->hasAvailableSpells()) {
                redraw();
                return;
            }
            setActiveSubView(nullptr);
            _training.finish();
        }
        endTraining("training.congrats");
        return;
    }

    // The new spell must be chosen; the list has no way out.
    if (!result._success || _learnSpellMenu->getSelectedSpell() ==
            Goldbox::Data::Spells::SP_NONE) {
        setActiveSubView(_learnSpellMenu);
        redraw();
        return;
    }
    _training.learnMageSpell(_learnSpellMenu->getSelectedSpell());
    setActiveSubView(nullptr);
    endTraining("training.congrats");
}

void MainmenuView::endTraining(const String &messageKey) {
    _state = MM_STATE_NORMAL;
    _message = messageKey.empty() ? String() : VmInterface::getString(messageKey);
    refreshPartyState();
    redraw();
}

void MainmenuView::drawTrainingPage() {
    Goldbox::Data::ADnDCharacter *pc = _training.member();
    if (!pc)
        return;

    Surface s = getSurface();
    s.clearBox(1, 1, 38, 22, 0);
    s.writeStringC(4, 4, 11, pc->name);
    s.writeStringC(4 + pc->name.size(), 4, 10,
        VmInterface::getString("training.willbecome"));

    int row = 5;
    const Common::Array<uint8> &lvls = pc->levels.levels;
    for (uint8 k = 0; k < BASE_CLASS_NUM && k < lvls.size(); ++k) {
        if (lvls[k] == 0 ||
                (_training.trainedClasses() & TrainingRules::classMask(k)) == 0)
            continue;
        const String format = VmInterface::getString(
            row == 5 ? "training.alevel" : "training.andalevel");
        const String className = VmInterface::getString(
            String::format("stats.classes.%u", (unsigned)k));
        s.writeStringC(6, row++, 10, String::format(format.c_str(),
            (unsigned)(lvls[k] + 1), className.c_str()));
    }
}

} // namespace Views
} // namespace Classic
} // namespace Goldbox
