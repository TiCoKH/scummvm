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

#include "goldbox/combat/combat_session.h"
#include "goldbox/combat/combat_setup.h"
#include "goldbox/data/items/character_item.h"
#include "goldbox/data/rules/rules_types.h"

// Forward declarations for combat-internal functions defined in combat_turn.cpp.
namespace Goldbox { namespace Data { class PlayerCharacter; } }
namespace Goldbox { namespace Combat {
uint8 calcMoveBudget(Data::PlayerCharacter *ch);
uint8 getOpposingSideMaxReach(const Data::PlayerCharacter *ch,
                              const Common::Array<Data::PlayerCharacter *> &roster);
} }
#include "goldbox/combat/combat_ai.h"
#include "goldbox/combat/tile_property_provider.h"
#include "goldbox/combat/combat_turn.h"
#include "goldbox/core/vm_layout.h"
#include "goldbox/core/direction.h"
#include "goldbox/ecl/ecl_memory.h"
#include "goldbox/ecl/opcode_handlers.h"
#include "goldbox/data/player_character.h"
#include "goldbox/data/adnd_character.h"
#include "goldbox/data/effects/effect_runtime.h"
#include "goldbox/data/effects/effect_handler_base.h"
#include "goldbox/data/effects/character_effects.h"
#include "goldbox/data/effects/effect_system.h"
#include "goldbox/spells/spell_casting.h"
#include "goldbox/vm_interface.h"
#include "common/debug.h"

