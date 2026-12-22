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

#ifndef GOLDBOX_COMBAT_COMBAT_AI_H
#define GOLDBOX_COMBAT_COMBAT_AI_H

#include "common/scummsys.h"
#include "common/array.h"

namespace Goldbox {
namespace Data {
class PlayerCharacter;
class ADnDCharacter;
namespace Items {
struct CharacterItem;
}
}

namespace Combat {

struct CombatContext;
struct CombatGlobals;
struct CombatViewDelegate;
struct CastSpellViewDelegate;

/**
 * Result of an AI turn execution.
 *
 * The view layer uses this to decide what animation/message to show
 * without the AI needing to call into the view directly.
 */
struct AiTurnResult {
    enum Action {
        ACTION_NONE    = 0,
        ACTION_ATTACK  = 1,  // moved to target and attacked
        ACTION_MOVE    = 2,  // moved toward target, no attack
        ACTION_FLEE    = 3,  // morale failed, character fled
        ACTION_GUARD   = 4   // no valid target, character guards
    };

    Action action;
    Data::PlayerCharacter *target; // non-null when ACTION_ATTACK
    uint8 damage;                  // resolved damage (ACTION_ATTACK only)
    bool targetWentDown;

    AiTurnResult()
        : action(ACTION_NONE), target(nullptr),
          damage(0), targetWentDown(false) {}
};

/**
 * View delegate for AI presentation callbacks.
 * Pass nullptr to skip all presentation (e.g. unit tests).
 */
struct AiMoveViewDelegate {
    virtual ~AiMoveViewDelegate() {}

    /** Show remaining movement. Mirrors TEXT_DrawToScreen "Move/Attack, Move Left = X". */
    virtual void drawMoveRemaining(uint8 moveHalf) = 0;

    /** Show autospell toggle message. */
    virtual void showMessage(const char *msg) = 0;

    /** Update character facing and redraw. */
    virtual void updateCharacterFacingAndRedraw(Data::PlayerCharacter *ch,
                                                uint8 direction) = 0;

    /** Redraw after the character's position has changed. */
    virtual void redrawAfterMove(Data::PlayerCharacter *ch) = 0;

    /** Draw combat info panel for character. */
    virtual void drawCombatInfo(Data::PlayerCharacter *ch) = 0;

    /** Clear the prompt and message areas (SCREEN_ClearPrompt / clearMsgArea). */
    virtual void clearPromptAndMessage() = 0;

    /** Display "Flees in panic" message for a moral-failure character. */
    virtual void showFleesInPanic(Data::PlayerCharacter *ch) = 0;

