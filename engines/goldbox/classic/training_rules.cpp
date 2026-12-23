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

#include "goldbox/classic/training_rules.h"

#include "common/util.h"
#include "goldbox/data/player_character.h"
#include "goldbox/data/rules/rules.h"
#include "goldbox/data/rules/rules_types.h"
#include "goldbox/data/adnd_character.h"
#include "goldbox/classic/classic_engine.h"

namespace Goldbox {
namespace Classic {

using Goldbox::Data::ADnDCharacter;
namespace Rules = Goldbox::Data::Rules;

// Base class index of the magic-user (stats.classes).
static const uint8 kMagicUserBaseClass = 5;

TrainingRules::TrainingRules()
	: _member(nullptr), _phase(PHASE_IDLE), _trainMask(0), _free(false),
	  _mageLevelBefore(0), _lastHpGain(0) {
}

uint8 TrainingRules::heldClasses(const ADnDCharacter *member) {
	if (!member)
		return 0;
	const Common::Array<uint8> &lvls = member->levels.levels;
	uint8 mask = 0;
	for (uint8 k = 0; k < BASE_CLASS_NUM && k < lvls.size(); ++k) {
		if (lvls[k] > 0)
			mask |= classMask(k);
	}
	return mask;
}

uint8 TrainingRules::readyClasses(const ADnDCharacter *member,
		uint32 &keptXp) {
	keptXp = member ? member->experiencePoints : 0;
	if (!member)
		return 0;

	const uint32 xp = member->experiencePoints;
	const Common::Array<uint8> &lvls = member->levels.levels;
	uint8 ready = 0;
	int32 keep = 0;
	for (uint8 k = 0; k < BASE_CLASS_NUM && k < lvls.size(); ++k) {
		const uint8 lv = lvls[k];
		if (lv == 0)
			continue;
		if (Rules::isTrainingLimited(member->race, k, lv,
				member->abilities.strength.current,
				member->abilities.intelligence.current))
			continue;
		const int32 need = Rules::xpForClassAtLevel(k, lv);
		if (need <= 0 || static_cast<uint32>(need) > xp)
			continue;
		ready |= classMask(k);
		const int32 after = Rules::xpForClassAtLevel(k, lv + 1);
		if (after > 0 && xp >= static_cast<uint32>(after) && after > keep)
			keep = after - 1;
	}
	if (keep > 0)
		keptXp = static_cast<uint32>(keep);
	return ready;
}

TrainingRules::BeginResult TrainingRules::begin(ADnDCharacter *member,
		uint8 hallClasses, bool freeTraining) {
	_member = member;
	_phase = PHASE_IDLE;
	_trainMask = 0;
	_free = freeTraining;
	_mageLevelBefore = 0;
	_lastHpGain = 0;

	if (!member || member->healthStatus != Goldbox::Data::S_OKAY)
		return RESULT_BLOCKED_STATUS;

	if (!freeTraining &&
			member->valuableItems.getGoldValue() < kTrainingCostGold)
		return RESULT_BLOCKED_FUNDS;

	// The original drops the surplus XP here, before the hall check and the
	// confirmation, and never restores it.
	uint32 keptXp = 0;
	const uint8 ready = readyClasses(member, keptXp);
	member->experiencePoints = keptXp;

	if ((heldClasses(member) & hallClasses) == 0)
		return RESULT_BLOCKED_WRONG_HALL;

	_trainMask = ready & hallClasses;
	if (_trainMask == 0)
		return RESULT_BLOCKED_XP;

	const Common::Array<uint8> &lvls = member->levels.levels;
	_mageLevelBefore = kMagicUserBaseClass < lvls.size()
		? lvls[kMagicUserBaseClass] : 0;
	_phase = PHASE_CONFIRM;
	return RESULT_OK;
}

void TrainingRules::decline() {
	_phase = PHASE_IDLE;
	_trainMask = 0;
}

void TrainingRules::confirm(RngSource &rng) {
	if (_phase != PHASE_CONFIRM || !_member)
		return;

	if (!_free) {
		const uint32 gold = _member->valuableItems.getGoldValue();
		_member->valuableItems.setFromGoldValue(
			gold >= kTrainingCostGold ? gold - kTrainingCostGold : 0);
	}

	applyLevelUp(rng);

	const Common::Array<uint8> &lvls = _member->levels.levels;
	const uint8 mageLevel = kMagicUserBaseClass < lvls.size()
		? lvls[kMagicUserBaseClass] : 0;
	_phase = (mageLevel > _mageLevelBefore) ? PHASE_MAGE_SPELL : PHASE_DONE;
}

void TrainingRules::applyLevelUp(TrainingRules::RngSource &rng) {
	Common::Array<uint8> &lvls = _member->levels.levels;
	for (uint8 k = 0; k < BASE_CLASS_NUM && k < lvls.size(); ++k) {
		if (lvls[k] == 0 || (_trainMask & classMask(k)) == 0)
			continue;
		++lvls[k];
		// A trained level makes up for a drained one and its share of the
		// drained hit points.
		if (_member->drainedLevels > 0) {
			_member->drainedHPs = static_cast<uint8>(_member->drainedHPs -
				_member->drainedHPs / _member->drainedLevels);
			--_member->drainedLevels;
		}
	}

	_member->recalcClassStats();

	uint8 rolledGain = 0;
	_lastHpGain = computeHpGain(rng, _member, _trainMask, rolledGain);
	_member->hitPointsRolled = static_cast<uint8>(
		MIN<int>(_member->hitPointsRolled + rolledGain, 0xFF));

	// Existing damage stays: current HP rises with the maximum.
	const uint8 prevMax = _member->hitPoints.max;
	const uint8 prevCur = _member->hitPoints.current;
	const int damage = (prevMax >= prevCur) ? prevMax - prevCur : 0;
	const int newMax = MIN<int>(prevMax + _lastHpGain, 0xFF);
	_member->hitPoints.max = static_cast<uint8>(newMax);
	_member->hitPoints.current = static_cast<uint8>(
		CLIP<int>(newMax - damage, 0, 0xFF));

	_member->recalcCombatStats();
}

uint8 TrainingRules::computeHpGain(TrainingRules::RngSource &rng,
		const ADnDCharacter *member, uint8 trainMask, uint8 &rolledGain) {
	rolledGain = 0;
	if (!member)
		return 0;
	uint8 held = member->countActiveBaseClasses();
	if (held == 0)
		held = 1;

	const Common::Array<uint8> &lvls = member->levels.levels;
	int rolled = 0;
	uint8 withBonus = 0;
	for (uint8 k = 0; k < BASE_CLASS_NUM && k < lvls.size(); ++k) {
		const bool fixedGain = lvls[k] >= Rules::constitutionBonusLevelCap(k);
		if (lvls[k] > 0 && !fixedGain)
			++withBonus;
		if ((trainMask & classMask(k)) == 0)
			continue;
		if (fixedGain) {
			// Replaces the sum so far, as in the original.
			if (k == Goldbox::Data::C_FIGHTER || k == Goldbox::Data::C_PALADIN)
				rolled = 3;
			else
				rolled = k == kMagicUserBaseClass ? 1 : 2;
			continue;
		}
		const Goldbox::Data::DiceRoll &hpDice = Rules::getHPRoll(k);
		if (hpDice.diceNum == 0 || hpDice.diceSides == 0)
			continue;
		rolled += rng.rollDice(hpDice.diceNum, hpDice.diceSides);
	}

	rolledGain = static_cast<uint8>(CLIP<int>(rolled / held, 1, 0xFF));
	const int bonus = withBonus ? Rules::trainingConHpAdjustment(
		member->classType, member->abilities.constitution.current, withBonus) : 0;
	const int gain = (rolled + bonus) / held;
	return static_cast<uint8>(CLIP<int>(gain, 1, 0xFF));
}

void TrainingRules::learnMageSpell(Goldbox::Data::Spells::Spells spell) {
	if (_phase != PHASE_MAGE_SPELL || !_member)
		return;
	if (spell != Goldbox::Data::Spells::SP_NONE)
		_member->setSpellKnown(spell);
	_phase = PHASE_DONE;
}

void TrainingRules::finish() {
	if (_phase == PHASE_MAGE_SPELL)
		_phase = PHASE_DONE;
}

// ---------------------------------------------------------------------------
// RosterActions

bool RosterActions::removeSelectedFromParty(
		Goldbox::Data::PlayerCharacter *member, Action action) {
	(void)action; // see OPEN note below.
	if (!member || !g_engine)
		return false;

	ClassicEngineHost *host = g_engine->getEclHost();
	if (!host)
		return false;

	// Active-party removal via the shared ownership op: stable
	// capture-next-before-erase, frees the icon slot, updates selection + VM
	// window, invalidates pending refs - all atomic inside the host.
	//
	// OPEN (Drop-vs-Remove disk semantics): the reconstruction did not make it
	// confirmable whether DROP and/or REMOVE also delete/update the stored DISK
	// character versus only the active party. The confirmable, shared behaviour
	// is the active-party removal below, which both actions route through. The
	// disk-deletion distinction is left OPEN and is NOT guessed here; the legacy
	// file operations remain available for a later trace to wire precisely.
	return host->removeLoadedCharacter(member);
}

} // namespace Classic
} // namespace Goldbox
