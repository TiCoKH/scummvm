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

#include "wizardry/game/monsters.h"
#include "wizardry/data/scenario_data.h"

namespace Wizardry {

bool MonsterList::load(const ScenarioData &scenario) {
	_monsters = scenario.monsters;
	return scenario.knowsLayout(kRecordMonster);
}

// k for one, doubled for each one more; nothing for none
static int64 doubled(int n, int64 k) {
	if (n <= 0)
		return 0;
	return k << MIN(n - 1, 30);
}

static int bitsSet(uint value, int first, int last) {
	int count = 0;
	for (int bit = first; bit <= last; ++bit)
		count += (value >> bit) & 1;
	return count;
}

int64 Monster::experience() const {
	if (keptExperience >= 0)
		return keptExperience;

	int64 x = (int64)hitDice.count * hitDice.sides * (breathType > 0 ? 40 : 20);
	x += doubled(mageSpellLevel, 35);
	x += doubled(priestSpellLevel, 35);
	x += doubled(levelDrain, 200);
	x += doubled(regeneration, 90);
	x += (11 - armorClass) * 40;
	if (attackCount > 1)
		x += doubled(attackCount, 30);
	if (magicResistance > 0)
		x += doubled(magicResistance / 10 + 1, 40);
	x += doubled(bitsSet(elementResist, 1, 6), 35);
	x += doubled(bitsSet(flags, 0, 6), 40);
	return x;
}

} // End of namespace Wizardry