    /** Display "Surrenders", before the character leaves the fight. */
    virtual void showSurrenders(Data::PlayerCharacter *ch) = 0;
};

/**
 * Mirrors COMBAT_MoveByAI.
 *
 * Outer AI-turn orchestrator. Sequences all AI decisions for one
 * AI-controlled character in priority order:
 *
 *   1. handleAiControlInput  — player may reclaim control
 *   2. clear prompt/message  — presentation only
 *   3. disabled actor        — end turn immediately
 *   4. ai_action selection   — refresh action category (25% re-roll)
 *   5. checkSurrender        — morale/flee check
 *   6. tryUseItem            — magic item use
 *   7. pending spell         — execute spell stored in combatState->spellId
 *   8. tryTurnUndead         — cleric turn-undead
 *   9. selectSpellFromBook   — AI spell selection and cast
 *  10. autoEquipWeapons      — ensure best weapon is ready
 *  11. handleAiControlInput  — second control-reclaim opportunity
 *  12. movement/attack loop  — processAiTurn until turn complete
 *
 * Movement, attack and spell presentation use their respective view delegates.
 * Pass nullptr to skip presentation.
 */
void moveByAI(Data::PlayerCharacter *actor,
              CombatContext &ctx,
              AiMoveViewDelegate *view,
              CombatViewDelegate *attackView = nullptr,
              CastSpellViewDelegate *spellView = nullptr);

/**
 * Mirrors COMBAT_ProcessAITurn.
 *
 * Full AI combat-turn processing loop for one AI-controlled character.
 * Handles morale-failure movement, target selection, ranged weapon
 * auto-equip, multi-attack, and single-attack resolution.
 *
 * Returns true when AI processing has ended (control released or turn
 * complete); false if the caller should continue driving the AI.
 *
 * Movement and attack presentation use their respective view delegates.
 * Pass nullptr to skip all presentation (e.g. unit tests).
 */
bool processAiTurn(Data::PlayerCharacter *actor,
                   CombatContext &ctx,
                   AiMoveViewDelegate *view,
                   CombatViewDelegate *attackView = nullptr);

/**
 * Execute one AI-controlled combatant's turn.
 *
 * Thin wrapper around processAiTurn for callers that do not need the
 * full loop result. Drives the turn to completion and returns a summary
 * result for the view layer.
 */
AiTurnResult executeAiTurn(Data::PlayerCharacter *actor,
                            CombatContext &ctx);

/**
 * Mirrors COMBAT_HandleAIControlInput.
 *
 * Called by the view layer when a keypress arrives during AI movement
 * processing. The view decodes the key from msgKeypress and passes it here.
 *
 * Handles three keys:
 *   - autospell toggle key: flip globals.magicEnabled, show message via view
 *   - Space: clear ai_control on eligible party members, set actor initiative=20
 *   - '-': cheat handler (no-op in modern engine)
 *
 * Returns true if the actor has been returned to player control (Space was
 * pressed and actor->ai_control is now 0) — caller should stop AI processing.
 * Returns false when no key was pending or no control transfer occurred.
 *
 * Pass key=0 when no keypress is pending (normal AI tick with no input).
 *
 * @param actor    The AI-controlled character currently acting
 * @param roster   Full combat roster (for Space key party scan)
 * @param key      ASCII key value from the view's msgKeypress, or 0 if none
 * @param globals  Combat globals (magicEnabled toggle)
 * @param view     View delegate for autospell message display (may be nullptr)
 */
bool handleAiControlInput(Data::PlayerCharacter *actor,
                          const Common::Array<Data::PlayerCharacter *> &roster,
                          char key,
                          CombatGlobals &globals,
                          AiMoveViewDelegate *view);

/**
 * Mirrors COMBAT_ProcessAIMove.
 *
 * AI movement step for a character whose current action is being resolved.
 * Handles movement display, autospell check, mage/initiative bypass,
 * direction selection (toward target or morale-failure flee), up to 5
 * movement attempts with the AI direction table, failure/target-retry
 * logic, disengagement reactions, and the final move + cloud check.
 *
 * Pure data layer — presentation is delegated through AiMoveViewDelegate.
 *
 * @param actor   The AI-controlled character taking its movement step
 * @param roster  Full combat roster (forwarded to handleAiControlInput)
 * @param key     ASCII key from view's msgKeypress, or 0 if no input this tick
 * @param ctx     Live combat context
 * @param view    View delegate (may be nullptr)
 */
void processAiMove(Data::PlayerCharacter *actor,
                   const Common::Array<Data::PlayerCharacter *> &roster,
                   char key,
                   CombatContext &ctx,
                   AiMoveViewDelegate *view,
                   CombatViewDelegate *attackView = nullptr);

/**
 * Mirrors AI_FindNearbyWoundedAlly.
 *
 * Scans the 8 neighbouring tiles plus the attacker's own tile (9 positions
 * total) for the best wounded ally (same combat side, hp_current < hp_max).
 *
 * Selection rules:
 *   - Primary: lowest absolute hp_current among wounded allies.
 *   - Self exception: the attacker itself qualifies even if not the lowest HP,
 *     provided hp_current < hp_max/2. bestHp is NOT updated in this case.
 *   - Fallback: a downed member on tile 0x1F is preferred over a standing
 *     ally only when bestHp >= 8. Last matching downed record wins.
 *
 * Returns true and sets *outTarget when a candidate is found.
 * Returns false and sets *outTarget = nullptr when none exists.
 *
 * Used by isSpellEligibleForAI() to gate SP_CL1_CURE_LT_WOUNDS:
 * that spell can be used immediately when a nearby wounded ally exists.
 */
bool findNearbyWoundedAlly(Data::PlayerCharacter *attacker,
                        CombatContext &ctx,
                        Data::PlayerCharacter **outTarget);

/**
 * Mirrors AI_SpellEligible.
 *
 * Returns true when spellId is eligible for AI use at the given
 * priorityThreshold:
 *   1. spell.priority >= priorityThreshold
 *   2. non-offensive spells and healing with a nearby wounded ally qualify
 *   3. otherwise at least one target must be within computed spell range
 *   4. when spell.minAITargets != 0, the area must not catch allies
 *
 * Side effect: calls ctx.buildTargetList(), which mutates ctx.targetList.
 */
bool isSpellEligibleForAI(Data::PlayerCharacter *actor,
                          uint8 spellId,
                          uint8 priorityThreshold,
                          CombatContext &ctx,
                          bool fromMagicItem = false);

/**
 * Mirrors AI_SelectSpellFromBook.
 *
 * Builds a compact list from the character's game-specific memorized-spell
 * array (21 entries, gated by combatState->canCast), then performs a randomized
 * priority-descending search:
 *   - rolls 1d7 to determine the number of search rounds
 *   - priority threshold starts at 7 and decrements each round
 *   - each round tries up to 3 randomly selected memorized spells
 *   - first spell passing isSpellEligibleForAI() is cast via castSpell()
 *
 * AI control is only attempted when:
 *   - at least one memorized spell exists
 *   - actor->npc > 0x7f (NPC) OR ctx.globals.magicEnabled (autospell on)
 *   - ctx.globals.sideCount[actor->combatSide] != 0
 *
 * Returns true when a spell was successfully cast.
 */
bool selectSpellFromBook(Data::PlayerCharacter *actor, CombatContext &ctx,
                         CastSpellViewDelegate *view = nullptr);

/**
 * Mirrors AI_TryTurnUndead.
 *
 * Checks whether the cleric has already used their turn-undead attempt
 * this turn, requires cleric level > 0, searches for an eligible undead
 * target, and if one exists performs the full turn-undead action.
 *
 * Returns true when the AI action was consumed (turn-undead was attempted).
 */
bool tryTurnUndead(Data::PlayerCharacter *actor, CombatContext &ctx);

/**
 * Mirrors COMBAT_FindTurnUndeadTarget.
 *
 * Builds the combat target list and selects the lowest-level eligible
 * undead (levelUndead > 0, levelUndead < 13, not already fleeing).
 * Tie-breaks by target-list order (first encountered wins).
 *
 * Returns true and sets *outTarget when a candidate is found.
 */
bool findTurnUndeadTarget(Data::PlayerCharacter *cleric,
                          CombatContext &ctx,
                          Data::PlayerCharacter **outTarget);

/**
 * Mirrors COMBAT_TurnUndead.
 *
 * Executes the full turn-undead action for cleric:
 *   - Sets turnedUndead flag.
 *   - Rolls 1d12 attempts and 1d20 turn roll.
 *   - Looks up the turn-undead table by cleric level bucket and target
 *     undead level.
 *   - Negative table result → destroy; positive → flee.
 *   - At most 6 successful turns per action.
 *   - Destroying undead preserves remaining attempts when successes remain.
 *   - Ends the cleric's combat turn.
 *
 * Presentation (messages, focus, animation) is the caller's responsibility
 * via the TurnUndeadViewDelegate.
 */
struct TurnUndeadResult {
    enum Outcome { NONE, FLED, DESTROYED };
    Data::PlayerCharacter *target;
    Outcome outcome;
    TurnUndeadResult() : target(nullptr), outcome(NONE) {}
    TurnUndeadResult(Data::PlayerCharacter *t, Outcome o) : target(t), outcome(o) {}
};

struct TurnUndeadViewDelegate {
    virtual ~TurnUndeadViewDelegate() {}
    virtual void onTurnResult(const TurnUndeadResult &result) = 0;
};

void turnUndead(Data::PlayerCharacter *cleric,
                CombatContext &ctx,
                TurnUndeadViewDelegate *view = nullptr);

/**
 * Searches the character's ready magic items for an eligible spell item
 * and uses the first one found. Eligibility is gated by:
 *   - combatState->canUse
 *   - ctx.globals.sideCount[actor->combatSide] != 0
 *   - enemy side OR ctx.globals.magicEnabled (party autospell)
 *
 * Rolls 1d7 to determine how many priority levels (7 down to 7-roll+1)
 * are searched. Within each pass the first eligible item wins.
 *
 * Returns true when an item was used.
 */
bool tryUseItem(Data::PlayerCharacter *actor, CombatContext &ctx,
                CastSpellViewDelegate *view = nullptr);

/**
 * Compute a weapon desirability score for AI auto-equip selection.
 *
 * Mirrors AI_ComputeWeaponScore. Scores based on damage dice, item bonus,
 * property damage modifier, undead special case, range bonus, and one-hand
 * preference. Returns 0 for unusable items (hand overflow, alignment
 * restriction, forbidden effect tag 0x53, or cursed).
 */
uint8 computeWeaponScore(const Data::ADnDCharacter &character,
                         const Data::Items::CharacterItem &item);

/**
 * Auto-select and equip the best available weapon and off-hand item.
 *
 * Mirrors AI_AutoEquipWeapons. Scans inventory for the best ranged and
 * ordinary main-hand weapons and best off-hand item, chooses between
 * ranged and melee based on score threshold and adjacent-target check,
 * then performs the necessary toggleReadyItem / recalcCombatStats sequence
 * while respecting cursed equipment and hand capacity.
 *
 * Calls drawCombatInfoCallback(character) when equipment changed.
 */
void autoEquipWeapons(Data::ADnDCharacter *character,
                      CombatContext &ctx,
                      void (*drawCombatInfoCallback)(Data::PlayerCharacter *) = nullptr);

} // namespace Combat
} // namespace Goldbox

#endif // GOLDBOX_COMBAT_COMBAT_AI_H
