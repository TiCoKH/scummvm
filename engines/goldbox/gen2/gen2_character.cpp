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


#include "goldbox/gen2/gen2_character.h"

namespace Goldbox {
namespace Gen2 {

using namespace Goldbox::Data;

void Gen2Character::addClericBonusSpells() {
	// The Wisdom bonus spells come with computeSpellSlots().
}

void Gen2Character::clearMemorizedSpellState() {
	for (uint i = 0; i < spells.memorizedSpells.size(); ++i) {
		if (spells.memorizedSpells[i] > 0x7F)
			spells.memorizedSpells[i] = 0;
	}
	spellRegainRate = 0;
	inventory.clearMemorizedSpellFlagsOnEligibleItems();
}

void Gen2Character::addEffect(uint8 type, uint16 durationMin, uint8 power,
		bool immediate) {
	Effects::Effect effect;
	effect.id = type;
	effect.durationMin = durationMin;
	effect.power = power;
	effect.immediate = immediate ? 1 : 0;
	effects.appendEffect(effect);
}

uint8 Gen2Character::currentDualClassLevel() const {
	if (race != R_HUMAN)
		return 0;
	for (uint8 c = C_CLERIC; c <= C_THIEF; ++c) {
		if (levels.levels[c])
			return levels.levels[c];
	}
	return 0;
}

bool Gen2Character::earlierClassActive() const {
	return currentDualClassLevel() > levelAtChange;
}

uint8 Gen2Character::displayedLevel(uint8 baseClass) const {
	const uint8 level = levels.levels[baseClass];
	const uint8 old = oldClassLevels[baseClass];
	if (level == 0 && old >= currentDualClassLevel())
		return 0;
	return level + old;
}

void Gen2Character::learnSpell(uint8 spellId) {
	if (spellId >= 1 && spellId <= spells.knownSpells.size())
		spells.knownSpells[spellId - 1] = 1;
}

} // namespace Gen2
} // namespace Goldbox
