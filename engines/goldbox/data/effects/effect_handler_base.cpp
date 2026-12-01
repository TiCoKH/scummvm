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

#include "goldbox/data/effects/effect_handler_base.h"

namespace Goldbox {
namespace Data {
namespace Effects {

EffectHandlerBase *g_effectHandler = nullptr;

EffectHandlerBase::EffectHandlerBase() : _defaultHandler(nullptr) {
    g_effectHandler = this;
}

EffectHandlerBase::~EffectHandlerBase() {
    if (g_effectHandler == this)
        g_effectHandler = nullptr;
}

void EffectHandlerBase::apply(EffectOp op, Effect &effect,
        Goldbox::Data::PlayerCharacter &character,
        Combat::CombatGlobals *combat) const {
    DamageSystem damageSystem(nullptr);
    apply(EffectCall(op, effect, character, combat, nullptr,
        &damageSystem, this));
}

void EffectHandlerBase::apply(EffectOp op, Effect &effect,
        Goldbox::Data::PlayerCharacter &character,
        Combat::CombatGlobals *combat,
        EffectHostBridge *bridge) const {
    DamageSystem damageSystem(bridge);
    apply(EffectCall(op, effect, character, combat, bridge,
        &damageSystem, this));
}

void EffectHandlerBase::apply(const EffectCall &call) const {
    dispatch(call.effect.id, call);
}

void EffectHandlerBase::dispatch(uint8 effectId, const EffectCall &call) const {
    Handler handler = getRawHandler(effectId);
    if (handler)
        handler(call);
    else if (_defaultHandler)
        _defaultHandler(call);
}

bool EffectHandlerBase::hasHandler(uint8 effectType) const {
    return _rawHandlers.contains(effectType);
}

const uint8 *EffectHandlerBase::getHpZeroEffects(uint &count) const {
    count = 0;
    return nullptr;
}

const uint8 *EffectHandlerBase::getHelplessEffects(uint &count) const {
    count = 0;
    return nullptr;
}

void EffectHandlerBase::clearHandlers() {
    _rawHandlers.clear();
}

void EffectHandlerBase::setSpecHandler(uint8 rawId, Handler handler) {
    _rawHandlers.setVal(rawId, handler);
}

void EffectHandlerBase::setDefaultHandler(Handler handler) {
    _defaultHandler = handler;
}

EffectHandlerBase::Handler EffectHandlerBase::getRawHandler(uint8 rawId) const {
    if (_rawHandlers.contains(rawId))
        return _rawHandlers.getVal(rawId);
    return nullptr;
}

} // namespace Effects
} // namespace Data
} // namespace Goldbox
