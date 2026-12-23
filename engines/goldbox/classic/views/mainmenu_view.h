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

#ifndef GOLDBOX_CLASSIC_VIEWS_MAINMENU_VIEW_H
#define GOLDBOX_CLASSIC_VIEWS_MAINMENU_VIEW_H

#include "common/rect.h"
#include "common/array.h"
#include "common/list.h"
#include "goldbox/vm_interface.h"
#include "goldbox/core/menu_item.h"
#include "goldbox/classic/views/mouse_hotspots.h"
#include "goldbox/classic/views/view.h"
#include "goldbox/classic/views/dialogs/horizontal_input.h"
#include "goldbox/classic/views/dialogs/party_list.h"
#include "goldbox/classic/views/dialogs/party_selector.h"
#include "goldbox/classic/views/dialogs/load_save_dialog.h"
#include "goldbox/classic/views/dialogs/horizontal_yesno.h"
#include "goldbox/classic/views/dialogs/spells_menu.h"
#include "goldbox/classic/training_rules.h"

namespace Goldbox {
namespace Classic {
namespace Views {

class MainmenuView : public View {
public:
    MainmenuView();
    virtual ~MainmenuView();

    bool msgKeypress(const KeypressMessage &msg) override;
    /**
     * MainMenu: a click on a party row selects that member, one on a line
     * of the function list (rows 12 and down, enabled lines only) chooses it.
     */
    bool msgMouseDown(const MouseDownMessage &msg) override;
    bool msgMouseUp(const MouseUpMessage &msg) override;
    bool msgFocus(const FocusMessage &msg) override;
    bool msgUnfocus(const UnfocusMessage &msg) override;
    void handleMenuResult(const MenuResultMessage &result) override;
    void draw() override;
    void timeout() override;

    // Opened by a script (PROGRAM 0): BEGIN returns to the waiting script.
    void setScriptService(bool on) { _scriptService = on; }

    /**
     * The party menu commands, by their key. The menu lists the ones in the
     * game's strings ("mainmenu.0") in that order; a game leaves out what it
     * does not have.
     */
    enum PartyCommand : char {
        kPartyCreate = 'C',
        kPartyDrop = 'D',
        kPartyModify = 'M',
        kPartyTrain = 'T',
        kPartyChangeClass = 'H',
        kPartyView = 'V',
        kPartyAdd = 'A',
        kPartyRemove = 'R',
        kPartyLoad = 'L',
        kPartySave = 'S',
        kPartyBegin = 'B',
        kPartyExit = 'E'
    };

private:
    enum MainmenuState {
        MM_STATE_NORMAL,
        MM_STATE_EXIT_CONFIRM,
        MM_STATE_EXIT_SAVE,
        MM_STATE_TRAIN_CONFIRM,
        MM_STATE_TRAIN_LEARN,
        // The list form's questions.
        MM_STATE_PICK_MEMBER,
        MM_STATE_DROP_CONFIRM,
        MM_STATE_DROP_SURE,
        MM_STATE_OVERWRITE,
        MM_STATE_NEW_FILE,
        MM_STATE_EXIT_UNSAVED
    };

    Goldbox::MenuItemList _menuItemList;
    /** The shown function lines; a click on one types its letter. */
    MouseHotspots _hotspots;
    Common::List<Goldbox::Data::PlayerCharacter *> *_party = nullptr;
    Dialogs::PartyList *_partyList = nullptr;
    Dialogs::LoadSaveDialog *_loadSaveDialog = nullptr;
    Dialogs::HorizontalYesNo *_exitConfirmDialog = nullptr;
    Dialogs::HorizontalYesNo *_trainConfirmDialog = nullptr;
    Dialogs::SpellsMenu *_learnSpellMenu = nullptr;
    TrainingRules _training;
    bool _scriptService = false;
    // One-shot note shown on the prompt line until the next key.
    Common::String _message;
    Dialogs::Dialog *_activeSubView = nullptr;
    MainmenuState _state = MM_STATE_NORMAL;
    /** GameProfile::partyMenuIsList(), and the line its bar is on. */
    bool _isList = false;
    int _listLine = 0;
    Dialogs::PartySelector *_memberPicker = nullptr;
    Dialogs::HorizontalYesNo *_questionDialog = nullptr;
    Dialogs::HorizontalInput *_fileNameInput = nullptr;
    /** The command a member is picked for. */
    char _pickedCommand = 0;
    /** GDVars.gameSaved: nothing was done since the last save. */
    bool _gameSaved = false;

    /** Run a command by its letter, if it is offered. */
    void runCommand(Common::KeyCode key);
    /** The offered commands, as indices into _menuItemList. */
    Common::Array<int> activeLines() const;
    void listKeypress(const KeypressMessage &msg);
    /** Run a command of the list: some first ask which member. */
    void runListCommand(char command);
    bool handleListResult(const MenuResultMessage &result);
    void handlePickedMember(Goldbox::Data::ADnDCharacter *member);
    void askQuestion(MainmenuState state, const Common::String &text);
    /** Save the selected member to the roster, asking before overwriting. */
    void removeMember(bool overwrite);
    /** Take the selected member out of the party; the one before is next. */
    void takeOutMember(RosterActions::Action action);
    void endQuestion(const Common::String &message);
    /** A click moves the bar to its line, a second one chooses it. */
    void listClick(const Common::KeyState &key);
    void setActiveSubView(Dialogs::Dialog *dlg);
    void refreshPartyState();
    int commandIndex(PartyCommand command) const;
    bool isCommandActive(PartyCommand command) const;
    void setCommandActive(PartyCommand command, bool active);
    void updateMenuState();
    void drawMenu();
    void drawPrompt();
    void requestQuit();

    void startTraining();
    void handleTrainingResult(const MenuResultMessage &result);
    void endTraining(const Common::String &messageKey);
    void drawTrainingPage();
};

} // namespace Views
} // namespace Classic
} // namespace Goldbox

#endif
