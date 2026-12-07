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

#include "common/endian.h"
#include "wizardry/game/monsters.h"

namespace Wizardry {

static Dice3 readDice(const byte *src) {
	const Dice3 d = { READ_LE_INT16(src), READ_LE_INT16(src + 2), READ_LE_INT16(src + 4) };
	return d;
}

bool MonsterList::load(const ScenarioFile &scenario, bool keptExperience) {
	_monsters.clear();

	const ScenarioFile::Type &type = scenario.type(kRecordMonster);
	if (type.recordSize == Monster::kRecordSizeWizardry4)
		return loadWizardry4(scenario);
	if (type.recordSize == Monster::kRecordSizeWizardry5)
		return loadWizardry5(scenario);

	// Japanese Wizardry I keeps the four names in front, as on the Apple II;
	// the game takes them from its messages all the same
	const uint names = (type.recordSize == Monster::kRecordSize + Monster::kNameBytes) ? Monster::kNameBytes : 0;
	if (type.recordSize != Monster::kRecordSize + names)
		return false;

	for (uint i = 0; i < type.count; ++i) {
		const byte *src = scenario.record(kRecordMonster, i);
		if (!src)
			break;
		src += names;

		Monster m;
		m.pictureId = READ_LE_INT16(src);
		m.groupSize = readDice(src + 2);
		m.hitDice = readDice(src + 8);
		m.monsterClass = READ_LE_INT16(src + 14);
		m.armorClass = READ_LE_INT16(src + 16);
		m.attackCount = READ_LE_INT16(src + 18);
		for (uint a = 0; a < Monster::kMaxAttacks; ++a)
			m.attackDamage[a] = readDice(src + 20 + a * 6);
		m.levelDrain = READ_LE_INT16(src + 68);
		m.regeneration = READ_LE_INT16(src + 70);
		m.rewardWandering = READ_LE_INT16(src + 72);
		m.rewardLair = READ_LE_INT16(src + 74);
		m.partnerId = READ_LE_INT16(src + 76);
		m.partnerChance = READ_LE_INT16(src + 78);
		m.mageSpellLevel = READ_LE_INT16(src + 80);
		m.priestSpellLevel = READ_LE_INT16(src + 82);
		m.breathType = READ_LE_INT16(src + 86);
		m.magicResistance = READ_LE_INT16(src + 88);
		m.elementResist = READ_LE_UINT16(src + 90);
		m.flags = READ_LE_UINT16(src + 92);
		// Three words of four decimal digits, lowest first
		if (keptExperience)
			m.keptExperience = READ_LE_INT16(src + 62) + READ_LE_INT16(src + 64) * 10000LL +
				READ_LE_INT16(src + 66) * 100000000LL;
		_monsters.push_back(m);
	}

	return true;
}

bool MonsterList::loadWizardry4(const ScenarioFile &scenario) {
	const uint count = scenario.type(kRecordMonster).count;
	for (uint i = 0; i < count; ++i) {
		const byte *src = scenario.record(kRecordMonster, i);
		if (!src)
			break;

		Monster m;
		// No picture: IV draws the adventurers (character word 28) and the
		// pictures special squares name, never a monster's
		m.pictureId = 0;
		m.groupSize = readDice(src);
		m.hitDice = readDice(src + 6);
		m.monsterClass = READ_LE_INT16(src + 12);
		m.armorClass = READ_LE_INT16(src + 14);
		m.attackCount = READ_LE_INT16(src + 16);
		for (uint a = 0; a < Monster::kMaxAttacks; ++a)
			m.attackDamage[a] = readDice(src + 18 + a * 6);
		m.levelDrain = READ_LE_INT16(src + 60);
		m.regeneration = READ_LE_INT16(src + 62);
		m.mageSpellLevel = READ_LE_INT16(src + 64);
		m.priestSpellLevel = READ_LE_INT16(src + 66);
		m.breathType = READ_LE_INT16(src + 68);
		m.magicResistance = READ_LE_INT16(src + 70);
		m.elementResist = READ_LE_UINT16(src + 72);
		m.flags = READ_LE_UINT16(src + 74);
		_monsters.push_back(m);
	}

	return true;
}

// Wizardry V: words 41, 55 and 56 are not read yet
enum {
	kOfs5Picture = 0,
	kOfs5GroupSize = 2,
	kOfs5HitDice = 8,
	kOfs5Class = 14,
	kOfs5ArmorClass = 16,
	kOfs5AttackCount = 18,
	kOfs5Attacks = 20,
	kOfs5Experience = 74,
	kOfs5LevelDrain = 80,
	kOfs5AttributeDrain = 82,
	kOfs5Regeneration = 84,     // CUTIL 37
	kOfs5RewardWandering = 86,
	kOfs5RewardLair = 88,
	kOfs5Partners = 90,         // CINIT 20
	kOfs5PartnerChance = 96,
	kOfs5SpellLevels = 98,      // a byte each, mage then priest (CINIT 7)
	kOfs5BreathType = 100,      // CINIT 13
	kOfs5ResistChance = 102,    // a byte each (CASTASPE 5)
	kOfs5ElementResist = 104,   // CASTASPE 15
	kOfs5Flags = 106,           // CINIT 11, 12, 14 and CASTASPE 17, 19
	kOfs5ActionChances = 108,   // five bytes (CINIT 6)
	kOfs5Person = 114           // a bit, then the record (SWINGASW 4)
};

bool MonsterList::loadWizardry5(const ScenarioFile &scenario) {
	const uint count = scenario.type(kRecordMonster).count;
	for (uint i = 0; i < count; ++i) {
		const byte *src = scenario.record(kRecordMonster, i);
		if (!src)
			break;

		Monster m;
		m.pictureId = READ_LE_INT16(src + kOfs5Picture);
		m.groupSize = readDice(src + kOfs5GroupSize);
		m.hitDice = readDice(src + kOfs5HitDice);
		m.monsterClass = READ_LE_INT16(src + kOfs5Class);
		m.armorClass = READ_LE_INT16(src + kOfs5ArmorClass);
		m.attackCount = READ_LE_INT16(src + kOfs5AttackCount);
		for (uint a = 0; a < Monster::kAttackSlots; ++a)
			m.attackDamage[a] = readDice(src + kOfs5Attacks + a * 6);
		m.keptExperience = READ_LE_INT16(src + kOfs5Experience) +
			READ_LE_INT16(src + kOfs5Experience + 2) * 10000LL +
			READ_LE_INT16(src + kOfs5Experience + 4) * 100000000LL;
		m.levelDrain = READ_LE_INT16(src + kOfs5LevelDrain);
		m.attributeDrain = READ_LE_INT16(src + kOfs5AttributeDrain);
		m.regeneration = READ_LE_INT16(src + kOfs5Regeneration);
		m.rewardWandering = READ_LE_INT16(src + kOfs5RewardWandering);
		m.rewardLair = READ_LE_INT16(src + kOfs5RewardLair);
		for (uint p = 0; p < Monster::kPartners; ++p)
			m.partners[p] = READ_LE_INT16(src + kOfs5Partners + p * 2);
		m.partnerId = m.partners[0];
		m.partnerChance = READ_LE_INT16(src + kOfs5PartnerChance);
		m.mageSpellLevel = src[kOfs5SpellLevels];
		m.priestSpellLevel = src[kOfs5SpellLevels + 1];
		m.breathType = READ_LE_INT16(src + kOfs5BreathType);
		m.resistChance[0] = src[kOfs5ResistChance];
		m.resistChance[1] = src[kOfs5ResistChance + 1];
		m.magicResistance = m.resistChance[0];
		m.elementResist = READ_LE_UINT16(src + kOfs5ElementResist);
		m.flags = READ_LE_UINT16(src + kOfs5Flags);
		for (uint c = 0; c < ARRAYSIZE(m.actionChances); ++c)
			m.actionChances[c] = src[kOfs5ActionChances + c];
		m.personFlags = READ_LE_UINT16(src + kOfs5Person);
		if (m.personFlags & 1)
			m.person = READ_LE_INT16(src + kOfs5Person + 2);
		_monsters.push_back(m);
	}

	return true;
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
