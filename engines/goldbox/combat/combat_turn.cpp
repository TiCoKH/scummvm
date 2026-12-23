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

#include "goldbox/combat/combat_turn.h"
#include "goldbox/combat/combat_ai.h"
#include "goldbox/combat/combat_globals.h"
#include "goldbox/combat/combat_state.h"
#include "goldbox/combat/combat_context.h"
#include "goldbox/combat/combat_params.h"
#include "goldbox/combat/combat_damage.h"
#include "goldbox/combat/combatant_table.h"
#include "goldbox/combat/combat_session.h"
#include "goldbox/data/player_character.h"
#include "common/debug.h"
#include "goldbox/data/adnd_character.h"
#include "goldbox/data/effects/effect_runtime.h"
#include "goldbox/data/effects/effect_system.h"
#include "goldbox/data/effects/effect_handler_base.h"
#include "goldbox/data/damage_system.h"
#include "goldbox/spells/spell_casting.h"
#include "goldbox/spells/spell_duration.h"
#include "goldbox/data/effects/character_effects.h"
#include "goldbox/data/rules/rules.h"
#include "goldbox/data/items/base_items.h"
#include "goldbox/data/items/character_item.h"
#include "goldbox/data/items/character_inventory.h"
#include "goldbox/ecl/ecl_memory.h"
#include "goldbox/core/vm_layout.h"
#include "goldbox/data/rules/rules_types.h"
#include "goldbox/vm_interface.h"
#include "common/util.h"