namespace Goldbox {
namespace Combat {

static const char *phaseStr(CombatSession::Phase p) {
    switch (p) {
    case CombatSession::PHASE_NONE:             return "NONE";
    case CombatSession::PHASE_SETUP:            return "SETUP";
    case CombatSession::PHASE_PLAYER_TURN:      return "PLAYER_TURN";
    case CombatSession::PHASE_AWAITING_PLAYER:  return "AWAITING_PLAYER";
    case CombatSession::PHASE_AI_TURN:          return "AI_TURN";
    case CombatSession::PHASE_ROUND_END:        return "ROUND_END";
    case CombatSession::PHASE_COMBAT_END:       return "COMBAT_END";
    case CombatSession::PHASE_ENDED:            return "ENDED";
    default:                                    return "?";
    }
}

CombatSession *g_combatSession = nullptr;

CombatSession::CombatSession()
    : _phase(PHASE_NONE), _currentActor(nullptr) {
}

CombatSession::~CombatSession() {
    unbindSpellTargeter();
    if (g_combatSession == this)
        g_combatSession = nullptr;
}

void CombatSession::unbindSpellTargeter() {
    if (Spells::g_spellCasting &&
            Spells::g_spellCasting->getCombatTargeter() == &_spellTargeter)
        Spells::g_spellCasting->setCombatTargeter(nullptr);
}

void CombatSession::setup(const CombatParams &params) {
    // A reused CombatView re-enters setup() for each encounter, so
    // start from a clean transient state (fresh battle generation, no leftover
    // actor/target/cloud/roster handle) before building the new battle.
    beginBattle();

    _params = params;
    _globals.turnCounter = 0;
    _phase = PHASE_SETUP;

    if (Spells::g_spellCasting)
        Spells::g_spellCasting->setCombatTargeter(&_spellTargeter);

    if (_params.tilePropertyProvider)
        _battlefieldMap.setTilePropertyProvider(_params.tilePropertyProvider);

    setupCombat(_params, _globals, _battlefieldMap, _table,
                _placement, _viewport, _params.effectRuntime);

    _globals.roundLimit = _params.rules->options().quietRoundLimit;

    // Mirrors COMBAT_MainLoop: exit before the first round when a side is
    // already empty.
    _globals.updateSideCount(_params.roster);
    _exitAtRoundStart = (_globals.sideCount[0] == 0 ||
                         _globals.sideCount[1] == 0);
    _roundEnd = RoundEndInfo();

    _phase = PHASE_PLAYER_TURN;
    _currentActor = nullptr;
    _context.reset(new CombatContext(makeContext()));

    debug(0, "[COMBAT] setup: roster=%u partyCount=%d",
        (unsigned)_params.roster.size(), _params.partyCount);
    for (uint i = 0; i < _params.roster.size(); i++) {
        Data::PlayerCharacter *ch = _params.roster[i];
        if (!ch) { debug(0, "  roster[%u] = NULL", i); continue; }
        debug(0, "  roster[%u] name='%s' side=%d ai=%d enabled=%d hp=%d/%d",
            i, ch->name.c_str(), (int)ch->combatSide,
            (int)ch->ai_control, (int)ch->enabled,
            ch->hitPoints.current, ch->hitPoints.max);
    }
}

CombatSession::TurnResult CombatSession::executeTurn() {
    TurnResult result;

    if (_phase == PHASE_NONE || _phase == PHASE_ENDED ||
            _phase == PHASE_ROUND_END || _phase == PHASE_COMBAT_END)
        return result;

    // --- Round start ---
    if (_phase == PHASE_PLAYER_TURN && _currentActor == nullptr) {
        _globals.updateSideCount(_params.roster);
        debug(0, "[COMBAT] round start: sideCount[PARTY]=%d sideCount[ENEMY]=%d",
            (int)_globals.sideCount[0], (int)_globals.sideCount[1]);
        if (_exitAtRoundStart) {
            _phase = PHASE_COMBAT_END;
            result.event = TurnResult::EV_COMBAT_END;
            debug(0, "[COMBAT] -> EV_COMBAT_END (one side empty at setup)");
            return result;
        }

        CombatContext initCtx = makeContext();
        initCtx.initAllTurnStates();
        debug(0, "[COMBAT] initiatives rolled:");
        for (uint i = 0; i < _params.roster.size(); i++) {
            Data::PlayerCharacter *ch = _params.roster[i];
            if (!ch) continue;
            uint8 init = ch->combatState ? ch->combatState->initiative : 0;
            debug(0, "  roster[%u] '%s' side=%d ai=%d enabled=%d "
                "hp=%d status=%d initiative=%d",
                i, ch->name.c_str(), (int)ch->combatSide,
                (int)ch->ai_control, (int)ch->enabled,
                ch->hitPoints.current, (int)ch->healthStatus, (int)init);
        }
        // Clear D_CombatIsAmbush after all initiatives are rolled.
        if (_params.eclMemory && _params.vmGlobalLayout) {
            const VmFieldLocation field =
                _params.vmGlobalLayout->field(kVmGlobalFieldCombatIsAmbush);
            if (VmLayout::isValid(field)) {
                const uint8 ambushFlags =
                    _params.eclMemory->read8(field.vmAddr);
                _params.eclMemory->write8(field.vmAddr, 0);
                if (ambushFlags != 0)
                    debug(0, "[COMBAT] cleared ambush flags=0x%02x after "
                        "initiative initialization",
                        (unsigned)ambushFlags);
            }
        }
        _currentActor = initCtx.selectNextActor();
        debug(0, "[COMBAT] first actor selected: %s",
            _currentActor ? _currentActor->name.c_str() : "NULL");
        if (_currentActor == nullptr) {
            processRoundEnd();
            _phase = PHASE_ROUND_END;
            result.event = TurnResult::EV_ROUND_END;
            return result;
        }
    }

    if (_currentActor == nullptr) {
        debug(0, "[COMBAT] executeTurn: _currentActor=NULL phase=%s -> EV_NONE",
            phaseStr(_phase));
        return result;
    }

    debug(0, "[COMBAT] executeTurn: actor='%s' side=%d ai=%d phase=%s",
        _currentActor->name.c_str(), (int)_currentActor->combatSide,
        (int)_currentActor->ai_control, phaseStr(_phase));

    result.actor = _currentActor;

    // The AI focus frame is a presentation pause between turn setup and
    // execution. Do not apply turn-start effects or reset transient state a
    // second time when the AI phase resumes.
    if (_phase == PHASE_AI_TURN) {
        debug(0, "[COMBAT] -> moveByAI for '%s'", _currentActor->name.c_str());
        CombatContext ctx = makeContext();
        moveByAI(_currentActor, ctx, _aiDelegate, _attackDelegate,
            _spellDelegate);
        debug(0, "[COMBAT] moveByAI done for '%s'", _currentActor->name.c_str());

        _globals.attacker = _previousAttacker;
        _previousAttacker = nullptr;

        _currentActor = makeContext().selectNextActor();
        debug(0, "[COMBAT] next actor after AI: %s",
            _currentActor ? _currentActor->name.c_str() : "NULL");
        _phase = PHASE_PLAYER_TURN;

        if (_currentActor == nullptr) {
            processRoundEnd();
            _phase = PHASE_ROUND_END;
            result.event = TurnResult::EV_ROUND_END;
            debug(0, "[COMBAT] -> EV_ROUND_END (no more actors)");
        } else {
            result.event = TurnResult::EV_ACTOR_FOCUSED;
            result.actor = _currentActor;
            const int idx = _table.findIndex(_currentActor);
            result.actorSize = (idx >= 0) ? _table.getSize(idx) : 1;
            debug(0, "[COMBAT] -> EV_ACTOR_FOCUSED (post-AI) for '%s' side=%d ai=%d",
                _currentActor->name.c_str(),
                (int)_currentActor->combatSide, (int)_currentActor->ai_control);
        }
        return result;
    }

    // Mirrors COMBAT_ExecuteTurn pre-gate block.
    // Returns false if an effect cancelled the turn.
    if (!applyTurnStartEffects(_currentActor)) {
        debug(0, "[COMBAT] applyTurnStartEffects cancelled turn for '%s' (initiative=%d)",
            _currentActor->name.c_str(),
            _currentActor->combatState ? (int)_currentActor->combatState->initiative : -1);
        _currentActor = makeContext().selectNextActor();
        result.event = TurnResult::EV_ACTOR_SKIPPED;
        if (_currentActor == nullptr) {
            processRoundEnd();
            _phase = PHASE_ROUND_END;
            result.event = TurnResult::EV_ROUND_END;
        }
        return result;
    }

    // Temporarily make this actor the selected character (mirrors PTR_SELECTED_CHAR).
    _previousAttacker = _globals.attacker;
    _globals.attacker = _currentActor;

    // Recalculate stats now that PTR_SELECTED_CHAR is set.
    if (Data::ADnDCharacter *adnd = dynamic_cast<Data::ADnDCharacter *>(_currentActor))
        adnd->recalcCombatStats();

    // Signal view to focus and draw combat info (mirrors COMBAT_FocusCharacter +
    // COMBATVIEW_drawCombatInfo). Must happen after recalc, before ES15.
    result.event = TurnResult::EV_ACTOR_FOCUSED;
    {
        const int idx = _table.findIndex(_currentActor);
        result.actorSize = (idx >= 0) ? _table.getSize(idx) : 1;
    }

    // ES15 runs after recalc+draw; may zero initiative and cancel the turn.
    // This is the ME_ACTOR_START set-15 boundary (CreatureAction dispatch).
    dispatchSet15(_currentActor);

    const uint8 turnStartSet = _params.rules->options().turnStartSet;
    if (turnStartSet != CombatRules::kNoEffectSet && _params.effectRuntime &&
            _currentActor->combatState->spellId == 0 && _currentActor->getEffects())
        _params.effectRuntime->checkEffectSet(
            static_cast<Data::Effects::EffectSet>(turnStartSet),
            *_currentActor->getEffects(), *_currentActor, &_globals);

    // Second initiative gate: ES15 may have cancelled the turn.
    if ((int8)_currentActor->combatState->initiative <= 0) {
        debug(0, "[COMBAT] ES15 zeroed initiative for '%s', skipping",
            _currentActor->name.c_str());
        _globals.attacker = _previousAttacker;
        _previousAttacker = nullptr;
        _currentActor = makeContext().selectNextActor();
        result.event = TurnResult::EV_ACTOR_SKIPPED;
        if (_currentActor == nullptr) {
            processRoundEnd();
            _phase = PHASE_ROUND_END;
            result.event = TurnResult::EV_ROUND_END;
        }
        return result;
    }

    // Dispatch: ai_control==0 means player-controlled.
    if (_currentActor->ai_control == 0) {
        debug(0, "[COMBAT] -> PHASE_AWAITING_PLAYER for '%s' initiative=%d",
            _currentActor->name.c_str(),
            _currentActor->combatState ? (int)_currentActor->combatState->initiative : -1);
        _phase = PHASE_AWAITING_PLAYER;
        return result;
    }

    // AI-controlled actor: first call returns EV_ACTOR_FOCUSED so the view
    // can redraw the viewport (mirrors GFX_ViewPortUpdate before COMBAT_MoveByAI).
    // The actual AI execution runs on the next executeTurn() call.
    if (_phase != PHASE_AI_TURN) {
        debug(0, "[COMBAT] -> PHASE_AI_TURN (focus) for '%s' initiative=%d",
            _currentActor->name.c_str(),
            _currentActor->combatState ? (int)_currentActor->combatState->initiative : -1);
        _phase = PHASE_AI_TURN;
        return result;
    }

    return result;
}

CombatSession::TurnResult CombatSession::submitPlayerAction(PlayerAction action) {
    TurnResult result;
    if (_phase != PHASE_AWAITING_PLAYER || !_currentActor) {
        debug(0, "[COMBAT] submitPlayerAction: ignored (phase=%s actor=%s)",
            phaseStr(_phase), _currentActor ? _currentActor->name.c_str() : "NULL");
        return result;
    }
    debug(0, "[COMBAT] submitPlayerAction: action=%d actor='%s'",
        (int)action, _currentActor->name.c_str());

    result.actor = _currentActor;
    Data::CombatAction *cs = _currentActor->combatState;

    switch (action) {
    case PA_DONE:
        // Done submenu already applied its own state (Guard/Delay/Quit/Bandage).
        break;
    case PA_FLEE:
        if (cs) {
            cs->fleeing = true;
            cs->endTurn();
        }
        break;
    case PA_TURN: {
        // Mirrors COMBAT_TurnUndead followed by COMBAT_endActorTurn.
        CombatContext turnCtx = makeContext();
        turnUndead(_currentActor, turnCtx, nullptr);
        break;
    }
    case PA_VIEW:
        // View battlefield: no state change; caller loops back to menu.
        break;
    case PA_ATTACK:
    case PA_CAST:
    case PA_USE:
    case PA_MOVE:
        break;
    case PA_QUICK:
        // Continue this activation as AI without rerunning turn-start effects.
        _currentActor->ai_control = true;
        if (cs && cs->target &&
                cs->target->combatSide == _currentActor->combatSide)
            cs->target = nullptr;
        _phase = PHASE_AI_TURN;
        debug(0, "[COMBAT] Quick -> PHASE_AI_TURN for current actor '%s'",
            _currentActor->name.c_str());
        return result;
    case PA_QUICK_ALL:
        // Party quickfight: initiative=20 (normalised to 19 when the actor is
        // reselected) and quickfight for every combatant. The turn is not
        // ended; the actor is reselected and runs as AI.
        if (cs)
            cs->initiative = 20;
        for (uint i = 0; i < _params.roster.size(); ++i) {
            Data::PlayerCharacter *member = _params.roster[i];
            if (!member)
                continue;
            member->ai_control = true;
            if (member->combatState && member->combatState->target &&
                    member->combatState->target->combatSide == member->combatSide)
                member->combatState->target = nullptr;
        }
        break;
    case PA_PARTY_MANUAL:
        // Space: clear ai_control for all party members with npc < 0x80.
        // Does NOT end the turn — return immediately so the menu loops.
        for (uint i = 0; i < _params.roster.size(); ++i) {
            Data::PlayerCharacter *member = _params.roster[i];
            if (member && (uint8)member->npc < 0x80)
                member->ai_control = false;
        }
        return result;

    case PA_AUTOSPELL:
        // Autospell toggle: handled by view layer (presentation only).
        // Does NOT end the turn — return immediately so the menu loops.
        return result;

    default:
        break;
    }

    // The actor's initiative is left as set by the action: actions that
    // consume the turn already called endTurn(); an actor that still has
    // positive initiative (Delay, quickfight-all, timed cast) is reselected.

    // Restore selected-character context set in executeTurn() (mirrors PTR_SELECTED_CHAR = previousSelected).
    _globals.attacker = _previousAttacker;
    _previousAttacker = nullptr;

    // Advance to next actor.
    _currentActor = makeContext().selectNextActor();

    if (_currentActor == nullptr) {
        processRoundEnd();
        _phase = PHASE_ROUND_END;
        result.event = TurnResult::EV_ROUND_END;
        debug(0, "[COMBAT] submitPlayerAction -> EV_ROUND_END");
    } else {
        // Always go through PHASE_PLAYER_TURN so the next actor gets
        // EV_ACTOR_FOCUSED focus/redraw before acting (AI or player).
        _phase = PHASE_PLAYER_TURN;
        debug(0, "[COMBAT] submitPlayerAction -> next actor='%s' side=%d ai=%d phase=PLAYER_TURN",
            _currentActor->name.c_str(),
            (int)_currentActor->combatSide, (int)_currentActor->ai_control);
    }

    return result;
}

void CombatSession::scrollViewport(TilePos target, uint8 radius) {
    _viewport.adjustToInclude(target, radius);
}

void CombatSession::buildFacingTargetList(Data::PlayerCharacter *ch, TargetList &result) {
    if (!ch || !_context)
        return;
    const int idx = _table.findIndex(ch);
    if (idx < 0)
        return;
    const TilePos pos = _table.getTilePos(idx);
    const uint8 iconDim = _table.getSize(idx);
    _context->buildTargetListCore(pos, iconDim, DIR_ANY, 0x7f);
    result = _targetList;
    for (uint i = 0; i < result.entries.size(); ++i)
        result.targetOrder.push_back(result.entries[i].idx);
    debug(0, "[COMBAT] facing targets for '%s': count=%u",
        ch->name.c_str(), (unsigned)result.targetOrder.size());
}

void CombatSession::acknowledgeRoundEnd(bool continueEncounter) {
    if (_phase != PHASE_ROUND_END && _phase != PHASE_COMBAT_END)
        return;
    if (!continueEncounter || _phase == PHASE_COMBAT_END) {
        _phase = PHASE_ENDED;
        return;
    }
    // Resume: next executeTurn() call will start a fresh round.
    _phase = PHASE_PLAYER_TURN;
    _currentActor = nullptr;
}

// -----------------------------------------------------------------------
// Per-battle teardown boundary.

void CombatSession::beginBattle() {
    // Fresh battle generation: any callback/targeting request still carrying a
    // previous generation is now stale and will be dropped.
    ++_battleGeneration;

    // Drop every transient handle from a prior battle on a reused session.
    _currentActor     = nullptr;
    _previousAttacker = nullptr;
    _targetList.clear();
    _globals.reset();      // clouds, membersOnGround, downedMembers, sideCount...
    _table.clear();        // roster handles + occupancy grid
    _roundEnd = RoundEndInfo();
    _exitAtRoundStart = false;
    _outcomeSnapshot = BattleOutcomeSnapshot();
    _phase = PHASE_NONE;

    // A fresh battle starts with a clean effect-set dispatch trace.
    _set7DispatchCount = 0;
    _set15DispatchCount = 0;

    if (_teardownObserver)
        _teardownObserver->onBeginBattle(_battleGeneration);
}

const CombatSession::BattleOutcomeSnapshot &CombatSession::captureOutcome(
        TeardownReason reason) {
    // Read settlement input while the roster is still live; mutate nothing.
    _outcomeSnapshot = BattleOutcomeSnapshot();
    _outcomeSnapshot.captured = true;
    _outcomeSnapshot.reason   = reason;

    makeContext().updateSideCount();
    _outcomeSnapshot.partySideCount = _globals.sideCount[0];
    _outcomeSnapshot.enemySideCount = _globals.sideCount[1];

    // Snapshot surviving party members for the share settlement. Keep the
    // characters themselves intact — this is a reference snapshot, not a move.
    for (int i = 0; i < _params.partyCount &&
            i < (int)_params.roster.size(); ++i) {
        Data::PlayerCharacter *ch = _params.roster[i];
        if (!ch || ch->combatSide != Data::CS_PARTY)
            continue;
        if (ch->healthStatus == Data::S_OKAY ||
                ch->healthStatus == Data::S_ANIMATED ||
                ch->healthStatus == Data::S_RUNNING)
            _outcomeSnapshot.survivors.push_back(ch);
    }

    if (_teardownObserver)
        _teardownObserver->onCaptureOutcome();
    return _outcomeSnapshot;
}

void CombatSession::detachPresentation() {
    // Unbind the spell presenter/targeter so a late aim/target callback cannot
    // re-enter a torn-down session.
    unbindSpellTargeter();
    _spellDelegate  = nullptr;
    _aiDelegate     = nullptr;
    _attackDelegate = nullptr;

    // Invalidate delayed menu/animation events and targeting requests by
    // bumping the battle generation: any in-flight callback carrying the old
    // generation is now stale. This runs BEFORE host monster ownership is
    // released, so no stale callback can dereference a freed monster.
    ++_battleGeneration;

    if (_teardownObserver)
        _teardownObserver->onDetachPresentation();
}

void CombatSession::releaseBattleState() {
    // Clear transient battle state only; persistent character state is kept.
    _currentActor     = nullptr;
    _previousAttacker = nullptr;
    _globals.attacker = nullptr;
    _targetList.clear();

    // Clouds, downed-member records and the on-ground counter are per-battle.
    _globals.clouds.reset();
    _globals.downedMembers.clear();
    _globals.membersOnGround = 0;
    _globals.sideCount[0] = 0;
    _globals.sideCount[1] = 0;

    // Drop roster handles + occupancy/path data (CombatantTable owns none of
    // the characters; it only references them).
    _table.clear();
    _roundEnd = RoundEndInfo();
    _phase = PHASE_ENDED;

    if (_teardownObserver)
        _teardownObserver->onReleaseBattleState();
}

void CombatSession::teardownBattle(TeardownReason reason) {
    // Normal completion / defeat settle before release; quit awards nothing, so
    // it cancels presentation without a settlement snapshot.
    if (reason != TD_QUIT) {
        CombatContext ctx = makeContext();
        _params.rules->battleOver(ctx);
        captureOutcome(reason);
    }
    detachPresentation();
    releaseBattleState();
}

void CombatSession::processRoundEnd() {
    // TIME_AddUnits(1, 1)
    if (_params.advanceClockFn)
        _params.advanceClockFn(_params.advanceClockCtx, 1);

    _globals.turnCounter++;
    updateHostileHealthPercent(_table, _globals);

    for (uint i = 0; i < _params.roster.size(); ++i) {
        Data::PlayerCharacter *ch = _params.roster[i];
        if (!ch)
            continue;

        if (_params.effectRuntime && ch->getEffects())
            _params.effectRuntime->checkEffectSet(
                Data::Effects::ES_SPELL_POST_PROCESS,
                *ch->getEffects(), *ch, &_globals);

        if (Data::Effects::g_effectHandler)
            Data::Effects::g_effectHandler->checkCloudEffect(*ch,
                _params.effectBridge);

        // Dying characters bleed one step per round and die after 9.
        if (ch->healthStatus == Data::S_DYING && ch->combatState) {
            ch->combatState->bleeding++;
            if (ch->combatState->bleeding > 9)
                ch->healthStatus = Data::S_DEAD;
        }
    }

    _roundEnd = RoundEndInfo();
    _roundEnd.teammateDying = checkDoBandage(false, nullptr);

    makeContext().updateSideCount();
    // The counters are bytes and may wrap.
    const bool quietTooLong = _params.rules->options().quietRoundLimit != 0 &&
        (int8)(_globals.turnCounter - _globals.roundLimit) >= 0;
    _roundEnd.exitCombat = (_globals.sideCount[0] == 0 ||
                            _globals.sideCount[1] == 0 || quietTooLong);
    _roundEnd.askContinue = (_globals.sideCount[0] != 0 &&
                             _globals.sideCount[1] == 0);
    debug(0, "[COMBAT] round end: sideCount[PARTY]=%d sideCount[ENEMY]=%d "
        "exitCombat=%d askContinue=%d",
        (int)_globals.sideCount[0], (int)_globals.sideCount[1],
        (int)_roundEnd.exitCombat, (int)_roundEnd.askContinue);
}

bool CombatSession::applyTurnStartEffects(Data::PlayerCharacter *ch) {
    if (!ch || !ch->combatState)
        return false;

    Data::CombatAction &cs = *ch->combatState;

    // Reset per-turn transient fields.
    cs.attackCount     = 0;
    cs.directionChange = 0;
    cs.guarding        = false;

    // Reset the per-activation landed-hit counter here, at the same
    // boundary the original resets attackCount/directionChange/guarding. This
    // keeps rake eligibility (hitsMade[1]==2) scoped to a single activation and
    // independent of attacksLeft.
    _globals.hitsMade[0] = 0;
    _globals.hitsMade[1] = 0;
    _globals.hitsMade[2] = 0;

    // ES7 runs unconditionally before the first initiative gate (ME_ACTOR_START
    // boundary). The trace count advances even without a wired runtime.
    ++_set7DispatchCount;
    if (_params.effectRuntime && ch->getEffects())
        _params.effectRuntime->checkEffectSet(
            Data::Effects::ES_POST_MOVEMENT_TILE,
            *ch->getEffects(), *ch, &_globals);

    // First initiative gate: signed byte, so <= 0 means done/cancelled.
    if ((int8)cs.initiative <= 0)
        return false;

    // Quickfight-all marks the actor with 20; normalise like the original.
    if (cs.initiative == 20)
        cs.initiative = 19;

    return true;
}

void CombatSession::dispatchSet15(Data::PlayerCharacter *ch) {
    // The trace count records the logical set-15 dispatch; the effect runtime
    // only runs when wired and the character carries effects (original gate).
    ++_set15DispatchCount;
    if (_params.effectRuntime && ch && ch->getEffects())
        _params.effectRuntime->checkEffectSet(
            Data::Effects::ES_POISON_CYCLE,
            *ch->getEffects(), *ch, &_globals);
}

bool CombatSession::reportMenuEntry(Data::PlayerCharacter *actor,
                                    MenuEntryEvent event) {
    // Guard the disablement / teardown paths: a disabled actor or a session
    // that is no longer awaiting a turn must not re-dispatch entry effects, so
    // round-end Continue Battle and application-quit teardown stay inert.
    if (!actor || !actor->enabled)
        return false;
    if (!phaseAllowsMenuEntry(_phase))
        return false;

    // Only a logical menu entry (manual entry / action return) re-dispatches
    // set 15; a pure redraw (and the actor-start / activation-done boundaries)
    // dispatch nothing.
    if (!menuEntryDispatchesSet15(event))
        return false;

    dispatchSet15(actor);
    return true;
}

CombatContext CombatSession::makeContext() {
    return CombatContext(_globals, _params, _table, _battlefieldMap, _viewport, _targetList);
}

CombatContext CombatSession::makeContext() const {
    return CombatContext(
        const_cast<CombatGlobals &>(_globals),
        const_cast<CombatParams &>(_params),
        const_cast<CombatantTable &>(_table),
        const_cast<BattlefieldMap &>(_battlefieldMap),
        const_cast<CombatViewport &>(_viewport),
        const_cast<TargetList &>(_targetList));
}

void CombatSession::updateFacing(Data::PlayerCharacter *ch, uint8 direction) {
    if (ch && ch->combatState)
        ch->combatState->direction = direction;
}

void CombatSession::queryGround(Data::PlayerCharacter *ch, uint8 direction,
                                int *outOccupant, uint8 *outTile) const {
    makeContext().getGroundInfo(ch, direction, outOccupant, outTile);
}

uint8 CombatSession::getTilePassability(uint8 tileId) const {
    if (tileId == 0)
        return 0;
    const TilePropertyProvider *props = _battlefieldMap.getTilePropertyProvider();
    if (!props)
        return 1;
    const TileProp *p = props->getTileProp(tileId - 1);
    return p ? (uint8)p->passable : 0;
}

CombatSession::MoveStepResult CombatSession::performMoveStep(
        Data::PlayerCharacter *ch, uint8 direction) {
    MoveStepResult result;
    if (!ch || !ch->combatState) {
        result.kind = MoveStepResult::MS_DISABLED;
        return result;
    }

    int occupant = 0;
    uint8 tileId = 0;
    makeContext().getGroundInfo(ch, direction, &occupant, &tileId);

    if (occupant != 0) {
        result.kind = MoveStepResult::MS_OCCUPIED;
        result.occupantIndex = occupant;
        return result;
    }

    if (tileId == 0x00) {
        result.kind = MoveStepResult::MS_OUT_OF_BOUNDS;
        return result;
    }

    if (ch->combatState->movePoints < getTilePassability(tileId)) {
        result.kind = MoveStepResult::MS_BLOCKED;
        return result;
    }

    const int idx = _table.findIndex(ch);
    if (idx < 0) {
        result.kind = MoveStepResult::MS_DISABLED;
        result.actionComplete = true;
        return result;
    }

    result.fromPos = _table.getTilePos(idx);
    result.toPos = result.fromPos;

    CombatContext ctx = makeContext();
    ctx.handleDisengagementReactions(ch, static_cast<Direction>(direction),
        nullptr, _attackDelegate);
    if (!ch->enabled) {
        ch->combatState->endTurn();
        result.kind = MoveStepResult::MS_DISABLED;
        result.actionComplete = true;
        return result;
    }

    if (!applyMoveStep(ch, direction)) {
        result.kind = MoveStepResult::MS_BLOCKED;
        return result;
    }

    result.toPos = _table.getTilePos(idx);

    // Status check (mirrors checkAndApplyStatus / hasNegativeEffect).
    if (_params.effectRuntime && ch->getEffects()) {
        _params.effectRuntime->checkEffectSet(
            Data::Effects::ES_POST_MOVEMENT_TILE,
            *ch->getEffects(), *ch, &_globals);
    }

    if (!ch->enabled) {
        ch->combatState->endTurn();
        result.kind = MoveStepResult::MS_DISABLED;
        result.actionComplete = true;
    } else if (ch->hasNegativeEffect()) {
        ch->combatState->movePoints = 0;
        result.actionComplete = true;
    }

    return result;
}

bool CombatSession::cancelMove(Data::PlayerCharacter *ch,
                               uint8 origMovePoints, uint8 origDirection,
                               TilePos origPos) {
    if (!ch || !ch->combatState)
        return false;

    // Movement budget and facing are always restored to the MoveMenu-entry
    // values (the origin captured once at beginMove, kept across bump attacks).
    ch->combatState->movePoints = origMovePoints;
    ch->combatState->direction  = origDirection;

    const int idx = _table.findIndex(ch);
    if (idx < 0)
        return false;

    // Attempt placement at the saved origin THROUGH occupancy rules instead of
    // a blind setPosition: if another combatant now stands on the origin, the
    // original failure path is followed (the actor stays where it is, no
    // teleport onto the occupant). The origin's own footprint is still this
    // character (we have not moved it yet), so an occupant slot pointing at a
    // different index is a genuine block.
    const uint8 occupant = _table.getOccupant(origPos); // 1-based, 0 = empty
    if (originBlockedByOther(occupant, idx)) {
        // original failure path: origin is occupied
        scrollViewport(_table.getTilePos(idx), 0);
        return false;
    }

    _table.setPosition(idx, origPos);
    _table.rebuildOccupancy();
    scrollViewport(origPos, 0);
    return true;
}

CombatSession::TryFleeResult CombatSession::trySetFleeing(Data::PlayerCharacter *ch) {
    TryFleeResult result = { true, false };
    if (!ch || !ch->combatState)
        return result;

    CombatContext ctx = makeContext();

    // Build target list against all opposing combatants.
    ctx.buildTargetList(ch, 0xFF);
    const bool hasTargets = !ctx.targetList.targetOrder.empty();

    bool escaped = false;

    if (!hasTargets) {
        escaped = true;
    } else {
        const uint8 requiredMove = calcMoveBudget(ch) >> 1;
        const uint8 opposingReach = getOpposingSideMaxReach(ch, _params.roster);

        if (opposingReach < requiredMove) {
            escaped = true;
        } else if (opposingReach == requiredMove) {
            escaped = (VmInterface::rollDice(1, 2) == 1);
        }
        // opposingReach > requiredMove: escaped stays false
    }

    if (escaped)
        setCharacterStatus(ch, Data::S_RUNNING);
    else if (ch->combatState)
        ch->combatState->endTurn();
    result.escaped = escaped;
    return result;
}

CombatSession::SetStatusResult CombatSession::setCharacterStatus(
        Data::PlayerCharacter *ch, uint8 status) {
    SetStatusResult result = { -1, false };
    if (!ch || !ch->enabled)
        return result;

    result.combatIndex = _table.findIndex(ch);

    ch->enabled      = false;
    ch->healthStatus = status;
    if (status != Data::S_RUNNING)
        ch->hitPoints.current = 0;

    if (result.combatIndex >= 0) {
        _table.setSize(result.combatIndex, 0);
        _table.rebuildOccupancy();
    }

    bool wasCurrent = (ch == _currentActor);
    if (ch->combatState) {
        ch->combatState->endTurn();
        if (wasCurrent) {
            Data::Effects::EffectSystem effectSystem(
                Data::Effects::g_effectHandler, _params.effectBridge,
                _params.effectRuntime);
            effectSystem.removeHpZeroEffects(*ch);
            result.effectsCleared = true;
        }
    }

    return result;
}

void CombatSession::handleCharacterDown(Data::PlayerCharacter *ch) {
    if (!ch || ch->enabled || _phase == PHASE_NONE || _phase == PHASE_ENDED)
        return;

    if (ch->combatState)
        ch->combatState->endTurn();

    const int idx = _table.findIndex(ch);
    if (idx < 0 || _table.getSize(idx) == 0)
        return;

    if (_attackDelegate)
        _attackDelegate->drawCharacterDying(ch);

    const TilePos pos = _table.getTilePos(idx);
    if (ch->combatState && !ch->combatState->notInTeam) {
        bool recorded = false;
        for (uint i = 0; i < _globals.downedMembers.size(); ++i) {
            if (_globals.downedMembers[i].character == ch) {
                recorded = true;
                break;
            }
        }
        if (!recorded) {
            const uint8 savedTile = _battlefieldMap.getRawTile(pos);
            _globals.downedMembers.push_back(
                CombatGlobals::DownedMemberRecord(ch, pos, savedTile));
            ++_globals.membersOnGround;
            const TilePropertyProvider *tiles =
                _battlefieldMap.getTilePropertyProvider();
            const uint8 cloudTile = tiles ? tiles->stinkingCloudTile()
                : (uint8)CloudEffectManager::kTileCloud;
            const uint8 bodyTile = tiles
                ? tiles->bodyTile(ch->healthStatus == Data::S_STONED)
                : (uint8)CombatantTable::TILE_DOWNED_MEMBER;
            if (savedTile != cloudTile)
                _battlefieldMap.setRawTile(pos, bodyTile);
        }
    }

    _table.setSize(idx, 0);
    _table.rebuildOccupancy();
    debug(0, "[COMBAT] down: '%s' index=%d status=%d pos=(%u,%u) "
        "footprint removed, turn ended",
        ch->name.c_str(), idx, (int)ch->healthStatus,
        (unsigned)pos.col, (unsigned)pos.row);

    if (_attackDelegate)
        _attackDelegate->presentViewport(0);
}

bool CombatSession::flee(Data::PlayerCharacter *ch) {
    return trySetFleeing(ch).escaped;
}

CombatSession::TurnResult CombatSession::finishMoveAction(Data::PlayerCharacter *ch) {
    if (ch && ch->combatState)
        ch->combatState->endTurn();
    return submitPlayerAction(PA_NONE);
}

bool CombatSession::isActorTurnComplete(
        const Data::PlayerCharacter *ch) const {
    if (!ch || !ch->enabled || !ch->combatState)
        return true;
    const Data::CombatAction &cs = *ch->combatState;
    return (int8)cs.initiative <= 0 || cs.spellId != 0;
}

bool CombatSession::isMagicSuppressed() const {
    if (!_params.eclMemory)
        return false;
    const ECL::EclLayoutAccess layout = ECL::getOpcodeLayout();
    const uint16 addr = layout.vmField(kVmFieldNoMagicFlag).vmAddr;
    return _params.eclMemory->read8(addr) != 0;
}

bool CombatSession::areCombatItemsSuppressed() const {
    if (!_params.eclMemory)
        return false;
    const ECL::EclLayoutAccess layout = ECL::getOpcodeLayout();
    const uint16 addr =
        layout.vmGlobalField(kVmGlobalFieldNoItemCombatFlag).vmAddr;
    return _params.eclMemory->read8(addr) != 0;
}

bool CombatSession::applyMoveStep(Data::PlayerCharacter *ch, uint8 direction,
                                   void (*viewCallback)(Data::PlayerCharacter *)) {
    if (!ch || !ch->combatState)
        return false;

    Data::CombatAction &cs = *ch->combatState;

    // Diagonal (odd direction) costs 3; orthogonal costs 2.
    const uint8 cost = (direction & 1) ? 3 : 2;
    if (cs.movePoints < cost) {
        cs.movePoints = 0;
        return false;
    }
    cs.movePoints -= cost;

    const int idx = _table.findIndex(ch);
    if (idx < 0)
        return false;

    const TilePos src = _table.getTilePos(idx);
    const TilePos dst((uint8)(src.col + kDirDeltaX[direction]),
                      (uint8)(src.row + kDirDeltaY[direction]));

    // AI-controlled characters use a larger viewport scroll radius and
    // may need a viewport reposition before the move.
    uint8 scrollRadius = 1;
    if (ch->ai_control) {
        scrollRadius = 3;
        // If destination is outside the viewport, scroll to source first.
        if (!_viewport.isTileVisible(dst))
            scrollViewport(src, 2);
    }

    // Erase old entity (presentation — caller's viewCallback handles this).
    // Update authoritative position and rebuild occupancy.
    _table.setPosition(idx, dst);
    _table.rebuildOccupancy();

    // Scroll viewport to destination.
    scrollViewport(dst, scrollRadius);

    // Movement invalidates these action states.
    cs.attackCount     = 0;
    cs.directionChange = 0;

    VmInterface::soundPlay(kSfxStep);

    // Guard reactions (opportunity/counter attacks).
    _context->handleGuardReactions(ch, viewCallback, _attackDelegate);

    // Cloud effects occur after guard reactions, as in the original move flow.
    {
        const TilePropertyProvider *tiles =
            _battlefieldMap.getTilePropertyProvider();
        if (tiles && (_context->touchesTile(ch, 0xFF, tiles->stinkingCloudTile()) ||
                _context->touchesTile(ch, 0xFF, tiles->cloudkillTile())))
            if (Data::Effects::g_effectHandler)
                Data::Effects::g_effectHandler->checkCloudEffect(*ch,
                    _params.effectBridge);
    }

    // Preserve remaining movement unless the character became disabled
    // or acquired a negative effect.
    if (!ch->enabled || ch->hasNegativeEffect())
        cs.movePoints = 0;

    return true;
}

bool CombatSession::confirmAttackNonHostile(Data::PlayerCharacter *attacker,
                                            Data::PlayerCharacter *target) {
    // CHARACTER_isInParty returns a boolean, not the CS_PARTY enum value:
    // the original comparison permits opposing sides without confirmation.
    if (!attacker || !target)
        return true;
    const uint8 targetSide = static_cast<uint8>(target->combatSide);
    const uint8 attackerSide = static_cast<uint8>(attacker->combatSide);
    if (targetSide != attackerSide || attacker->ai_control)
        return true;
    // Same-side attack by player-controlled character: caller must prompt.
    return false;
}

void CombatSession::makePartyHostile() {
    // Mirrors the YES branch of COMBAT_ConfirmAttackNonHostile.
    _globals.combatFlag1 = 1;  // BYTE_COMBAT_ALLY_ATTACK / D_unknownCombatFlag1
    CombatContext allyCtx = makeContext();
    _params.rules->allyAttacked(allyCtx);
    const uint8 loyalNpc = _params.rules->options().loyalNpc;

    for (uint i = 0; i < _params.roster.size(); ++i) {
        Data::PlayerCharacter *member = _params.roster[i];
        if (!member)
            continue;
        if (member->healthStatus == Data::S_OKAY && (uint8)member->npc > 0x7f &&
                (uint8)member->npc != loyalNpc) {
            member->combatSide = Data::CS_ENEMY;
            if (member->combatState)
                member->combatState->target = nullptr;
        }
    }

    makeContext().updateSideCount();
}

bool CombatSession::executeAttackOnTarget(Data::PlayerCharacter *attacker,
                                          Data::PlayerCharacter *target,
                                          bool immediateAttack,
                                          bool nonHostileConfirmed) {
    if (!attacker || !target || !attacker->combatState)
        return false;

    // Hostile-target gate.
    if (immediateAttack && !nonHostileConfirmed &&
            !confirmAttackNonHostile(attacker, target))
        return false;

    // Commit target position.
    attacker->combatState->target = target;

    if (!immediateAttack)
        return true;

    CombatContext ctx = makeContext();

    // Multi-attack sweep path.
    if (executeMultiAttack(attacker, target, ctx, _attackDelegate)) {
        attacker->combatState->endTurn();
        return true;
    }

    // Normal attack path.
    ctx.applyAttackFacingChange(attacker, target);

    // Ranged attack item; only a throwable weapon at range 1 strikes as melee.
    Data::Items::CharacterItem *rangedItem = nullptr;
    Data::ADnDCharacter *adnd = dynamic_cast<Data::ADnDCharacter *>(attacker);
    if (adnd && adnd->hasRangedWeapon() &&
            adnd->getRangedAttackItem(&rangedItem) &&
            adnd->isEquippedRangedWeapon() &&
            ctx.getTargetRange(attacker, target) == 1)
        rangedItem = nullptr;

    bool result = false;
    resolveAttack(attacker, target, false, rangedItem, &result, _attackDelegate);
    return result;
}

} // namespace Combat
} // namespace Goldbox
