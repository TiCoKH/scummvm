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

#include "goldbox/secret/secret_effect_handler.h"
#include "goldbox/combat/battlefield_map.h"
#include "goldbox/combat/combat_context.h"
#include "goldbox/combat/combat_params.h"
#include "goldbox/combat/tile_property_provider.h"
#include "goldbox/data/adnd_character.h"
#include "goldbox/data/effects/effect_system.h"
#include "goldbox/data/rules/rules_types.h"
#include "goldbox/data/rules/saving_throw.h"
#include "goldbox/data/spells/spell.h"
#include "goldbox/vm_interface.h"

namespace Goldbox {
namespace Secret {

namespace {

const uint8 kEffectPoisoned = 55;

// The effects asked at each point of the fight, in the original's order.
// 1: an attacker picks the carrier.
const uint8 kSet1[] = { 25, 37, 69 };
// 2: the first attack hit.
const uint8 kSet2[] = { 65, 86, 88 };
// 3: the second attack hit.
const uint8 kSet3[] = { 64, 65, 86, 88 };
// 4: the carrier deals weapon damage.
const uint8 kSet4[] = { 29, 66, 75, 105, 32 };
// 5: the carrier takes weapon damage.
const uint8 kSet5[] = { 28, 41, 60, 90, 103, 112 };
// 6: the carrier takes other damage.
const uint8 kSet6[] = { 6, 10, 17, 20, 28, 61, 63, 57, 73, 79, 93, 98 };
// 7: its turn comes.
const uint8 kSet7[] = { 3, 27, 31, 51, 52, 53 };
// 8: the fight starts.
const uint8 kSet8[] = { 56, 82, 89, 108 };
// 9: an effect is about to be added.
const uint8 kSet9[] = { 18, 28, 63, 76, 79, 92, 95, 96, 99 };
// 10: the carrier rolls to hit.
const uint8 kSet10[] = { 1, 2, 7, 26, 33, 36, 49, 75 };
// 11: the carrier is attacked.
const uint8 kSet11[] = { 4, 8, 9, 13, 17, 30, 33, 45, 46, 47, 48, 71, 74 };
// 12: a saving throw.
const uint8 kSet12[] = { 8, 9, 10, 13, 17, 20, 33, 36, 45, 46, 49, 50, 54, 61, 78, 94 };
// 14: the AI attacks.
const uint8 kSet14[] = { 58, 67, 70, 80, 81, 83, 104, 107 };
// 15: the carrier acts.
const uint8 kSet15[] = { 3, 5, 11, 21, 27, 30, 77, 106, 25, 37, 47, 48, 69, 89 };
// 17: the morale check.
const uint8 kSet17[] = { 1, 2, 11 };
// 18: the attack rate.
const uint8 kSet18[] = { 39, 42 };
// 19: the round ends.
const uint8 kSet19[] = { 11, 23, 56, 100 };
// 20: damage without a saving throw.
const uint8 kSet20[] = { 50, 54 };
// 21: the carrier acts without a spell under way.
const uint8 kSet21[] = { 35 };

struct TriggerSet {
	const uint8 *ids;
	uint count;
};

const TriggerSet kTriggerSets[] = {
	{ nullptr, 0 },
	{ kSet1, ARRAYSIZE(kSet1) },
	{ kSet2, ARRAYSIZE(kSet2) },
	{ kSet3, ARRAYSIZE(kSet3) },
	{ kSet4, ARRAYSIZE(kSet4) },
	{ kSet5, ARRAYSIZE(kSet5) },
	{ kSet6, ARRAYSIZE(kSet6) },
	{ kSet7, ARRAYSIZE(kSet7) },
	{ kSet8, ARRAYSIZE(kSet8) },
	{ kSet9, ARRAYSIZE(kSet9) },
	{ kSet10, ARRAYSIZE(kSet10) },
	{ kSet11, ARRAYSIZE(kSet11) },
	{ kSet12, ARRAYSIZE(kSet12) },
	{ nullptr, 0 },
	{ kSet14, ARRAYSIZE(kSet14) },
	{ kSet15, ARRAYSIZE(kSet15) },
	{ nullptr, 0 },
	{ kSet17, ARRAYSIZE(kSet17) },
	{ kSet18, ARRAYSIZE(kSet18) },
	{ kSet19, ARRAYSIZE(kSet19) },
	{ kSet20, ARRAYSIZE(kSet20) },
	{ kSet21, ARRAYSIZE(kSet21) }
};

const uint8 kHpZeroEffects[] = {
	3, 11, 21, 23, 27, 30, 31, 51, 52, 53, 91, 106, 107, 111
};

} // namespace

const uint8 *SecretEffectHandler::getTriggerSet(uint8 setId, uint &count) const {
	if (setId >= ARRAYSIZE(kTriggerSets)) {
		count = 0;
		return nullptr;
	}
	count = kTriggerSets[setId].count;
	return kTriggerSets[setId].ids;
}

const uint8 *SecretEffectHandler::getHpZeroEffects(uint &count) const {
	count = ARRAYSIZE(kHpZeroEffects);
	return kHpZeroEffects;
}

void SecretEffectHandler::checkCloudEffect(Data::PlayerCharacter &ch,
		Data::Effects::EffectHostBridge *bridge) const {
	Combat::CombatContext *ctx = VmInterface::getCombatContext();
	Data::ADnDCharacter *adnd = dynamic_cast<Data::ADnDCharacter *>(&ch);
	if (!ch.enabled || !ctx || !adnd)
		return;
	const Combat::TilePropertyProvider *tiles = ctx->map.getTilePropertyProvider();
	if (!tiles || !ctx->touchesTile(&ch, 0xFF, tiles->cloudkillTile()))
		return;

	// Levels 5 and 6 may save, higher ones breathe freely.
	if (adnd->highestLevel > 6)
		return;
	if (adnd->highestLevel >= 5 &&
			Data::Rules::checkSavingThrow(*adnd, &ctx->globals, this, bridge,
				Data::Spells::SVS_POISON, adnd->highestLevel == 5 ? -4 : 0))
		return;

	if (bridge)
		bridge->postEffectMessage(&ch, VmInterface::getString("effects.poisoned"), true);
	ch.addEffect(kEffectPoisoned, 0, 255, false);
	Data::Effects::EffectSystem effectSystem(Data::Effects::g_effectHandler,
		bridge, ctx->params.effectRuntime);
	effectSystem.setStatus(ch, Data::S_DEAD, VmInterface::getString("combat.killed"));
}

} // namespace Secret
} // namespace Goldbox
