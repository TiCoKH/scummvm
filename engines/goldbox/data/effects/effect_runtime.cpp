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

#include "goldbox/data/effects/effect_runtime.h"

#include "common/array.h"
#include "goldbox/combat/combat_context.h"
#include "goldbox/combat/combat_params.h"
#include "goldbox/combat/combatant_table.h"
#include "goldbox/data/effects/character_effects.h"
#include "goldbox/data/effects/effect.h"
#include "goldbox/data/effects/effect_handler_base.h"
#include "goldbox/runtime/effect_host_bridge.h"
#include "goldbox/data/effects/effect_notify.h"
#include "goldbox/data/player_character.h"
#include "goldbox/combat/combat_context.h"
#include "goldbox/vm_interface.h"

namespace Goldbox {
namespace Data {
namespace Effects {

namespace {

static bool findEffectInCharacter(PlayerCharacter &character, uint8 effectType,
        Effect *&foundEffect) {
    CharacterEffects *effects = character.getEffects();
    if (!effects) {
        foundEffect = nullptr;
        return false;
    }
    foundEffect = effects->findEffectById(effectType);
    return foundEffect != nullptr;
}

static bool isWithinPropagationRange(const Combat::CombatantTable &table,
        const PlayerCharacter &source, const PlayerCharacter &target,
        uint8 range) {
    const int sourceIdx = table.findIndex(&source);
    const int targetIdx = table.findIndex(&target);
    if (sourceIdx < 0 || targetIdx < 0)
        return false;

    const uint8 sourceCol = table.getTileCol(sourceIdx);
    const uint8 sourceRow = table.getTileRow(sourceIdx);
    const uint8 sourceSize = table.getSize(sourceIdx) & 7;

    const uint8 targetCol = table.getTileCol(targetIdx);
    const uint8 targetRow = table.getTileRow(targetIdx);
    const uint8 targetSize = table.getSize(targetIdx) & 7;

    for (uint8 sourceSlot = 0; sourceSlot < 4; ++sourceSlot) {
        Combat::FootprintOffsetPair sourceOff;
        if (!Combat::CombatContext::getFootprintOffset(sourceSize, sourceSlot, sourceOff))
            continue;

        const int sourceTileCol = static_cast<int>(sourceCol) +
            static_cast<int>(sourceOff.col);
        const int sourceTileRow = static_cast<int>(sourceRow) +
            static_cast<int>(sourceOff.row);

        for (uint8 targetSlot = 0; targetSlot < 4; ++targetSlot) {
            Combat::FootprintOffsetPair targetOff;
            if (!Combat::CombatContext::getFootprintOffset(targetSize, targetSlot, targetOff))
                continue;

            const int targetTileCol = static_cast<int>(targetCol) +
                static_cast<int>(targetOff.col);
            const int targetTileRow = static_cast<int>(targetRow) +
                static_cast<int>(targetOff.row);

            const int deltaCol = ABS(targetTileCol - sourceTileCol);
            const int deltaRow = ABS(targetTileRow - sourceTileRow);
            if (MAX(deltaCol, deltaRow) <= static_cast<int>(range))
                return true;
        }
    }

    return false;
}

static bool findApplicableEffect(const EffectHandlerBase *handler,
        uint8 effectType, PlayerCharacter &target,
        const Common::Array<PlayerCharacter *> &party,
        const Combat::CombatantTable *combatTable, Effect *&foundEffect) {
    foundEffect = nullptr;
    const bool inCombat = (target.combatState != nullptr) ||
        (Goldbox::g_engine && Goldbox::VmInterface::getGameStatus() ==
            GS_COMBAT);

    // 1. If target has this effect directly, use it.
    if (findEffectInCharacter(target, effectType, foundEffect))
        return true;

    // 2. Otherwise, only radiating group effects may propagate.
    uint8 range = 1;
    if (!handler || !handler->isGroupRadiatingEffect(effectType, range))
        return false;

    for (uint i = 0; i < party.size(); ++i) {
        PlayerCharacter *member = party[i];
        if (!member || member == &target)
            continue;

        Effect *memberEffect = nullptr;
        if (!findEffectInCharacter(*member, effectType, memberEffect))
            continue;

        if (!inCombat) {
            foundEffect = memberEffect;
            return true;
        }

        if (!combatTable)
            continue;

        if (isWithinPropagationRange(*combatTable, *member, target, range)) {
            foundEffect = memberEffect;
            return true;
        }
    }

    return false;
}

} // namespace

EffectRuntime::EffectRuntime(EffectHandlerBase *handler,
        EffectHostBridge *bridge) : _handler(handler), _bridge(bridge) {
}

void EffectRuntime::setHandler(EffectHandlerBase *handler) {
    _handler = handler;
}

void EffectRuntime::setHostBridge(EffectHostBridge *bridge) {
    _bridge = bridge;
}

void EffectRuntime::checkEffectSet(EffectSet triggerSet,
        CharacterEffects &effects, PlayerCharacter &character,
        Combat::CombatGlobals *combat) const {
    if (!_handler)
        return;

    uint count = 0;
    const uint8 *ids = _handler->getTriggerSet(
        static_cast<uint8>(triggerSet), count);
    for (uint i = 0; ids && i < count; ++i)
        checkEffect(character, ids[i], combat);
}

bool EffectRuntime::checkEffect(PlayerCharacter &target,
        uint8 effectType) const {
    return checkEffect(target, effectType, nullptr);
}

bool EffectRuntime::checkEffect(PlayerCharacter &target, uint8 effectType,
        Combat::CombatGlobals *combat) const {
    if (!_handler)
        return false;

    Combat::CombatContext *combatContext = Goldbox::g_engine ?
        Goldbox::g_engine->getCombatContext() : nullptr;

    // Aura carriers are searched over every creature: the combat roster in
    // combat, the party otherwise.
    Common::Array<PlayerCharacter *> creatures;
    if (combatContext && !combatContext->params.roster.empty()) {
        creatures = combatContext->params.roster;
    } else if (Goldbox::g_engine) {
        Common::List<PlayerCharacter *> *partyList =
            Goldbox::VmInterface::getParty();
        if (partyList) {
            for (PlayerCharacter *member : *partyList) {
                if (member)
                    creatures.push_back(member);
            }
        }
    }

    const Combat::CombatantTable *combatTable = nullptr;
    if (combatContext) {
        if (!combat)
            combat = &combatContext->globals;
        combatTable = &combatContext->table;
    }

    Effect *foundEffect = nullptr;
    if (!findApplicableEffect(_handler, effectType, target, creatures,
            combatTable, foundEffect) || !foundEffect)
        return false;

    // No stat rebuild here: trigger handlers adjust values (AC, rolls) that
    // the caller reads right after the trigger set.
    const uint8 oldStatus = target.healthStatus;
    const uint32 oldFlags = target.effectState.flags;
    _handler->apply(EFF_ADD, *foundEffect, target, combat, _bridge);
    notifyBridge(_bridge, EFF_ADD, target,
        oldStatus, oldFlags, true, true);
    return true;
}

bool EffectRuntime::isGroupRadiatingEffect(uint8 effectType) const {
    uint8 range = 1;
    return _handler && _handler->isGroupRadiatingEffect(effectType, range);
}

bool EffectRuntime::isAffectedByGroupEffect(uint8 effectType,
        PlayerCharacter &target,
        const Common::Array<PlayerCharacter *> &party,
        const Combat::CombatantTable *combatTable) const {
    Effect *foundEffect = nullptr;
    return findApplicableEffect(_handler, effectType, target, party,
        combatTable, foundEffect);
}

} // namespace Effects
} // namespace Data
} // namespace Goldbox
