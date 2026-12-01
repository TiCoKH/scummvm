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

#ifndef GOLDBOX_CURSE_CURSE_EFFECT_HANDLER_H
#define GOLDBOX_CURSE_CURSE_EFFECT_HANDLER_H

#include "goldbox/data/effects/effect_handler_base.h"
#include "goldbox/data/effects/effect_ids.h"

namespace Goldbox {
namespace Curse {

/** Curse's effects. None is handled yet; they come with magic and combat. */
class CurseEffectHandler : public Data::Effects::EffectHandlerBase {
public:
	const uint8 *getTriggerSet(uint8 setId, uint &count) const override {
		(void)setId;
		count = 0;
		return nullptr;
	}
	bool isGroupRadiatingEffect(uint8 rawId, uint8 &range) const override {
		(void)rawId;
		range = 0;
		return false;
	}
	void checkCloudEffect(Data::PlayerCharacter &ch,
			Data::Effects::EffectHostBridge *bridge) const override {
		(void)ch;
		(void)bridge;
	}
	bool checkUnaffectedEffect(Data::PlayerCharacter &ch,
			Data::Effects::EffectHostBridge *bridge, Combat::CombatGlobals *combat,
			uint8 effectId, uint16 duration, uint8 power, bool immediate,
			bool checkSave, bool saved, const char *message) const override {
		(void)ch; (void)bridge; (void)combat; (void)effectId; (void)duration;
		(void)power; (void)immediate; (void)checkSave; (void)saved; (void)message;
		return false;
	}
	void inflictSpellDamage(Data::PlayerCharacter &target, uint8 amount,
			uint8 element, uint8 saveReduction, bool saved,
			Data::Effects::EffectHostBridge *bridge,
			Combat::CombatGlobals *combat) const override {
		(void)target; (void)amount; (void)element; (void)saveReduction;
		(void)saved; (void)bridge; (void)combat;
	}
	bool reviveCreature(Data::PlayerCharacter &ch, uint8 hp,
			Data::Effects::EffectHostBridge *bridge) const override {
		(void)ch; (void)hp; (void)bridge;
		return false;
	}
	void wakeUnconscious(Data::PlayerCharacter &ch, Combat::CombatGlobals *combat,
			Data::Effects::EffectHostBridge *bridge) const override {
		(void)ch; (void)combat; (void)bridge;
	}

	// GDConsts.deathEffects
	const uint8 *getHpZeroEffects(uint &count) const override {
		using namespace Data::Effects;
		static const uint8 kHpZeroEffects[] = {
			7, E_CHARM, E_REDUCE, E_SILENCE, E_SPIRIT_HAMMER,
			E_STINK_COUGH, E_HELPLESS, E_ANIMATE_DEAD, E_SNAKE_CHARM,
			E_PARALYSIS, E_SLEEP, E_IMMOBILE, 59, 95, 98, 136, 137, 139, 144
		};
		count = ARRAYSIZE(kHpZeroEffects);
		return kHpZeroEffects;
	}

	// GDConsts.statusEffects
	const uint8 *getHelplessEffects(uint &count) const override {
		using namespace Data::Effects;
		static const uint8 kHelplessEffects[] = {
			E_SNAKE_CHARM, E_PARALYSIS, E_SLEEP, E_HELPLESS
		};
		count = ARRAYSIZE(kHelplessEffects);
		return kHelplessEffects;
	}

protected:
	void setupHandlers() override {}
};

} // namespace Curse
} // namespace Goldbox

#endif // GOLDBOX_CURSE_CURSE_EFFECT_HANDLER_H
