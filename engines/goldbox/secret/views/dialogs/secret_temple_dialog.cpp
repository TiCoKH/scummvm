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
#include "goldbox/secret/views/dialogs/secret_temple_dialog.h"
#include "common/util.h"
#include "goldbox/data/effects/effect_ids.h"
#include "goldbox/engine.h"
#include "goldbox/gen2/gen2_character.h"
#include "goldbox/vm_interface.h"

namespace Goldbox {
namespace Secret {
namespace Views {
namespace Dialogs {

using Data::ADnDCharacter;

namespace {

const uint8 kFeebleminded = 68;

/** The effect lock: removed effects don't put themselves back. */
class EffectLock {
public:
	EffectLock() { Goldbox::g_engine->setInSpellProcess(true); }
	~EffectLock() { Goldbox::g_engine->setInSpellProcess(false); }
};

/** Hit points a raised character loses with the point of Constitution. */
uint8 raisedHitPointLoss(const Gen2::Gen2Character &pc) {
	const int con = pc.abilities.constitution.current;
	const int loss = MAX(pc.hitPoints.max - pc.hitPointsRolled, 0);
	int divisor = 0;
	// The original's eighth pass reads the former cleric level.
	for (int cls = 0; cls < 8; ++cls) {
		const int level = cls == 7 ? pc.oldClassLevels[Data::C_CLERIC]
			: pc.levels.levels[cls];
		if (cls == Data::C_FIGHTER || cls == Data::C_PALADIN || cls == Data::C_RANGER)
			divisor += (con - 14) * level;
		else
			divisor += con > 15 ? level * 2 : level;
	}
	return static_cast<uint8>(divisor > 0 ? loss / divisor : loss);
}

} // namespace

void SecretTempleDialog::beginHealService(int index) {
	Gen2::Gen2Character *pc = dynamic_cast<Gen2::Gen2Character *>(
		VmInterface::getSelectedCharacter());
	const char *message = nullptr;
	if (pc) {
		switch (index) {
		case kCureBlindness:
			message = cureBlindness(*pc);
			break;
		case kCureDisease:
			message = cureDisease(*pc);
			break;
		case kCureLightWounds:
		case kCureSeriousWounds:
		case kCureCriticalWounds:
		case kHeal:
			message = cureWounds(*pc, index);
			break;
		case kNeutralizePoison:
			message = neutralizePoison(*pc);
			break;
		case kRaiseDead:
			message = raiseDead(*pc);
			break;
		case kRemoveCurse:
			message = removeCurse(*pc);
			break;
		case kStoneToFlesh:
			message = stoneToFlesh(*pc);
			break;
		default:
			break;
		}
	}
	if (message)
		setMessage(pc, VmInterface::getString(message), true);
	returnToServices();
}

const char *SecretTempleDialog::cureBlindness(ADnDCharacter &pc) {
	return removeEffect(pc, Data::Effects::E_BLIND)
		? "temple.cansee" : "temple.curen0";
}

const char *SecretTempleDialog::cureDisease(ADnDCharacter &pc) {
	EffectLock lock;
	return removeDiseases(pc) ? "temple.iscured" : "temple.curen1";
}

const char *SecretTempleDialog::cureWounds(ADnDCharacter &pc, int service) {
	const int missing = pc.hitPoints.max - pc.hitPoints.current;
	if (missing != 0) {
		switch (pc.healthStatus) {
		case Data::S_DEAD:
			return "temple.mustraise";
		case Data::S_STONED:
			return "temple.muststone";
		case Data::S_GONE:
			return "temple.gone";
		default:
			break;
		}
	}

	int amount = 0;
	bool cured = false;
	switch (service) {
	case kCureLightWounds:
		amount = VmInterface::rollDice(1, 8);
		break;
	case kCureSeriousWounds:
		amount = VmInterface::rollDice(2, 8) + 1;
		break;
	case kCureCriticalWounds:
		amount = VmInterface::rollDice(3, 8) + 3;
		break;
	default:
		// A roll above the damage wraps around, which heals all of it.
		amount = missing - VmInterface::rollDice(1, 4);
		if (pc.healthStatus != Data::S_DEAD && pc.healthStatus != Data::S_STONED
				&& pc.healthStatus != Data::S_GONE) {
			cured = removeEffect(pc, Data::Effects::E_BLIND);
			cured = removeEffect(pc, kFeebleminded) || cured;
			cured = removeDiseases(pc) || cured;
		}
		if (amount < 0)
			amount = missing;
		break;
	}
	if (missing == 0)
		return cured ? "temple.iscured" : "temple.noneed";
	pc.healHp(static_cast<uint8>(MIN(amount, missing)), false);
	return cured ? "temple.fullyhealed" : "temple.healed";
}

const char *SecretTempleDialog::neutralizePoison(ADnDCharacter &pc) {
	EffectLock lock;
	if (!removeEffect(pc, Data::Effects::E_POISONED))
		return "temple.curen5";
	if (pc.hitPoints.current == 0)
		pc.hitPoints.current = 1;
	removeEffect(pc, Data::Effects::E_SLOW_POISON_END);
	removeEffect(pc, Data::Effects::E_SLOW_POISON_HIT);
	pc.enabled = true;
	pc.healthStatus = Data::S_OKAY;
	return "temple.unpoisoned";
}

const char *SecretTempleDialog::raiseDead(Gen2::Gen2Character &pc) {
	if (pc.healthStatus != Data::S_DEAD)
		return "temple.curen6";
	if (pc.race == Data::R_ELF)
		return "temple.cantraise";
	{
		EffectLock lock;
		removeEffect(pc, Data::Effects::E_POISONED);
	}
	pc.hitPoints.current = 1;
	pc.healthStatus = Data::S_OKAY;
	pc.enabled = true;
	uint8 &con = pc.abilities.constitution.current;
	if (con > 0)
		--con;
	if (con >= 14) {
		if (con < 17 || pc.levels.levels[Data::C_FIGHTER] > 0)
			pc.hitPoints.max -= raisedHitPointLoss(pc);
		pc.recalcCombatStats();
	}
	return "temple.raised";
}

const char *SecretTempleDialog::removeCurse(ADnDCharacter &pc) {
	bool cursed = pc.effects.hasEffect(Data::Effects::E_BESTOW_CURSE);
	for (const Data::Items::CharacterItem &item : pc.inventory.items())
		cursed = cursed || item.cursed != 0;
	if (!cursed)
		return "temple.curen7";
	applyRemoveCurse(&pc);
	return "temple.uncursed";
}

const char *SecretTempleDialog::stoneToFlesh(ADnDCharacter &pc) {
	if (pc.healthStatus != Data::S_STONED)
		return "temple.curen8";
	pc.healthStatus = Data::S_OKAY;
	pc.enabled = true;
	pc.hitPoints.current = 1;
	return "temple.unstoned";
}

bool SecretTempleDialog::removeEffect(ADnDCharacter &pc, uint8 effectId) {
	return pc.effects.hasEffect(effectId) && removeRawEffectInstance(&pc, effectId);
}

bool SecretTempleDialog::removeDiseases(ADnDCharacter &pc) {
	static const uint8 kDiseases[] = { 31, 34, 43, 44 };
	bool removed = false;
	for (uint i = 0; i < ARRAYSIZE(kDiseases); ++i)
		removed = removeEffect(pc, kDiseases[i]) || removed;
	return removed;
}

} // namespace Dialogs
} // namespace Views
} // namespace Secret
} // namespace Goldbox
