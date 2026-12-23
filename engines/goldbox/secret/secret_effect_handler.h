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

/** Silver Blades' effects: when each is asked, and what it does (EffHndlr). */
class SecretEffectHandler : public Data::Effects::EffectHandlerBase {
public:
	SecretEffectHandler();

	/** TriggerEffectsWithCondition. */
	const uint8 *getTriggerSet(uint8 setId, uint &count) const override;
	/** hpZeroEffects. */
	const uint8 *getHpZeroEffects(uint &count) const override;
	bool isGroupRadiatingEffect(uint8 rawId, uint8 &range) const override;
	/** ConsiderTerrainEffects: a stinking cloud, then a cloudkill one. */
	void checkCloudEffect(Data::PlayerCharacter &ch,
			Data::Effects::EffectHostBridge *bridge) const override;
	bool checkUnaffectedEffect(Data::PlayerCharacter &ch,
			Data::Effects::EffectHostBridge *bridge, Combat::CombatGlobals *combat,
			uint8 effectId, uint16 duration, uint8 power, bool immediate,
			bool checkSave, bool saved, const char *message) const override;
	void inflictSpellDamage(Data::PlayerCharacter &target, uint8 amount,
			uint8 element, uint8 saveReduction, bool saved,
			Data::Effects::EffectHostBridge *bridge,
			Combat::CombatGlobals *combat) const override;
	bool reviveCreature(Data::PlayerCharacter &ch, uint8 hp,
			Data::Effects::EffectHostBridge *bridge) const override;
	void wakeUnconscious(Data::PlayerCharacter &ch, Combat::CombatGlobals *combat,
			Data::Effects::EffectHostBridge *bridge) const override;
	/** helplessFx. */
	const uint8 *getHelplessEffects(uint &count) const override;

protected:
	void setupHandlers() override;
};

} // namespace Secret
} // namespace Goldbox

#endif // GOLDBOX_SECRET_SECRET_EFFECT_HANDLER_H
