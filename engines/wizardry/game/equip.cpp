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

#include "wizardry/game/equip.h"
#include "wizardry/game/training.h"

namespace Wizardry {

const int16 Equip::KINDS[kKindCount] = { 0, 1, 2, 3, 4, 6 };

// How much each class and race lowers the five saving throws
static const int16 CLASS_SAVES[kClassCount][5] = {
	{ 3, 0, 0, 0, 0 },    // fighter
	{ 0, 0, 0, 0, 3 },    // mage
	{ 0, 3, 0, 0, 0 },    // priest
	{ 0, 0, 0, 3, 0 },    // thief
	{ 0, 2, 2, 0, 2 },    // bishop
	{ 2, 0, 0, 0, 2 },    // samurai
	{ 2, 2, 0, 0, 0 },    // lord
	{ 3, 2, 4, 3, 2 }     // ninja
};
static const int16 RACE_SAVES[6][5] = {
	{ 0, 0, 0, 0, 0 },
	{ 1, 0, 0, 0, 0 },    // human
	{ 0, 0, 2, 0, 0 },    // elf
	{ 0, 0, 0, 4, 0 },    // dwarf
	{ 0, 2, 0, 0, 0 },    // gnome
	{ 0, 0, 0, 0, 3 }     // hobbit
};

static bool isFighterKind(int classType) {
	return classType == kClassFighter || classType == kClassSamurai ||
		classType == kClassLord || classType == kClassNinja;
}

void Equip::begin(Character &c, const ItemList &items, bool unequip) {
	const int classType = CLIP<int>(c.classType, 0, kClassCount - 1);
	const int race = (c.race >= kRaceHuman && c.race <= kRaceHobbit) ? c.race : 0;

	const int base = MAX(20 - c.level / 5 - c.attributes[kLuck] / 6, 1);
	for (int i = 0; i < 5; ++i) {
		// Class and race lower it one after the other, never below 1
		int save = MAX(base - CLASS_SAVES[classType][i], 1);
		c.savingThrows[i] = MAX(save - RACE_SAVES[race][i], 1);
	}

	if (unequip) {
		for (int i = 0; i < c.itemCount; ++i)
			c.items[i].equipped = false;
	}

	c.hitBonus = (isFighterKind(classType) || classType == kClassPriest) ? c.level / 3 + 2 : c.level / 5;

	// Bare hands
	const Dice3 hands = { 2, (int16)(classType == kClassNinja ? 4 : 2), 0 };
	c.damage = hands;

	const int strength = c.attributes[kStrength];
	if (strength >= 16) {
		c.hitBonus += strength - 15;
		c.damage.bonus = strength - 15;
	} else if (strength < 6) {
		c.hitBonus += strength - 6;
	}

	c.healPoints = 0;
	c.criticalHits = (classType == kClassNinja);
	c.armorClass = 10;
	c.swingCount = 1;
	if (isFighterKind(classType))
		c.swingCount = 1 + c.level / 5 + (classType == kClassNinja ? 1 : 0);
	c.swingCount = MIN<int>(c.swingCount, 10);

	// What is carried counts here, equipped or not
	c.protectVs = c.resist = c.doubleDamageVs = 0;
	for (int i = 0; i < c.itemCount; ++i) {
		const int id = c.items[i].id;
		if (id < 0 || id >= (int)items.size())
			continue;

		c.healPoints = MAX(c.healPoints, items[id].healPoints);
		c.protectVs |= items[id].protectVs & 0x3fff;
		c.resist |= items[id].resist & 0x7f;
	}
}

void Equip::applyItem(Character &c, uint slot, const ItemList &items) {
	const Item &item = items[c.items[slot].id];
	c.items[slot].cursed = item.cursed;

	if (item.alignment == 0 || item.alignment == c.alignment) {
		c.swingCount = MAX(c.swingCount, item.swings);
		c.armorClass -= item.armorMod;
		c.hitBonus += item.hitMod;

		if (item.kind == 0) {
			// The weapon's dice, with the bonus of strength on top
			const int16 bonus = c.damage.bonus;
			c.damage = item.damage;
			c.damage.bonus += bonus;
			c.criticalHits |= item.criticalHits;
			c.doubleDamageVs = item.doubleDamageVs;
		}
	} else {
		--c.hitBonus;
		++c.armorClass;
		c.criticalHits = false;
		c.items[slot].cursed = true;
	}
}

void Equip::end(Character &c, bool anyApplied) {
	if (c.classType == kClassNinja && !anyApplied)
		c.armorClass -= c.level / 3 + 2;
}

void Equip::recalc(Character &c, const ItemList &items) {
	bool any = false;
	begin(c, items, false);

	for (int i = 0; i < c.itemCount; ++i) {
		if (c.items[i].equipped && c.items[i].id >= 0 && c.items[i].id < (int)items.size()) {
			applyItem(c, i, items);
			any = true;
		}
	}

	end(c, any);
}

// Wizardry V: the bishop's piety save is lowered by 3, not 2
static const int16 CLASS_SAVES_5[kClassCount][5] = {
	{ 3, 0, 0, 0, 0 },    // fighter
	{ 0, 0, 0, 0, 3 },    // mage
	{ 0, 3, 0, 0, 0 },    // priest
	{ 0, 0, 0, 3, 0 },    // thief
	{ 0, 2, 2, 0, 3 },    // bishop
	{ 2, 0, 0, 0, 2 },    // samurai
	{ 2, 2, 0, 0, 0 },    // lord
	{ 3, 2, 4, 3, 2 }     // ninja
};

void Equip::beginWizardry5(Character &c, const ItemList &items, bool unequip) {
	const int classType = CLIP<int>(c.classType, 0, kClassCount - 1);
	const int race = (c.race >= kRaceHuman && c.race <= kRaceHobbit) ? c.race : 0;

	const int base = CLIP(20 - c.level / 5 - c.attributes[kLuck] / 6, 1, 16);
	for (int i = 0; i < 5; ++i) {
		int save = MAX(base - CLASS_SAVES_5[classType][i], 1);
		c.savingThrows[i] = MAX(save - RACE_SAVES[race][i], 1);
	}

	c.bodyArmor = 0;
	for (int i = 0; i < c.itemCount; ++i) {
		c.items[i].armor = false;
		if (unequip)
			c.items[i].equipped = false;
	}

	if (classType == kClassFighter || classType >= kClassSamurai)
		c.hitBonus = c.level / 2 + 1 + (classType >= kClassSamurai ? 1 : 0);
	else if (classType == kClassPriest || classType == kClassThief)
		c.hitBonus = c.level / 3 + (classType == kClassPriest ? 1 : 0);
	else
		c.hitBonus = c.level / 4;

	const Dice3 hands = { 2, 2, 0 };
	c.damage = hands;

	const int strength = c.attributes[kStrength];
	if (strength > 15) {
		c.hitBonus += strength - 15;
		c.damage.bonus = strength - 15;
	} else if (strength < 6) {
		c.hitBonus = MAX(c.hitBonus + strength - 6, 0);
	}

	c.healPoints = 0;
	c.criticalHits = (classType == kClassNinja);
	c.resistChance[0] = c.resistChance[1] = 0;
	c.armorClass = 10;
	c.weaponRange = 0;

	if (classType == kClassFighter || classType >= kClassSamurai)
		c.swingCount = MIN(1 + c.level / 5 + (classType == kClassNinja ? 1 : 0), 10);
	else if (classType == kClassThief)
		c.swingCount = MIN(1 + c.level / 8, 4);
	else
		c.swingCount = MIN(1 + c.level / 12, 2 + (classType == kClassPriest ? 1 : 0));

	// UTILITIE 29
	c.protectVs &= ~0x3fff;
	c.resist &= ~0x7f;
	c.doubleDamageVs &= ~0x3fff;
	c.clearExtraProtectionWizardry5();

	// UTILITIE 23: what is carried, if it is not against its owner
	for (int i = 0; i < c.itemCount; ++i) {
		const int id = c.items[i].id;
		if (id < 0 || id >= (int)items.size())
			continue;

		const Item &item = items[id];
		if (item.cursed || (item.alignment != 0 && item.alignment != c.alignment))
			continue;
		c.healPoints = MAX(c.healPoints, item.healPoints);
		c.protectVs |= item.protectVs & 0x3fff;
		c.resist |= item.resist & 0x7f;
	}
}

void Equip::applyItemWizardry5(Character &c, uint slot, const ItemList &items) {
	ItemSlot &s = c.items[slot];
	const Item &item = items[s.id];
	s.cursed = item.cursed;
	s.armor = (item.kind == 1);
	if (s.armor)
		c.bodyArmor = MAX<int16>(item.armorMod, 0);

	if (item.healPoints < 0)
		c.healPoints += item.healPoints;
	c.protectVs |= item.protectVs & 0x3fff;
	c.resist |= item.resist & 0x7f;

	if (item.alignment == 0 || item.alignment == c.alignment) {
		c.swingCount = MAX(c.swingCount, item.swings);
		c.armorClass -= item.armorMod;
		c.hitBonus += item.hitMod;
		for (int i = 0; i < 2; ++i)
			c.resistChance[i] = MIN(c.resistChance[i] + item.resistChance[i], 100);

		if (item.kind == 0) {
			const int16 bonus = c.damage.bonus;
			c.damage = item.damage;
			c.damage.bonus += bonus;
			c.criticalHits |= item.criticalHits;
			c.doubleDamageVs = item.doubleDamageVs;
			c.weaponRange = item.range;
		}
	} else {
		--c.hitBonus;
		++c.armorClass;
		c.criticalHits = false;
		s.cursed = true;
	}
}

void Equip::endWizardry5(Character &c, bool anyApplied) {
	if (c.classType != kClassNinja || anyApplied)
		return;

	c.armorClass = 10 - c.level / 2 - 2;
	if (c.level > 8)
		c.weaponRange = 1;
	c.damage.sides = MIN(4 + (c.level / 8) * 2, 10);
}

void Equip::recalcWizardry5(Character &c, const ItemList &items) {
	bool any = false;
	beginWizardry5(c, items, false);

	for (int i = 0; i < c.itemCount; ++i) {
		if (c.items[i].equipped && c.items[i].id >= 0 && c.items[i].id < (int)items.size()) {
			applyItemWizardry5(c, i, items);
			any = true;
		}
	}

	endWizardry5(c, any);
}

Common::Array<uint> Equip::candidates(const Character &c, int kind, const ItemList &items) {
	Common::Array<uint> result;

	for (int i = 0; i < c.itemCount; ++i) {
		const int id = c.items[i].id;
		if (id > 0 && id < (int)items.size() && items[id].kind == kind && items[id].usableBy(c))
			result.push_back(i);
	}

	return result;
}

bool Equip::hasPower(const Character &c, uint slot, const ItemList &items) {
	const int id = c.items[slot].id;
	return id > 0 && id < (int)items.size() && items[id].specialPower > 0 && items[id].usableBy(c);
}

Equip::IdentifyResult Equip::identify(Character &c, uint slot, const ItemList &items, Dice &dice,
		bool &cursed) {
	cursed = false;
	ItemSlot &s = c.items[slot];
	if (s.identified)
		return kAlreadyKnown;

	s.identified = (int)dice.roll(100) > 90 - 5 * c.level;
	const IdentifyResult result = s.identified ? kIdentified : kNoClue;

	if ((int)dice.roll(100) < 35 - 3 * c.level && s.id >= 0 && s.id < (int)items.size()) {
		s.cursed = items[s.id].cursed;
		cursed = s.cursed;
	}
	return result;
}

Equip::IdentifyResult Equip::identifyWizardry5(Character &c, uint slot, const ItemList &items, Dice &dice,
		bool &cursed) {
	cursed = false;
	ItemSlot &s = c.items[slot];
	if (s.identified || s.id < 0 || s.id >= (int)items.size())
		return kAlreadyKnown;

	const Item &item = items[s.id];
	const int chance = CLIP<int>(20 * (c.level - item.identifyLevel + 1), 5, 75);
	s.identified = (int)dice.roll(100) < chance;

	const bool touched = (int)dice.roll(100) < (95 - chance) / 4;
	if (item.identifyLevel * 2 > c.level && touched) {
		if (c.status < kStatusAfraid)
			c.status = kStatusAfraid;
		s.cursed = item.cursed;
		cursed = s.cursed;
		return kTouched;
	}
	return s.identified ? kIdentified : kNoClue;
}

namespace {

// Wizardry III's crystals, by item number
enum {
	kNeutralCrystal = 2,
	kEvilCrystal = 3,
	kGoodCrystal = 4
};

/** Hit points lost in proportion to the levels; none left: ashes */
void drainHitPoints(Character &c, int levels) {
	if (c.maxLevel > 0)
		c.hpMax -= levels * c.hpMax / c.maxLevel;
	c.hp = MIN(c.hp, c.hpMax);
	if (c.hp < 1)
		c.status = kStatusAshes;
}

} // End of anonymous namespace

Equip::PowerText Equip::invokePower(Party &party, uint member, uint slot, const ItemList &items, Dice &dice) {
	Character &c = party.member(member);
	const Item &item = items[c.items[slot].id];
	const int power = item.specialPower;

	// The item may be used up. One known turns into one known.
	if ((int)dice.roll(100) < item.changeChance) {
		c.items[slot].id = item.changeTo;
		if (c.items[slot].identified && item.changeTo > 0)
			party.museum().addItem(item.changeTo);
	}

	return applyPower(party, member, power, dice);
}

Equip::PowerText Equip::applyPower(Party &party, uint member, int power, Dice &dice) {
	Character &c = party.member(member);
	if (power >= 1 && power <= 12) {
		// An attribute up or down, as long as it stays within 3 to 18
		const int attribute = (power - 1) % 6;
		const int value = c.attributes[attribute] + (power <= 6 ? 1 : -1);
		if (value > 2 && value < 19)
			c.attributes[attribute] = value;
		return kPowerSilent;
	}

	switch (power) {
	case 13:
		// A year younger, but not below twenty
		if (c.age > 1040)
			c.age -= 52;
		break;
	case 14:
		c.age += 52;
		break;
	case 15:
		c.classType = kClassSamurai;
		break;
	case 16:
		c.classType = kClassLord;
		break;
	case 17:
		c.classType = kClassNinja;
		break;
	case 18:
		c.gold = MIN<int64>(c.gold + 50000, 999999999999LL);
		break;
	case 19:
		c.experience = MIN<int64>(c.experience + 50000, 999999999999LL);
		break;
	case 20:
		c.status = kStatusLost;
		break;
	case 21:
		c.status = kStatusOk;
		c.hp = c.hpMax;
		c.poison = 0;
		break;
	case 22:
		++c.hpMax;
		break;
	case 23:
		for (uint i = 0; i < party.size(); ++i)
			party.member(i).hp = party.member(i).hpMax;
		break;
	case 24:
		// Samurai, lord or ninja
		c.classType = kClassSamurai + dice.roll(3);
		break;
	case 25:
		// One of the first five classes, at the price of one's life
		c.classType = kClassFighter + dice.roll(5);
		c.status = kStatusDead;
		c.hp = 0;
		break;
	case 26:
	case 27:
		for (int i = 0; i < 7; ++i)
			c.mageSlots[i] = c.priestSlots[i] = 9;
		// The second of these also wipes the spell books
		if (power == 27) {
			for (uint spell = 1; spell <= 50; ++spell)
				c.forgetSpell(spell);
		}
		break;
	case 28:
	case 29: {
		// Wizardry III: the crystal of good (28) or of evil (29). Either
		// way, every crystal of good and evil in the party breaks.
		bool good = false, evil = false;
		for (uint i = 0; i < party.size(); ++i) {
			Character &m = party.member(i);
			for (int s = 0; s < m.itemCount; ++s) {
				good |= m.items[s].id == kGoodCrystal;
				evil |= m.items[s].id == kEvilCrystal;
				if (m.items[s].id == kGoodCrystal || m.items[s].id == kEvilCrystal)
					m.items[s].id = 0;
			}
		}

		const int own = (power == 28) ? kAlignGood : kAlignEvil;
		if (c.alignment == own) {
			if (!good || !evil)
				return kPowerBalance;
			// Both together become the neutral crystal
			for (int s = 0; s < c.itemCount; ++s) {
				if (c.items[s].id == 0) {
					c.items[s].id = kNeutralCrystal;
					c.items[s].equipped = c.items[s].cursed = c.items[s].identified = false;
					break;
				}
			}
			return kPowerSilent;
		}

		if (c.alignment == kAlignNeutral) {
			drainHitPoints(c, 1);
			return kPowerExtremes;
		}

		for (uint i = 0; i < party.size(); ++i)
			drainHitPoints(party.member(i), 1);
		drainHitPoints(c, 3);
		if (c.status < kStatusLost)
			c.status = (c.level < 5) ? kStatusLost : kStatusAshes;
		return kPowerPerish;
	}
	case 30:
		// Wizardry III: the orb shows nothing
		return kPowerScrying;
	default:
		break;
	}

	return kPowerSilent;
}

void Equip::invokePowerWizardry5(Party &party, uint member, uint slot, const ItemList &items, Dice &dice) {
	Character &c = party.member(member);
	const Item &item = items[c.items[slot].id];

	if ((int)dice.roll(100) < item.changeChance)
		c.items[slot].id = item.changeTo;

	applyPowerWizardry5(party, member, item.specialPower, item.spellPower, dice);
}

namespace {

/** UTILITIE 19: an attribute changes only within 3 and 18 */
void changeAttribute(Character &c, int attribute, int delta) {
	const int value = c.attributes[attribute] + delta;
	if (value > 2 && value < 19)
		c.attributes[attribute] = value;
}

/** UTILITIE 21 */
void kill(Character &c, int status) {
	if (c.status < kStatusDead)
		++c.deaths;
	c.status = status;
	c.hp = 0;
	c.poison = 0;
}

/** UTILITIE 20 */
void setAllSlots(Character &c, int16 count) {
	for (int i = 0; i < 7; ++i)
		c.mageSlots[i] = c.priestSlots[i] = count;
}

void heal(Character &c) {
	c.status = kStatusOk;
	c.hp = c.hpMax;
	c.poison = 0;
}

void youngerByAYear(Character &c) {
	if (c.age > 988)
		c.age -= 52;
}

void raiseHpMax(Character &c, Dice &dice) {
	c.hpMax += dice.roll(4) + 1;
}

void lowerHpMax(Character &c, Dice &dice) {
	c.hpMax = MAX<int>(c.hpMax - (int)dice.roll(4) - 1, 0);
}

} // End of anonymous namespace

void Equip::applyPowerWizardry5(Party &party, uint member, int power, int spell, Dice &dice) {
	Character &c = party.member(member);

	if (power >= 1 && power <= 6) {
		changeAttribute(c, power - 1, 1);
		return;
	}
	if (power >= 7 && power <= 12) {
		changeAttribute(c, power - 7, -1);
		return;
	}

	switch (power) {
	case 13:
		youngerByAYear(c);
		break;
	case 14:
		c.age += 52;
		break;
	case 15:
		heal(c);
		break;
	case 16:
		for (uint i = 0; i < party.size(); ++i)
			heal(party.member(i));
		break;
	case 17:
		raiseHpMax(c, dice);
		break;
	case 18:
		lowerHpMax(c, dice);
		youngerByAYear(c);
		break;
	case 19:
		setAllSlots(c, 9);
		break;
	case 20:
		setAllSlots(c, 0);
		break;
	case 21:
		if (spell > 0)
			c.learnSpellWizardry5(spell);
		break;
	case 22:
		if (spell > 0)
			c.forgetSpellWizardry5(spell);
		break;
	case 23:
		changeAttribute(c, kPiety, 1);
		kill(c, kStatusAshes);
		break;
	case 24:
		kill(c, kStatusDead);
		break;
	case 25:
		c.status = MAX<int16>(c.status, kStatusParalysed);
		break;
	case 26:
		c.status = MAX<int16>(c.status, kStatusStoned);
		break;
	case 27:
		if (c.swingCount < 9)
			++c.swingCount;
		c.damage.bonus = c.level * 2;
		c.hitBonus += 2;
		c.criticalHits = true;
		changeAttribute(c, kVitality, -1);
		c.age += 52;
		break;
	case 28:
		lowerHpMax(c, dice);
		changeAttribute(c, kVitality, 1);
		break;
	case 29:
		raiseHpMax(c, dice);
		kill(c, kStatusAshes);
		break;
	case 30:
		if (c.status < kStatusDead)
			heal(c);
		break;
	case 31:
		raiseHpMax(c, dice);
		changeAttribute(c, kVitality, -1);
		break;
	case 32:
		changeAttribute(c, kStrength, 1);
		changeAttribute(c, kAgility, 1);
		changeAttribute(c, kLuck, 1);
		break;
	case 33:
		if (c.status < kStatusDead)
			c.hp = c.hpMax;
		break;
	case 34:
		changeAttribute(c, kStrength, -1);
		changeAttribute(c, kAgility, 1);
		break;
	case 35:
		changeAttribute(c, kStrength, 1);
		changeAttribute(c, kLuck, -1);
		break;
	case 36:
		changeAttribute(c, kPiety, -1);
		youngerByAYear(c);
		break;
	default:
		break;
	}
}

} // End of namespace Wizardry