namespace Goldbox {
namespace Combat {

uint8 calcAttackCountWithEvenTurnBonus(uint8 attacks, uint8 turnCounter) {
    if (turnCounter & 1)
        attacks++;
    return attacks >> 1;
}

void recalcPrimaryAttacks(Data::ADnDCharacter *adnd) {
    if (!adnd || !adnd->combatState)
        return;

    CombatContext *ctx = VmInterface::getCombatContext();
    CombatGlobals *globals = ctx ? &ctx->globals : nullptr;
    Data::Effects::EffectRuntime *effectRuntime = ctx ? ctx->params.effectRuntime : nullptr;

    const uint8 oldAttacks = adnd->curPrimaryRoll.attacks;
    adnd->curPrimaryRoll.attacks = adnd->basePrimaryRoll.attacks;

    bool isRanged = false;
    Data::Items::CharacterItem *ammoItem = nullptr;
    adnd->getRangedAttackItem(&ammoItem);

    const Data::Items::CharacterItem *weapon =
        adnd->getEquippedItem(Data::Items::Slot::S_MAIN_HAND);
    bool hasRangedWeapon = weapon && (weapon->prop().missileType != 0);

    uint8 exchangeValue;
    if (hasRangedWeapon) {
        isRanged = true;
        exchangeValue = weapon->prop().fireRate;
        if (exchangeValue < 2)
            exchangeValue = 2;
    } else {
        exchangeValue = adnd->curPrimaryRoll.attacks;
    }

    if (globals) {
        globals->effectSet18.value      = exchangeValue;
        globals->effectSet18.isMovement = false;
    }

    if (effectRuntime && adnd->getEffects())
        effectRuntime->checkEffectSet(Data::Effects::ES_COMBAT_RATE_MODIFIER,
                                      *adnd->getEffects(), *adnd, globals);

    uint8 result = calcAttackCountWithEvenTurnBonus(
        globals ? globals->effectSet18.value : exchangeValue,
        globals ? globals->turnCounter : 0);

    if (isRanged && ammoItem) {
        uint8 cap = (ammoItem->stackSize > 1) ? ammoItem->stackSize : 1;
        if (cap < result)
            result = cap;
    }

    const bool unknownBool = adnd->combatState->unknownBool;
    if (!unknownBool || result < oldAttacks ||
            (unknownBool && result < (uint8)(oldAttacks * 2) && !isRanged))
        adnd->curPrimaryRoll.attacks = result;
}

bool isSideAmbushed(Data::CombatSide side, uint8 ambushFlags) {
    switch (side) {
    case Data::CS_PARTY: return (ambushFlags & 1) != 0;
    case Data::CS_ENEMY: return (ambushFlags & 2) != 0;
    default:             return false;
    }
}

uint8 calcMoveBudget(Data::PlayerCharacter *ch) {
    CombatContext *ctx = VmInterface::getCombatContext();
    CombatGlobals *globals = ctx ? &ctx->globals : nullptr;
    Data::Effects::EffectRuntime *effectRuntime = ctx ? ctx->params.effectRuntime : nullptr;
    ECL::AddressSpace *eclMemory = ctx ? ctx->params.eclMemory : nullptr;
    const VmGlobalLayout *vmLayout = ctx ? ctx->params.vmGlobalLayout : nullptr;

    uint8 moveValue = ch->movement.current;

    // Party characters receive the VM party movement modifier.
    if (ch->combatSide == Data::CS_PARTY && eclMemory && vmLayout) {
        const VmFieldLocation field = vmLayout->field(kVmGlobalFieldPartyMoveModifier);
        if (VmLayout::isValid(field))
            moveValue += eclMemory->read8(field.vmAddr);
    }

    const CombatRules::Options &options =
        (ctx ? *ctx->params.rules : CombatRules::standard()).options();

    // Movement must be within the valid range.
    if (options.clampMovement && (moveValue == 0 || moveValue > 0x60))
        moveValue = 1;

    if (!options.movementUsesRateSet)
        return (uint8)(moveValue * 2);

    // Effect Set 18 operates on movement in doubled units.
    if (globals) {
        globals->effectSet18.value      = moveValue * 2;
        globals->effectSet18.isMovement = true;
    }

    if (effectRuntime && ch->getEffects())
        effectRuntime->checkEffectSet(Data::Effects::ES_COMBAT_RATE_MODIFIER,
                                      *ch->getEffects(),
                                      *ch,
                                      globals);

    if (globals)
        globals->effectSet18.isMovement = false;

    return globals ? globals->effectSet18.value : (uint8)(moveValue * 2);
}

uint8 getOpposingSideMaxReach(const Data::PlayerCharacter *ch,
                              const Common::Array<Data::PlayerCharacter *> &roster) {
    const Data::CombatSide opposingSide =
        (ch->combatSide == Data::CS_PARTY) ? Data::CS_ENEMY : Data::CS_PARTY;

    uint8 maxReach = 0;
    for (uint i = 0; i < roster.size(); ++i) {
        Data::PlayerCharacter *member = roster[i];
        if (!member || !member->enabled || member->combatSide != opposingSide)
            continue;
        const uint8 reach = calcMoveBudget(member) >> 1;
        if (reach > maxReach)
            maxReach = reach;
    }
    return maxReach;
}

void initCharacterTurnState(Data::PlayerCharacter *ch) {
    if (!ch || !ch->combatState)
        return;

    CombatContext *ctx = VmInterface::getCombatContext();
    CombatGlobals *globals = ctx ? &ctx->globals : nullptr;
    Data::Effects::EffectRuntime *effectRuntime = ctx ? ctx->params.effectRuntime : nullptr;
    ECL::AddressSpace *eclMemory = ctx ? ctx->params.eclMemory : nullptr;
    const VmGlobalLayout *vmLayout = ctx ? ctx->params.vmGlobalLayout : nullptr;

    Data::CombatAction &cs = *ch->combatState;

    cs.spellId     = 0;
    cs.canCast     = true;
    if (ctx && ctx->params.rules->options().cloudBlocksCasting) {
        const TilePropertyProvider *tiles = ctx->map.getTilePropertyProvider();
        cs.canCast = !tiles ||
            !ctx->touchesTile(ch, 0xFF, tiles->stinkingCloudTile());
    }
    if (ctx && !ctx->params.rules->canCastSpells(*ch))
        cs.canCast = false;
    cs.canUse      = true;
    cs.unknownBool = false;
    cs.attackId    = 2;

    Data::ADnDCharacter *adnd = dynamic_cast<Data::ADnDCharacter *>(ch);

    recalcPrimaryAttacks(adnd);

    // EFFECT_SET18_EXCHANGE_VALUE = sec_attack; EFFECT_SET18_EXCHANGE_MODE = false.
    // Handlers (HASTE, SLOW, IMMOBILIZED) read/write globals->effectSet18.value.
    uint8 baseAttacks = adnd ? adnd->baseSecondaryRoll.attacks : 1;

    if (globals) {
        globals->effectSet18.value      = baseAttacks;
        globals->effectSet18.isMovement = false;
    }

    if (effectRuntime && ch->getEffects())
        effectRuntime->checkEffectSet(Data::Effects::ES_COMBAT_RATE_MODIFIER,
                                      *ch->getEffects(), *ch, globals);

    if (adnd)
        adnd->curSecondaryRoll.attacks = calcAttackCountWithEvenTurnBonus(
            globals ? globals->effectSet18.value : baseAttacks,
            globals ? globals->turnCounter : 0);

    cs.maxTargets = adnd ? adnd->attackLevel : 1;

    if (!ch->enabled) {
        cs.initiative = 0;
    } else {
        int init = VmInterface::rollDice(1, 6)
                 + (int)ch->getDexSpeedBonus();
        cs.initiative = (uint8)init;
        if ((int8)cs.initiative < 1)
            cs.initiative = 1;
        uint8 ambushFlags = 0;
        if (eclMemory && vmLayout) {
            const VmFieldLocation field =
                vmLayout->field(kVmGlobalFieldCombatIsAmbush);
            if (VmLayout::isValid(field))
                ambushFlags = eclMemory->read8(field.vmAddr);
        }
        if (isSideAmbushed(ch->combatSide, ambushFlags)) {
            const int8 initiativeBeforeAmbush =
                static_cast<int8>(cs.initiative);
            cs.initiative -= 6;
            debug(0, "[COMBAT] ambush: '%s' side=%d flags=0x%02x "
                "initiative=%d->%d",
                ch->name.c_str(), (int)ch->combatSide,
                (unsigned)ambushFlags, (int)initiativeBeforeAmbush,
                (int)(int8)cs.initiative);
        }
        if ((int8)cs.initiative < 0 || cs.initiative > 20)
            cs.initiative = 0;
    }

    cs.movePoints = calcMoveBudget(ch);
}

void initAllTurnStates(Common::Array<Data::PlayerCharacter *> &roster) {
    for (uint i = 0; i < roster.size(); i++)
        initCharacterTurnState(roster[i]);
}

Data::PlayerCharacter *selectNextActor(
        const Common::Array<Data::PlayerCharacter *> &roster,
        const CombatGlobals &globals) {
    // The original does not gate on side counts here: the round plays out
    // and DIALOG_CombatEnd decides whether combat is over.
    (void)globals;

    // Find the character with the highest positive initiative that has not
    // yet acted (initiative <= 0 as a signed byte means done/cancelled).
    // Every roster member consumes a 1d100 roll, and ties are broken by a
    // higher roll winning. Mirrors original COMBAT_SelectNextActor.
    Data::PlayerCharacter *best = nullptr;
    uint8 bestInitiative = 0;
    uint8 bestRoll = 0;

    for (uint i = 0; i < roster.size(); i++) {
        Data::PlayerCharacter *ch = roster[i];
        if (!ch || !ch->combatState)
            continue;
        const uint8 init = ch->combatState->initiative;
        const uint8 roll = (uint8)VmInterface::rollDice(1, 100);
        if ((int8)init <= 0) {
            debug(0, "[selectNextActor]   [%u] '%s' side=%d ai=%d "
                "enabled=%d hp=%d status=%d init=done",
                i, ch->name.c_str(), (int)ch->combatSide,
                (int)ch->ai_control, (int)ch->enabled,
                ch->hitPoints.current, (int)ch->healthStatus);
            continue;
        }
        debug(0, "[selectNextActor]   [%u] '%s' side=%d ai=%d "
            "enabled=%d hp=%d status=%d init=%d",
            i, ch->name.c_str(), (int)ch->combatSide,
            (int)ch->ai_control, (int)ch->enabled,
            ch->hitPoints.current, (int)ch->healthStatus, (int)init);
        if ((int8)bestInitiative < (int8)init)
            bestRoll = roll;
        if ((int8)bestInitiative <= (int8)init && bestRoll <= roll) {
            bestInitiative = init;
            bestRoll = roll;
            best = ch;
        }
    }
    debug(0, "[selectNextActor] -> '%s' init=%d roll=%d",
        best ? best->name.c_str() : "NULL", (int)bestInitiative, (int)bestRoll);
    return best;
}

void resolveAttack(Data::PlayerCharacter *attacker,
                   Data::PlayerCharacter *target,
                   bool useBehindAC,
                   Data::Items::CharacterItem *item,
                   bool *result,
                   CombatViewDelegate *view) {
    CombatContext *ctx = VmInterface::getCombatContext();
    if (!ctx || !attacker || !target || !attacker->combatState ||
            !target->combatState || !result) {
        warning("[ATTACK] resolveAttack: missing combat context or actor state");
        return;
    }

    Data::CombatAction &acs = *attacker->combatState;
    Data::CombatAction &tcs = *target->combatState;

    const CombatRules::Options &options = ctx->params.rules->options();
    if (options.quietRoundLimit)
        ctx->globals.roundLimit =
            (uint8)(ctx->globals.turnCounter + options.quietRoundLimit);

    // Phase 1: turn target toward attacker when appropriate.
    if (tcs.attackCount < options.turnToAttackerLimit && !useBehindAC) {
        uint8 targetFacing = (uint8)ctx->getFacingToward(target, attacker);
        if (ctx->isCharacterInBounds(target, false)) {
            if (view)
                view->updateCharacterFacingAndRedraw(target, targetFacing, 0, false);
        } else {
            tcs.direction = targetFacing;
        }
    }

    // Phase 2: turn attacker toward target.
    uint8 attackerFacing = (uint8)ctx->getFacingToward(attacker, target);
    acs.direction = attackerFacing;

    if (view) {
        view->drawCombatInfo(attacker);
        view->updateCharacterFacingAndRedraw(attacker, attackerFacing, 1, false);
    }

    // Phase 3: store target.
    acs.target = target;

    // Phase 4: animate explicitly supplied item.
    if (item && view)
        view->animateRangedAttack(attacker, target, item);

    // Phase 5: animate an equipped sling.
    Data::ADnDCharacter *adnd = dynamic_cast<Data::ADnDCharacter *>(attacker);
    debug(0, "[ATTACK] '%s' -> '%s': range=%u slot=%u attacks=%u/%u hp=%d view=%d",
        attacker->name.c_str(), target->name.c_str(),
        (unsigned)ctx->getTargetRange(attacker, target),
        (unsigned)acs.attackId,
        adnd ? (unsigned)adnd->curPrimaryRoll.attacks : 0,
        adnd ? (unsigned)adnd->curSecondaryRoll.attacks : 0,
        (int)target->hitPoints.current, view != nullptr);
    if (adnd) {
        Data::Items::CharacterItem *weapon =
            adnd->getEquippedItem(Data::Items::Slot::S_MAIN_HAND);
        if (weapon && weapon->typeIndex >= options.firstMissileWeapon &&
                weapon->typeIndex <= options.lastMissileWeapon && view)
            view->animateRangedAttack(attacker, target, weapon);
    }

    // Phase 6: default result.
    *result = true;

    // Phase 7: resolve attack sequence if attacker has attacks remaining.
    if (adnd &&
        (adnd->curPrimaryRoll.attacks != 0 || adnd->curSecondaryRoll.attacks != 0)) {

        Data::PlayerCharacter *savedSelected = ctx->globals.attacker;
        ctx->globals.attacker = attacker;

        resolveAttackSequence(attacker, target, useBehindAC, result, view);

        // Phase 8: consume supplied item stack.
        if (item) {
            if (item->stackSize > 0) {
                const uint8 used = options.missilePerAttack
                    ? ctx->globals.attackDisplayCount[1] : 1;
                item->stackSize -= MIN<uint8>(used, item->stackSize);
            }

            if (item->stackSize == 0) {
                // A thrown weapon that also strikes (missile flags 0x04 and
                // 0x10: a spear, a hand axe) lands on the field; darts,
                // javelins and flasks are gone, as is a weapon marked as spent.
                CombatGlobals &globals = ctx->globals;
                const bool lands = attacker->combatSide == Data::CS_PARTY &&
                    ctx->params.rules->canPickUpAgain(*item);
                if (lands &&
                        globals.thrownItems.size() < CombatGlobals::kMaxThrownItems) {
                    Data::Items::CharacterItem landed = *item;
                    landed.readied = 0;
                    globals.thrownItems.push_back(landed);
                }
                adnd->removeItem(item);
            }
        }

        // Phase 9: recalculate combat stats.
        adnd->recalcCombatStats();

        ctx->globals.attacker = savedSelected;
    }

    // Phase 10: post-attack cleanup, then reset turn-action state.
    if (*result) {
        acs.attackId    = 0;
        acs.unknownBool = false;
        acs.target      = nullptr;
        if (adnd) {
            adnd->curPrimaryRoll.attacks   = 0;
            adnd->curSecondaryRoll.attacks = 0;
        }
        acs.endTurn();
    }

    // Phase 11: clear the attack pose, then redraw the ready icon if visible.
    if (view) {
        view->updateCharacterFacingAndRedraw(attacker, acs.direction, 1, true);
        if (ctx->isCharacterInBounds(attacker, false))
            view->updateCharacterFacingAndRedraw(
                attacker, acs.direction, 0, false);
    }
}

void resolveAttackSequence(Data::PlayerCharacter *attacker,
                           Data::PlayerCharacter *target,
                           bool useBehindAC,
                           bool *result,
                           CombatViewDelegate *view) {
    CombatContext *ctx = VmInterface::getCombatContext();
    CombatGlobals &globals = ctx->globals;
    Data::Effects::EffectRuntime *effectRuntime = ctx->params.effectRuntime;

    bool attackHit = false;
    bool stopAttacking = false;
    bool attackerDown = false;

    *result = false;
    globals.attacksLeft = 0;
    globals.attackRollSlots[1] = 0;
    globals.attackRollSlots[2] = 0;
    globals.attackDisplayCount[1] = 0;
    globals.attackDisplayCount[2] = 0;
    globals.damage = 0;

    Data::ADnDCharacter *adnd = dynamic_cast<Data::ADnDCharacter *>(attacker);
    Data::CombatAction &cs = *attacker->combatState;
    cs.unknownBool = true;

    // ----------------------------------------------------------------
    // Fast path: target already incapacitated.
    // ----------------------------------------------------------------
    if (target->hasNegativeEffect()) {
        // Find the highest slot that still has attacks.
        while (cs.attackId > 0 && adnd->getCurRoll(cs.attackId).attacks == 0)
            --cs.attackId;

        ++globals.attackDisplayCount[cs.attackId];

        VmInterface::soundPlay(kSfxImpact);

        // ProcessAttackResult(att, def, 3, hpCur + 5, 1, True): one cruel
        // blow of hp + 5 damage.
        const uint8 slayDamage = (uint8)MIN<int>(
            (int)target->hitPoints.current + 5, 255);
        globals.damage = slayDamage;
        applyDamage(*ctx, target, slayDamage, DAMAGE_NORMAL, false,
            effectRuntime);
        if (view)
            view->drawAttackResult(attacker, target, 3, slayDamage, 1, 1);
        if (!target->enabled && g_combatSession)
            g_combatSession->handleCharacterDown(target);

        if (Data::Effects::CharacterEffects *fx = attacker->getEffects()) {
            uint8 blurId = Data::Rules::getBlurEffectId();
            if (blurId != Data::Rules::EFFECT_ID_NONE)
                while (fx->hasEffect(blurId))
                    fx->eraseEffectById(blurId);
        }

        adnd->curPrimaryRoll.attacks   = 0;
        adnd->curSecondaryRoll.attacks = 0;

        *result = true;

    // ----------------------------------------------------------------
    // Normal attack sequence.
    // ----------------------------------------------------------------
    } else {
        // Large-target weapon swap: replace primary damage profile.
        const Data::Items::CharacterItem *weapon =
            adnd ? adnd->getEquippedItem(Data::Items::Slot::S_MAIN_HAND) : nullptr;
        if (weapon && adnd &&
            (target->iconDimension > 0x80 || (target->iconDimension & 7) > 1)) {
            const Data::Items::ItemProperty &props = weapon->prop();
            int8 oldBonus = props.dmgSmallMed.bonus;
            adnd->curPrimaryRoll.action.roll.diceNum   = props.dmgLarge.dices;
            adnd->curPrimaryRoll.action.roll.diceSides = props.dmgLarge.sides;
            adnd->curPrimaryRoll.action.modifier       = adnd->curPrimaryRoll.action.modifier
                                                         - oldBonus + props.dmgLarge.bonus;
        }

        Data::ADnDCharacter *targetAdnd = dynamic_cast<Data::ADnDCharacter *>(target);
        if (targetAdnd)
            targetAdnd->recalcCombatStats();

        if (effectRuntime && target->getEffects())
            effectRuntime->checkEffectSet(Data::Effects::ES_ALIGN_PROTECTION,
                                          *target->getEffects(), *target, &globals);

        // Backstab check.
        bool backstab = ctx->checkBackstab(attacker, target);

        // DoAttack: from behind when the defender was attacked more than
        // once, the attacker is at its back and its flank spread is above 4.
        const Data::CombatAction &tcs = *target->combatState;
        if (!backstab && tcs.attackCount > 1) {
            Direction facing = ctx->getFacingToward(attacker, target);
            if (facing == (Direction)tcs.direction && tcs.directionChange > 4)
                useBehindAC = true;
        }

        // DoAttack defense, stored 60-based (higher is harder to hit): lower
        // than acBehind on a backstab, acBehind from behind, else acCur.
        const uint8 rearAC = targetAdnd ? targetAdnd->armorClassRear
                                        : target->armorClass.current;
        uint8 targetAC;
        if (backstab)
            targetAC = (uint8)MAX<int>((int)rearAC -
                ctx->params.rules->options().backstabArmorPenalty, 0);
        else if (useBehindAC)
            targetAC = rearAC;
        else
            targetAC = target->armorClass.current;

        adjustAcForFacingAndRange(attacker, target, &targetAC);

        uint8 attackResultMode = backstab ? 2 : (useBehindAC ? 1 : 0);

        // ----------------------------------------------------------------
        // Per-slot attack loop: slot 2 down to slot 1.
        // ----------------------------------------------------------------
        for (uint8 slot = cs.attackId; slot != 0; --slot) {
            while (adnd->getCurRoll(slot).attacks != 0 && !stopAttacking) {
                --adnd->getCurRoll(slot).attacks;
                cs.attackId = slot;
                ++globals.attackDisplayCount[slot];

                bool hit = rollToHit(attacker, target, targetAC);
                debug(0, "[ATTACK] '%s' -> '%s': slot=%u roll=%u thac0=%d ac=%d hit=%d",
                    attacker->name.c_str(), target->name.c_str(),
                    (unsigned)slot, (unsigned)globals.attackRoll,
                    60 - (int)attacker->thac0.current, 60 - (int)targetAC, hit);

                if (hit || target->hasNegativeEffect()) {
                    ++globals.attackRollSlots[slot];
                    // Accumulate landed hits for the whole activation
                    // (rake eligibility). attackRollSlots is zeroed per attack
                    // resolution; hitsMade is reset only at activation start.
                    if (slot <= 2)
                        ++globals.hitsMade[slot];
                    VmInterface::soundPlay(kSfxImpact);
                    attackHit = true;

                    rollAttackDamage(attacker, target, slot);

                    if (view)
                        view->drawAttackResult(attacker, target, attackResultMode,
                                               globals.damage, globals.damage,
                                               hit ? 1 : 0);

                    if (target->enabled && effectRuntime && attacker->getEffects() &&
                            (globals.damage > 0 ||
                             !ctx->params.rules->options().effectsChangeDamage))
                        effectRuntime->checkEffectSet(
                                static_cast<Data::Effects::EffectSet>(slot + 1),
                                *attacker->getEffects(), *attacker, &globals);

                    // Mirrors COMBAT_ApplyDamageMessage: the hit result is
                    // shown before COMBAT_HandleDeathOnMap removes the target.
                    if (!target->enabled) {
                        stopAttacking = true;
                        if (g_combatSession)
                            g_combatSession->handleCharacterDown(target);
                        if (weapon && ctx->params.rules->stopsWhenTargetFalls(*weapon))
                            adnd->getCurRoll(slot).attacks = 0;
                    }

                    // An effect of the target can fell the attacker.
                    if (!attacker->enabled &&
                            ctx->params.rules->options().fallenAttackerStops) {
                        attackerDown = true;
                        adnd->getCurRoll(slot).attacks = 0;
                    }
                }
            }
        }

        if (!attackHit) {
            VmInterface::soundPlay(kSfxMiss);
            if (view)
                view->drawAttackResult(attacker, target, attackResultMode,
                    0, 0, 0);
        }

        // All slots exhausted?
        *result = true;
        for (uint8 id = 1; id <= 2; ++id) {
            if (adnd->getCurRoll(id).attacks != 0) {
                *result = false;
                break;
            }
        }

        if (attackerDown)
            *result = true;

        cs.maxTargets = 0;
    }
}

void rollAttackDamage(Data::PlayerCharacter *attacker,
                      Data::PlayerCharacter *target,
                      uint8 slot) {
    CombatContext *ctx = VmInterface::getCombatContext();
    CombatGlobals &globals = ctx->globals;

    Data::ADnDCharacter *adnd = dynamic_cast<Data::ADnDCharacter *>(attacker);
    if (!adnd)
        return;

    const Data::CombatRoll &roll = adnd->getCurRoll(slot);
    int total = 0;
    for (uint i = 0; i < roll.action.roll.diceNum; i++)
        total += VmInterface::rollDice(1, roll.action.roll.diceSides);
    total += roll.action.modifier;
    const bool effectsChangeDamage =
        ctx->params.rules->options().effectsChangeDamage;
    const int minimum = effectsChangeDamage ? 0 : 1;
    if (total < minimum)
        total = minimum;

    const int backstabFactor = ctx->checkBackstab(attacker, target)
        ? ctx->params.rules->backstabFactor(*adnd) : 1;
    if (effectsChangeDamage)
        globals.damage = (uint8)MIN(total, 255);
    else
        total *= backstabFactor;

    globals.behaviorFlags = 0;

    if (Data::Effects::EffectRuntime *er = ctx->params.effectRuntime) {
        if (Data::Effects::CharacterEffects *fx = attacker->getEffects())
            er->checkEffectSet(Data::Effects::ES_ATTACKER_OFFENSE, *fx, *attacker, &globals);
        if (Data::Effects::CharacterEffects *fx = target->getEffects())
            er->checkEffectSet(Data::Effects::ES_DEFENDER_REACTIVE, *fx, *target, &globals);
    }

    if (effectsChangeDamage) {
        total = globals.damage * backstabFactor;
        globals.behaviorFlags = 0;
        if (!target->enabled) {
            globals.damage = 0;
            return;
        }
    }

    globals.damage = (uint8)CLIP(total, minimum, 255);
    const DamageResult damageResult = applyDamage(*ctx, target,
        globals.damage, DAMAGE_NORMAL, false, ctx->params.effectRuntime);
    debug(0, "[ATTACK] damage to '%s': rolled=%u applied=%u hp=%d enabled=%d",
        target->name.c_str(), (unsigned)globals.damage,
        (unsigned)damageResult.finalDamage, (int)target->hitPoints.current,
        target->enabled);
    globals.damage = damageResult.finalDamage;
}

void adjustAcForFacingAndRange(Data::PlayerCharacter *attacker,
                               Data::PlayerCharacter *target,
                               uint8 *targetAC) {
    CombatContext *ctx = VmInterface::getCombatContext();
    if (!ctx || !targetAC || !target->combatState)
        return;

    // ModifyDefenseForDistance: a ranged weapon's subrange is
    // (range - 1) div 3; defense rises by 2 beyond one subrange and by 3 more
    // beyond two. Melee (subrange = distance) adds nothing.
    int dist = ctx->getTargetRange(attacker, target);
    int subrange = dist;

    Data::ADnDCharacter *adnd = dynamic_cast<Data::ADnDCharacter *>(attacker);
    const Data::Items::CharacterItem *weapon =
        adnd ? adnd->getEquippedItem(Data::Items::Slot::S_MAIN_HAND) : nullptr;
    if (weapon && weapon->prop().missileType != 0)
        subrange = ((int)weapon->prop().range - 1) / 3;

    if (dist - subrange > 0) {
        dist -= subrange;
        *targetAC += 2;
    }

    if (dist - subrange > 0)
        *targetAC += 3;
}

bool rollToHit(Data::PlayerCharacter *attacker,
               Data::PlayerCharacter *defender,
               uint8 targetAC) {
    CombatContext *ctx = VmInterface::getCombatContext();
    CombatGlobals &globals = ctx->globals;
    Data::Effects::EffectRuntime *effectRuntime = ctx->params.effectRuntime;
    ECL::AddressSpace *eclMemory = ctx->params.eclMemory;
    const VmGlobalLayout *vmLayout = ctx->params.vmGlobalLayout;

    // Remove Blur from attacker before rolling.
    if (Data::Effects::CharacterEffects *fx = attacker->getEffects()) {
        uint8 blurId = Data::Rules::getBlurEffectId();
        if (blurId != Data::Rules::EFFECT_ID_NONE)
            while (fx->hasEffect(blurId))
                fx->eraseEffectById(blurId);
    }

    globals.attackRoll = (uint8)VmInterface::rollDice(1, 20);

    // Natural 1 always misses.
    if (globals.attackRoll <= 1)
        return false;

    // Natural 20 is promoted to 100 for the hit comparison.
    if (globals.attackRoll == 20)
        globals.attackRoll = 100;

    // Attacker effect set 10, then defender effect set 16.
    if (effectRuntime) {
        if (Data::Effects::CharacterEffects *fx = attacker->getEffects())
            effectRuntime->checkEffectSet(Data::Effects::ES_ATTACKER_TO_HIT,
                                          *fx, *attacker, &globals);
        if (Data::Effects::CharacterEffects *fx = defender->getEffects())
            effectRuntime->checkEffectSet(Data::Effects::ES_DEFENDER_TO_HIT,
                                          *fx, *defender, &globals);
    }

    // Read side-specific THAC0/damage bonus from VM globals.
    int8 thac0Bonus = 0;
    if (eclMemory && vmLayout) {
        const VmGlobalFieldId fieldId = (attacker->combatSide == Data::CS_PARTY)
            ? kVmGlobalFieldPartyThac0DmgBonus
            : kVmGlobalFieldMonsterThac0Bonus;
        const VmFieldLocation loc = vmLayout->field(fieldId);
        if (VmLayout::isValid(loc))
            thac0Bonus = (int8)eclMemory->read8(loc.vmAddr);
    }

    // (int8)attackRoll >= 0 guard mirrors the original signed comparison.
    if ((int8)globals.attackRoll < 0)
        return false;

    // AttackRoll: roll + thac0Cur + zmod >= defense, all stored 60-based.
    return (int)targetAC <= (int)attacker->thac0.current
                          + (int)thac0Bonus
                          + (int)globals.attackRoll;
}

bool executeMultiAttack(Data::PlayerCharacter *attacker,
                        Data::PlayerCharacter *selectedTarget,
                        CombatContext &ctx,
                        CombatViewDelegate *view) {
    if (!attacker || !attacker->combatState || !selectedTarget)
        return false;

    Data::CombatAction &cs = *attacker->combatState;
    Data::ADnDCharacter *adnd = dynamic_cast<Data::ADnDCharacter *>(attacker);
    const Data::ADnDCharacter *selectedAdnd =
        dynamic_cast<const Data::ADnDCharacter *>(selectedTarget);
    if (!adnd || !selectedAdnd)
        return false;

    // SweepAttempt: only against foes under 1 HD (levelHighest 0), when the
    // sweep budget (attack level) exceeds the current attacks.
    if (adnd->curPrimaryRoll.attacks >= cs.maxTargets)
        return false;

    if (!selectedTarget->enabled || selectedAdnd->highestLevel != 0)
        return false;

    if (ctx.getTargetRange(attacker, selectedTarget) != 1)
        return false;

    ctx.buildTargetList(attacker, 1);
    const uint8 targetCount = (uint8)ctx.targetList.targetOrder.size();

    // Find the selected target's position and count the level-0 enemies.
    uint8 selectedIdx    = 0;
    uint8 eligibleCount  = 0;

    for (uint8 i = 0; i < targetCount; ++i) {
        Data::PlayerCharacter *candidate =
            ctx.table.getCharacter(ctx.targetList.targetOrder[i]);
        if (!candidate)
            continue;

        if (candidate == selectedTarget)
            selectedIdx = i;

        const Data::ADnDCharacter *candAdnd =
            dynamic_cast<const Data::ADnDCharacter *>(candidate);
        if (candAdnd && candAdnd->highestLevel == 0)
            ++eligibleCount;
    }

    // More weak foes around than current attacks.
    if (eligibleCount <= adnd->curPrimaryRoll.attacks)
        return false;

    if (eligibleCount > cs.maxTargets)
        eligibleCount = cs.maxTargets;

    if (view)
        view->showSweep(attacker);

    // Move the selected target to the front of the target order so it is
    // always attacked first. This is a swap, not a shift.
    if (targetCount > 0 &&
        ctx.table.getCharacter(ctx.targetList.targetOrder[0]) != selectedTarget) {
        const int tableIdx = ctx.table.findIndex(selectedTarget);
        if (tableIdx >= 0) {
            ctx.targetList.targetOrder[selectedIdx] =
                ctx.targetList.targetOrder[0];
            ctx.targetList.targetOrder[0] = (uint8)tableIdx;
        }
    }

    // Attack each eligible target once. The loop iterates the full target
    // list while eligibleCount limits how many valid targets receive attacks.
    for (uint8 i = 0; i < targetCount; ++i) {
        if (eligibleCount == 0)
            break;

        Data::PlayerCharacter *currentTarget =
            ctx.table.getCharacter(ctx.targetList.targetOrder[i]);
        const Data::ADnDCharacter *curAdnd =
            dynamic_cast<const Data::ADnDCharacter *>(currentTarget);
        if (!curAdnd || curAdnd->highestLevel != 0)
            continue;

        ctx.applyAttackFacingChange(attacker, currentTarget);

        // One primary attack per target (curAttacks := 1).
        adnd->curPrimaryRoll.attacks = 1;

        bool attackResult = false;
        resolveAttack(attacker, currentTarget, false, nullptr, &attackResult, view);

        --eligibleCount;
    }

    return true;
}

void surrenderSetup(Data::PlayerCharacter *ch) {
    Data::Effects::CharacterEffects *fx = ch ? ch->getEffects() : nullptr;
    if (!fx)
        return;
    fx->eraseEffectById(0x4A);
    fx->eraseEffectById(0x4B);
}

bool checkSurrender(Data::PlayerCharacter *ch,
                    CombatContext &ctx,
                    AiMoveViewDelegate *view) {
    if (!ch || !ch->combatState)
        return false;

    Data::CombatAction &cs = *ch->combatState;
    CombatGlobals &globals  = ctx.globals;

    cs.moralFailure = false;

    // Remove surrender-state effects before evaluation.
    const bool endsAiEffects = ctx.params.rules->options().moraleEndsAiEffects;
    if (endsAiEffects)
        surrenderSetup(ch);

    // Already fleeing: cannot surrender normally.
    if (cs.fleeing) {
        // TODO: show "is forced to flee".
        cs.moralFailure = true;
        return false;
    }

    // Only NPC values with bit 7 set (unsigned > 0x7F) participate.
    if ((uint8)ch->npc <= 0x7F)
        return false;

    // Initial morale modifier from NPC value; cap at 0x66 → 0.
    globals.moraleModifier = (int8)(ch->npc * 2);
    if ((uint8)globals.moraleModifier > 0x66)
        globals.moraleModifier = 0;

    // First effect-set evaluation (ES_SIMPLE_BLESS_CURSE = 17).
    // Handlers may modify globals.moraleModifier.
    if (ctx.params.effectRuntime && ch->getEffects())
        ctx.params.effectRuntime->checkEffectSet(
            Data::Effects::ES_SIMPLE_BLESS_CURSE,
            *ch->getEffects(), *ch, &globals);

    // First morale gate: proceed when modifier < HP-loss% or modifier == 0.
    const uint8 hpLossPercent = (ch->hitPoints.max > 0)
        ? (uint8)(100 - ((uint16)ch->hitPoints.current * 100) / ch->hitPoints.max)
        : 100;

    if ((uint8)globals.moraleModifier >= hpLossPercent && globals.moraleModifier != 0)
        return false;

    // Replace modifier with global handicap value and re-evaluate.
    globals.moraleModifier = (int8)globals.handicapValue;

    if (ctx.params.effectRuntime && ch->getEffects())
        ctx.params.effectRuntime->checkEffectSet(
            Data::Effects::ES_SIMPLE_BLESS_CURSE,
            *ch->getEffects(), *ch, &globals);

    // Second morale gate: party characters bypass the threshold comparison.
    if (ch->combatSide != Data::CS_PARTY) {
        uint8 moraleThreshold = 0;
        if (ctx.params.eclMemory && ctx.params.vmGlobalLayout) {
            const VmFieldLocation loc =
                ctx.params.vmGlobalLayout->field(kVmGlobalFieldMoraleThreshold);
            if (VmLayout::isValid(loc))
                moraleThreshold = ctx.params.eclMemory->read8(loc.vmAddr);
        }
        const uint8 thresholdValue = (uint8)(100 - moraleThreshold);
        if ((uint8)globals.moraleModifier >= thresholdValue && globals.moraleModifier != 0)
            return false;
    }

    // Compare movement reach against opposing side.
    const uint8 opposingReach = getOpposingSideMaxReach(ch, ctx.params.roster);
    const uint8 movementReach = calcMoveBudget(ch) >> 1;

    if (movementReach < opposingReach) {
        // Cannot escape: surrender if intelligent enough.
        if (ch->abilities.intelligence.current > 5) {
            if (view)
                view->showSurrenders(ch);
            if (g_combatSession)
                g_combatSession->setCharacterStatus(ch, Data::S_UNCONSCIOUS);
            // End actor turn.
            cs.endTurn();
            return true;
        }
    } else {
        // Can be reached: moral failure, remove surrender effects.
        cs.moralFailure = true;
        if (endsAiEffects)
            surrenderSetup(ch);
    }

    return false;
}

bool useSpell(Data::PlayerCharacter *actor,
              uint8 spellId,
              bool aiControl,
              CastSpellViewDelegate *view,
              bool fromMagicItem) {
    Spells::SpellCastingService *service = Spells::g_spellCasting;
    CombatContext *cc = VmInterface::getCombatContext();
    if (!actor || spellId == 0 || !service || !cc) {
        warning("Combat::useSpell: missing actor, spell, service or context");
        return false;
    }

    // Magic.CastSpellNC announces only memorized casts; item use is
    // announced by the caller (ViewChar.UseItem).
    if (view && !fromMagicItem)
        view->showSpellMessage(actor, VmInterface::getString("combat.castsspell"));

    Data::Effects::EffectSystem effectSystem(Data::Effects::g_effectHandler,
        cc->params.effectBridge, cc->params.effectRuntime);
    Data::DamageSystem damageSystem(cc->params.effectBridge);

    Spells::SpellContext ctx;
    ctx.caster = actor;
    ctx.inCombat = true;
    ctx.aiControl = aiControl;
    ctx.fromMagicItem = fromMagicItem;
    ctx.casterLevel =
        Spells::getSpellCastingLevel(actor, spellId, fromMagicItem);
    ctx.effectSystem = &effectSystem;
    ctx.damageSystem = &damageSystem;
    ctx.combat = &cc->globals;
    ctx.aimer = view ? view->getSpellAimer() : nullptr;

    // Forwards the post-targeting presentation block to the view.
    struct CastObserver : public Spells::ISpellCastObserver {
        CastSpellViewDelegate *view;
        explicit CastObserver(CastSpellViewDelegate *v) : view(v) {}
        void onSpellTargeted(Data::PlayerCharacter *caster, uint8 id,
                             TilePos target) override {
            if (view)
                view->showSpellCastEffect(caster, id, target);
        }
        void onSpellMessage(Data::PlayerCharacter *caster,
                            const Common::String &text) override {
            if (view)
                view->showSpellMessage(caster, text);
        }
        void onSpellProjectile(Data::PlayerCharacter *caster,
                               Data::PlayerCharacter *target) override {
            if (view)
                view->showSpellProjectile(caster, target);
        }
        int onSpellOption(const Common::String &prompt,
                          const Common::StringArray &options) override {
            return view ? view->askSpellOption(prompt, options) : -1;
        }
        uint onSpellNumber(const Common::String &prompt, uint max) override {
            return view ? view->askSpellNumber(prompt, max) : 0;
        }
    } observer(view);
    ctx.observer = &observer;

    const Common::Array<Data::PlayerCharacter *> &roster = cc->params.roster;
    for (uint i = 0; i < roster.size(); ++i) {
        Data::PlayerCharacter *member = roster[i];
        if (!member || !member->enabled)
            continue;
        if (member->combatSide == actor->combatSide)
            ctx.allies.push_back(member);
        else
            ctx.enemies.push_back(member);
    }

    // BYTE_SPELL_INPORCESS is visible to handlers for the whole cast.
    cc->globals.activeSpellId = spellId;
    cc->globals.usingItem = fromMagicItem;
    Spells::SpellCastResult result(Spells::CAST_ABORTED);
    for (;;) {
        result = service->castSpell(ctx,
            static_cast<Data::Spells::Spells>(spellId));
        if (result.status != Spells::CAST_ABORTED)
            break;
        // Targeting failed: a player may retry, the AI gives up at once.
        if (aiControl || !ctx.aimer || !view || view->confirmAbortSpell())
            break;
    }
    cc->globals.activeSpellId = 0;
    cc->globals.usingItem = false;
    cc->globals.multiTarget = false;

    debug(0, "[SPELL] '%s': spell=%u item=%d level=%u status=%d",
        actor->name.c_str(), (unsigned)spellId, fromMagicItem,
        (unsigned)ctx.casterLevel, (int)result.status);
    if (result.status == Spells::CAST_OK)
        return true;

    // Targeting failed: ACTION_UseSpell aborts the cast and the spell is lost.
    if (result.status == Spells::CAST_ABORTED) {
        if (view)
            view->showSpellMessage(nullptr, VmInterface::getString("combat.spellaborted"));
        if (!fromMagicItem)
            actor->removeMemorizedSpell(spellId);
    }
    return false;
}

bool resolvePendingSpell(Data::PlayerCharacter *actor,
                         bool aiControl,
                         CastSpellViewDelegate *view) {
    if (!actor || !actor->combatState || actor->combatState->spellId == 0)
        return false;

    const uint8 spellId = actor->combatState->spellId;
    actor->combatState->spellId = 0;
    useSpell(actor, spellId, aiControl, view);
    actor->combatState->endTurn();
    return true;
}

bool castSpell(Data::PlayerCharacter *actor,
               uint8 spellId,
               bool aiControl,
               CastSpellViewDelegate *view) {
    if (!actor || !actor->combatState || spellId == 0)
        return false;

    const Common::Array<Data::Spells::SpellEntry> &spells =
        Data::Rules::getSpellEntries();
    if (spellId >= spells.size())
        return false;

    const Data::Spells::SpellEntry &spell = spells[spellId];

    // Reject spells that cannot be cast during combat (c_avail == 0).
    const bool campOnly = (spell.whenCast == Data::Spells::IN_CAMP);
    if (campOnly && view)
        view->showSpellMessage(nullptr, VmInterface::getString("combat.camponly"));

    // Player-controlled casting refreshes the combat presentation.
    if (!aiControl && view)
        view->focusCaster(actor);

    if (campOnly)
        return false;

    // Integer division: cast_time / 3 gives initiative units consumed.
    const uint8 castingTime = spell.castTime / 3;

    if (castingTime == 0) {
        // Immediate spell: execute and end the actor's turn.
        useSpell(actor, spellId, aiControl, view);
        actor->combatState->endTurn();
        return true;
    }

    // Timed spell: enter casting state (the message is shown for AI too).
    if (view)
        view->showBeginsCasting(actor);

    actor->combatState->spellId = spellId;

    // Consume initiative; floor at 1 (strict < preserves original oddity).
    if (castingTime < actor->combatState->initiative)
        actor->combatState->initiative -= castingTime;
    else
        actor->combatState->initiative = 1;

    return true;
}

bool guardingAction(Data::PlayerCharacter *actor, CombatViewDelegate *view) {
    if (!actor || !actor->combatState)
        return false;

    // Preserve original order: endTurn before setting guarding flag.
    actor->combatState->endTurn();
    actor->combatState->guarding = true;

    if (view)
        view->drawAttackResult(actor, nullptr, 0, 0, 0, 2); // reuse delegate for message
    // TODO: route through a proper message delegate once available.
    // For now, callers that have a CombatView can call printCombatMessage directly.

    return true;
}

bool checkDoBandage(bool performBandage, CombatViewDelegate *view) {
    if (!g_combatSession)
        return false;

    const Common::Array<Data::PlayerCharacter *> &roster =
        g_combatSession->getParams().roster;

    bool foundEligible = false;

    for (uint i = 0; i < roster.size(); ++i) {
        Data::PlayerCharacter *ch = roster[i];
        if (!ch)
            continue;

        const Data::CombatAction *cs = ch->combatState;
        const bool isEligible =
            cs && !cs->notInTeam &&
            ch->combatSide == Data::CS_PARTY &&
            ch->healthStatus == Data::S_DYING;

        if (!isEligible)
            continue;

        foundEligible = true;

        if (!performBandage)
            continue;

        ch->healthStatus = Data::S_UNCONSCIOUS;
        ch->combatState->bleeding = 0;

        // Presentation: "is bandaged" message.
        if (view)
            view->drawAttackResult(ch, nullptr, 0, 0, 0, 1);
        // TODO: route through a proper showBandagedMessage() once a message
        //       delegate is added to CombatViewDelegate.

        // Only one character is bandaged per invocation.
        performBandage = false;
    }

    return foundEligible;
}

} // namespace Combat
} // namespace Goldbox
