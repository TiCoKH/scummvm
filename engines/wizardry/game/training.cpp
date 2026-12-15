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

#include "wizardry/game/training.h"

namespace Wizardry {

// Strength, IQ, piety, vitality, agility, luck
static const int16 kRaceBase[6][kAttributeCount] = {
	{ 0, 0, 0, 0, 0, 0 },
	{ 8, 8, 5, 8, 8, 9 },       // human
	{ 7, 10, 10, 6, 9, 6 },     // elf
	{ 10, 7, 10, 10, 5, 6 },    // dwarf
	{ 7, 7, 10, 8, 10, 7 },     // gnome
	{ 5, 7, 7, 6, 10, 15 }      // hobbit
};

// Least attributes, then whether good, neutral and evil are allowed
static const struct {
	int16 least[kAttributeCount];
	bool alignment[3];
} CLASS_NEEDS[kClassCount] = {
	{ { 11, 0, 0, 0, 0, 0 }, { true, true, true } },          // fighter
	{ { 0, 11, 0, 0, 0, 0 }, { true, true, true } },          // mage
	{ { 0, 0, 11, 0, 0, 0 }, { true, false, true } },         // priest
	{ { 0, 0, 0, 0, 11, 0 }, { false, true, true } },         // thief
	{ { 0, 12, 12, 0, 0, 0 }, { true, false, true } },        // bishop
	{ { 15, 11, 10, 14, 10, 0 }, { true, true, false } },     // samurai
	{ { 15, 12, 12, 15, 14, 15 }, { true, false, false } },   // lord
	{ { 17, 17, 17, 17, 17, 17 }, { false, false, true } }    // ninja
};

const int16 *Training::raceBase(int race) {
	return kRaceBase[(race >= kRaceHuman && race <= kRaceHobbit) ? race : 0];
}

void Training::newCharacter(Character &c, Dice &dice) {
	c = Character();
	c.age = 500;
	c.gold = 100 + dice.roll(100);
	c.status = kStatusOk;
	c.hp = c.hpMax = 8;
	c.classType = kClassNone;
	c.race = kRaceNone;
	c.alignment = kAlignNone;
	c.level = 1;
	c.armorClass = 10;
}

int Training::rollBonus(Dice &dice) {
	int bonus = 5 + dice.roll(5);
	if (dice.roll(20) == 10)
		bonus += 10;
	if (dice.roll(20) == 10)
		bonus += 10;
	return bonus;
}

bool Training::isEligible(int classType, const int16 *attributes, int alignment) {
	if (classType < 0 || classType >= kClassCount || alignment < kAlignGood || alignment > kAlignEvil)
		return false;

	for (int a = 0; a < kAttributeCount; ++a) {
		if (attributes[a] < CLASS_NEEDS[classType].least[a])
			return false;
	}

	return CLASS_NEEDS[classType].alignment[alignment - kAlignGood];
}

void Training::setClass(Character &c, int classType, Dice &dice) {
	const int16 *base = raceBase(c.race);
	for (int a = 0; a < kAttributeCount; ++a)
		c.attributes[a] = base[a];

	c.classType = classType;
	c.level = 1;
	c.experience = 0;
	c.age += 52 * dice.roll(3) + 252;

	// The first spells: two of the first level
	if (classType == kClassMage || classType == kClassBishop) {
		c.learnSpell(3);
		c.learnSpell(1);
	} else if (classType == kClassPriest) {
		c.learnSpell(23);
		c.learnSpell(24);
	}

	for (int i = 0; i < 7; ++i)
		c.mageSlots[i] = c.priestSlots[i] = 0;

	for (int i = 0; i < c.itemCount; ++i) {
		if (!c.items[i].cursed)
			c.items[i].equipped = false;
	}
}

// An attribute changed by so much, or by 0 to -by at random for a negative
// amount, and kept within 6 to 15 (ROLLER proc 21 of Wizardry III)
static void changeAttribute(Character &c, int attribute, int by, Dice &dice) {
	if (by < 0)
		by = -(int)dice.roll(-by + 1);
	c.attributes[attribute] = CLIP<int16>(c.attributes[attribute] + by, 6, 15);
}

uint Training::legate(Character &c, Dice &dice) {
	enum {
		kLastMageSpell = 21,
		kLastSpell = 50
	};

	c.honors |= 1 << kHonorLegacy;
	c.age = 20 * 52;
	c.experience = 0;
	c.gold = MIN<int64>(c.gold, 500);
	c.level = c.maxLevel = 1;
	c.itemCount = 0;
	c.hitBonus = 1;
	c.armorClass = 10;
	c.healPoints = 0;
	c.criticalHits = false;
	c.swingCount = 0;
	c.poison = c.lostPosition = c.lostLevel = 0;

	for (int a = 0; a < kAttributeCount; ++a)
		changeAttribute(c, a, -3, dice);

	// Every seven mage spells known are a point of IQ, every ten priest
	// spells (rounded) one of piety; then all are forgotten
	int mage = 0, priest = 0;
	for (int spell = 1; spell <= kLastSpell; ++spell) {
		if (c.knowsSpell(spell)) {
			if (spell <= kLastMageSpell)
				++mage;
			else
				++priest;
		}
		c.forgetSpell(spell);
	}
	changeAttribute(c, kIQ, mage / 7, dice);
	changeAttribute(c, kPiety, (priest + 1) / 10, dice);
	for (int i = 0; i < 7; ++i)
		c.mageSlots[i] = c.priestSlots[i] = 0;

	// The class gives two points of one attribute, perhaps the first
	// spells, and the alignments to choose from
	uint choices = 0;
	bool mageSpells = false, priestSpells = false;
	switch (c.classType) {
	case kClassFighter:
		choices = kLegateGood | kLegateNeutral | kLegateEvil;
		changeAttribute(c, kStrength, 2, dice);
		break;
	case kClassMage:
		choices = kLegateGood | kLegateNeutral | kLegateEvil;
		changeAttribute(c, kAgility, 2, dice);
		mageSpells = true;
		break;
	case kClassPriest:
		choices = kLegateGood | kLegateEvil;
		changeAttribute(c, kVitality, 2, dice);
		priestSpells = true;
		break;
	case kClassThief:
		choices = kLegateNeutral | kLegateEvil;
		changeAttribute(c, kAgility, 2, dice);
		break;
	case kClassBishop:
		choices = kLegateGood | kLegateEvil;
		changeAttribute(c, kVitality, 2, dice);
		mageSpells = priestSpells = true;
		break;
	case kClassSamurai:
		choices = kLegateGood | kLegateNeutral;
		changeAttribute(c, kStrength, 2, dice);
		mageSpells = true;
		break;
	case kClassLord:
		c.alignment = kAlignGood;
		changeAttribute(c, kStrength, 2, dice);
		priestSpells = true;
		break;
	case kClassNinja:
		c.alignment = kAlignEvil;
		changeAttribute(c, kAgility, 2, dice);
		break;
	default:
		break;
	}

	if (mageSpells) {
		c.learnSpell(1);
		c.learnSpell(3);
		c.mageSlots[0] = 2;
	}
	if (priestSpells) {
		c.learnSpell(23);
		c.learnSpell(24);
		c.priestSlots[0] = 2;
	}

	c.hp = c.hpMax = 8;
	return choices;
}

void Training::finish(Character &c, int classType, const int16 *attributes, Dice &dice) {
	setClass(c, classType, dice);
	c.maxLevel = 1;
	for (int a = 0; a < kAttributeCount; ++a)
		c.attributes[a] = attributes[a];
}

void Training::newCharacterWizardry5(Character &c) {
	c = Character();
	c.age = 686;
	c.status = kStatusOk;
	c.classType = kClassNone;
	c.race = kRaceNone;
	c.alignment = kAlignNone;
	c.level = c.maxLevel = 1;
	c.armorClass = 10;
}

int Training::rollBonusWizardry5(Dice &dice) {
	int bonus = 7 + dice.roll(4);
	if (dice.roll(20) == 10)
		bonus += 10;
	if (dice.roll(20) == 10)
		bonus += 10;
	return bonus;
}

void Training::setClassWizardry5(Character &c, int classType, Dice &dice) {
	const int16 *base = raceBase(c.race);
	for (int a = 0; a < kAttributeCount; ++a)
		c.attributes[a] = base[a];

	c.classType = classType;
	c.level = c.maxLevel = 1;
	c.experience = 0;
	c.marks = 0;
	c.deaths = 0;
	c.age += 52 * dice.roll(3) + 252;

	for (int i = 0; i < 7; ++i)
		c.mageSlots[i] = c.priestSlots[i] = 0;
	if (classType == kClassMage || classType == kClassBishop) {
		c.learnSpellWizardry5(1);
		c.learnSpellWizardry5(2);
		c.mageSlots[0] = 2;
	} else if (classType == kClassPriest) {
		c.learnSpellWizardry5(32);
		c.learnSpellWizardry5(33);
		c.priestSlots[0] = 2;
	}

	for (int i = 0; i < c.itemCount; ++i) {
		if (!c.items[i].cursed)
			c.items[i].equipped = false;
	}
}

void Training::finishWizardry5(Character &c, int classType, const int16 *attributes, Dice &dice) {
	setClassWizardry5(c, classType, dice);

	switch (classType) {
	case kClassFighter:
	case kClassLord:
		c.hpMax = 7 + dice.roll(4);
		break;
	case kClassMage:
		c.hpMax = 4;
		break;
	case kClassPriest:
		c.hpMax = 5 + dice.roll(4);
		break;
	case kClassThief:
	case kClassBishop:
		c.hpMax = 5 + dice.roll(3);
		break;
	case kClassSamurai:
		c.hpMax = 6 + dice.roll(6) + dice.roll(6);
		break;
	default:
		c.hpMax = 8;
		break;
	}
	c.hp = c.hpMax;

	// A weapon and an armour, known; a ninja gets nothing
	static const int16 kItems[kClassCount][2] = {
		{ 7, 16 }, { 4, 15 }, { 5, 15 }, { 6, 16 },
		{ 5, 15 }, { 7, 16 }, { 7, 16 }, { 0, 0 }
	};
	if (classType >= 0 && classType < kClassNinja) {
		c.itemCount = 0;
		c.addItem(kItems[classType][0], true);
		c.addItem(kItems[classType][1], true);
	}

	for (int a = 0; a < kAttributeCount; ++a)
		c.attributes[a] = attributes[a];
}

void Training::cleanNameWizardry5(Common::String &name) {
	for (uint i = 0; i < name.size(); ++i) {
		if (strchr("#$%&?^", name[i]))
			name.setChar('*', i);
	}
}

} // End of namespace Wizardry
