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

#ifndef GOLDBOX_CLASSIC_VIEWS_DIALOGS_COMBAT_MOVE_DIALOG_H
#define GOLDBOX_CLASSIC_VIEWS_DIALOGS_COMBAT_MOVE_DIALOG_H

#include "goldbox/classic/views/dialogs/dialog.h"
#include "goldbox/classic/views/dialogs/horizontal_yesno.h"
#include "goldbox/core/coords.h"

// Forward declaration in the correct namespace — mirrors combat_view.h pattern.
namespace Goldbox {
namespace Data {
class PlayerCharacter;
} // namespace Data
} // namespace Goldbox

namespace Goldbox {
namespace Classic {
namespace Views {
namespace Dialogs {

/**
 * DIALOG_CombatMove — movement interaction controller.
 *
 * Owns the full movement state machine for one character's move action:
 *   - Displays the movement budget menu each step.
 *   - Reads directional input (numpad / arrow keys).
 *   - Handles cancel (restores original position/facing).
 *   - Handles flee and ally-attack confirmation prompts.
 *   - Delegates to CombatSession for all data mutations.
 *   - Posts MenuResultMessage to "Combat" when the action ends.
 *
 * Sub-states:
 *   STATE_MOVE           — waiting for direction key
 *   STATE_FLEE           — waiting for Yes/No flee confirmation
 *   STATE_ATTACK_CONFIRM — waiting for ally-attack confirmation
 */
class CombatMoveDialog : public Dialog {
public:
    CombatMoveDialog();
    ~CombatMoveDialog() override;

    /** Called by CombatView before attaching; captures snapshot of original state. */
    void beginMove(Goldbox::Data::PlayerCharacter *ch);

    /** Set by CombatView so the dialog can trigger movement animation per step. */
    typedef void (*AnimateStepFn)(TilePos from, TilePos to,
                                  Goldbox::Data::PlayerCharacter *ch, void *ctx);
    void setAnimateCallback(AnimateStepFn fn, void *ctx) {
        _animateFn  = fn;
        _animateCtx = ctx;
    }

    void activate() override;
    void deactivate() override;
    void draw() override;
    bool msgKeypress(const KeypressMessage &msg) override;
    /**
     * DIALOG_CombatMove: a click on a band around the map steps that way
     * (MOUSE_clickToWayKey), the right button cancels like Escape.
     */
    bool msgMouseDown(const MouseDownMessage &msg) override;
    bool msgMouseUp(const MouseUpMessage &msg) override;
    void handleMenuResult(const MenuResultMessage &result) override;

private:
    enum State { STATE_MOVE, STATE_FLEE, STATE_ATTACK_CONFIRM };

    Goldbox::Data::PlayerCharacter *_character;

    // Snapshot saved at move start for cancel/restore.
    uint8 _origMovePoints;
    uint8 _origDirection;
    TilePos _origPos;

    State _state;

    HorizontalYesNo *_fleeYesNo;
    HorizontalYesNo *_allyConfirm;
    Goldbox::Data::PlayerCharacter *_pendingTarget;

    AnimateStepFn _animateFn  = nullptr;
    void         *_animateCtx = nullptr;

    // --- Helpers ---

    /** Decode a keypress to an 8-way direction index (0-7), or 8 for none. */
    static uint8 decodeDirection(const KeypressMessage &msg);

    void handleDirectionInput(uint8 direction);
    void handleActionSelect(int occupantIndex);
    void handleCancel();
    void enterFleePrompt();
    void finishAction(bool actionComplete);

    void drawMovementMenu();
    void showBlockedMessage();
};

} // namespace Dialogs
} // namespace Views
} // namespace Classic
} // namespace Goldbox

#endif // GOLDBOX_CLASSIC_VIEWS_DIALOGS_COMBAT_MOVE_DIALOG_H
