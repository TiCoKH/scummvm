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

#ifndef GOLDBOX_SECRET_SECRET_EFFECT_HANDLER_H
#define GOLDBOX_SECRET_SECRET_EFFECT_HANDLER_H

#include "goldbox/data/effects/effect_handler_base.h"

namespace Goldbox {
namespace Secret {

/**
 * Silver Blades' effects: when each is asked, and the clouds of a fight. What
 * they do is not written yet.
 */
class SecretEffectHandler : public Data::Effects::EffectHandlerBase {
public:
	/** TriggerEffectsWithCondition. */
	const uint8 *getTriggerSet(uint8 setId, uint &count) const override;
	/** hpZeroEffects. */
	const uint8 *getHpZeroEffects(uint &count) const override;
	bool isGroupRadiatingEffect(uint8 rawId, uint8 &range) const override {
		(void)rawId;
		range = 0;
		return false;
	}
	/** ConsiderTerrainEffects: a cloudkill cloud kills the weak. */
	void checkCloudEffect(Data::PlayerCharacter &ch,
			Data::Effects::EffectHostBridge *bridge) const override;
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

	// helplessFx
	const uint8 *getHelplessEffects(uint &count) const override {
		static const uint8 kHelplessEffects[] = { 31, 51, 52, 53 };
		count = ARRAYSIZE(kHelplessEffects);
		return kHelplessEffects;
	}

protected:
	void setupHandlers() override {}
};

} // namespace Secret
} // namespace Goldbox

#endif // GOLDBOX_SECRET_SECRET_EFFECT_HANDLER_H
