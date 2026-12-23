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
#include "goldbox/secret/data/secret_random_item.h"
#include "common/util.h"

namespace Goldbox {
namespace Secret {

using Data::Items::CharacterItem;
using Data::Items::IItemRollSource;

namespace {

/** One row of a roll: up to this result, the item type. */
struct RollRow {
	uint8 last;
	uint8 type;
};

uint8 rollType(IItemRollSource &source, int sides, const RollRow *rows) {
	const int roll = source.rollDice(1, sides);
	while (roll > rows->last)
		++rows;
	return rows->type;
}

const uint8 kPotionType = 47;
const uint8 kMageScrollType = 39;
const uint8 kClericScrollType = 40;

/** A ready-made item: names, weight, value and effects. */
struct FixedItem {
	uint8 names[3];
	uint16 weight;
	uint16 value;
	uint8 effects[3];
};

const FixedItem kPotions[] = {
	{ { 95, 94, 53 }, 1, 400, { 3, 99, 0 } },
	{ { 95, 90, 53 }, 1, 200, { 1, 62, 0 } },
	{ { 92, 90, 53 }, 1, 225, { 1, 57, 0 } },
	{ { 104, 90, 53 }, 1, 500, { 1, 97, 0 } }
};
const FixedItem kType53Item = { { 80, 90, 53 }, 1, 550, { 1, 59, 0 } };
const FixedItem kType52Item = { { 98, 90, 51 }, 1, 5500, { 30, 65, 0 } };
const FixedItem kSpecialMace = { { 88, 90, 7 }, 20, 1500, { 1, 60, 0 } };

/** The scroll spells of one level. */
struct SpellRow {
	uint8 count;
	uint8 spells[11];
};

const SpellRow kMageSpells[] = {
	{ 10, { 9, 10, 13, 16, 17, 19, 20, 14, 15, 12 } },
	{ 7, { 29, 30, 31, 32, 33, 34, 35 } },
	{ 11, { 45, 46, 48, 49, 50, 51, 52, 53, 54, 55, 47 } },
	{ 10, { 81, 82, 83, 84, 85, 86, 87, 88, 89, 100 } },
	{ 4, { 91, 92, 93, 94 } },
	{ 5, { 111, 112, 113, 114, 110 } },
	{ 3, { 115, 116, 117 } }
};

const SpellRow kClericSpells[] = {
	{ 8, { 1, 2, 3, 4, 5, 6, 7, 8 } },
	{ 7, { 22, 23, 24, 25, 26, 27, 28 } },
	{ 8, { 37, 38, 39, 40, 46, 42, 43, 44 } },
	{ 6, { 58, 66, 67, 68, 69, 70 } },
	{ 6, { 71, 72, 73, 74, 75, 76 } },
	{ 2, { 36, 56 } }
};

void setNames(CharacterItem &item, uint8 name1, uint8 name2, uint8 name3) {
	item.nameCode1 = name1;
	item.nameCode2 = name2;
	item.nameCode3 = name3;
}

/** RandomBonus. */
uint8 rollBonus(IItemRollSource &source) {
	const int roll = source.rollDice(1, 10);
	return roll <= 6 ? 1 : (roll <= 9 ? 2 : 3);
}

void setFixed(CharacterItem &item, const FixedItem &fixed) {
	setNames(item, fixed.names[0], fixed.names[1], fixed.names[2]);
	item.bonus = 1;
	item.saveBonus = 0;
	item.weight = fixed.weight;
	item.stackSize = 0;
	item.value = fixed.value;
	item.effect1 = fixed.effects[0];
	item.effect2 = fixed.effects[1];
	item.effect3 = fixed.effects[2];
}

/** Weight, and a bundle of 20 for what comes in bundles. */
void setWeight(CharacterItem &item) {
	item.stackSize = 0;
	switch (item.typeIndex) {
	case 1:
	case 17:
		item.weight = 75;
		break;
	case 6:
	case 14:
	case 15:
	case 23:
	case 25:
	case 29:
	case 37:
		item.weight = 50;
		break;
	case 9:
		item.weight = 125;
		break;
	case 8:
	case 16:
	case 24:
		item.weight = 100;
		break;
	case 31:
	case 70:
		item.weight = 150;
		break;
	case 71:
		item.weight = 175;
		break;
	case 4:
	case 50:
		item.weight = 10;
		break;
	case 5:
		item.weight = 5;
		item.stackSize = 20;
		break;
	case 10:
	case 18:
		item.weight = 60;
		break;
	case 22:
		item.weight = 80;
		break;
	case 7:
		item.weight = 20;
		break;
	case 13:
		item.weight = 40;
		break;
	case 19:
		item.weight = 35;
		break;
	case 20:
	case 32:
		item.weight = 250;
		break;
	case 33:
		item.weight = 400;
		break;
	case 34:
		item.weight = 300;
		break;
	case 35:
		item.weight = 350;
		break;
	case 36:
		item.weight = 450;
		break;
	case 28:
	case 59:
		item.weight = 1;
		break;
	default:
		item.weight = 4;
		item.stackSize = 20;
		break;
	}
}

/** The value of one plus. */
uint16 valuePerPlus(uint8 typeIndex) {
	switch (typeIndex) {
	case 5:
	case 12:
	case 30:
		return 50;
	case 37:
		return 1250;
	case 32:
	case 33:
	case 50:
		return 1500;
	case 34:
		return 1750;
	case 35:
		return 2000;
	case 36:
		return 2500;
	default:
		return 1000;
	}
}

void makeWeaponOrArmor(CharacterItem &item, IItemRollSource &source) {
	const uint8 type = item.typeIndex;
	const uint8 kPlusName = 110; // "+1" is the next one
	bool special = false;
	item.bonus = rollBonus(source);
	const uint8 plusName = kPlusName + item.bonus;
	switch (type) {
	case 7:
		special = source.rollDice(1, 5) == 5;
		setNames(item, 0, plusName, type);
		break;
	case 29:
		setNames(item, plusName, 28, type);
		item.hidden = 4;
		break;
	case 31:
		setNames(item, plusName, 48, type);
		item.hidden = 4;
		break;
	case 32:
	case 33:
	case 34:
	case 35:
	case 36:
		setNames(item, plusName, 47, type);
		item.hidden = 4;
		break;
	case 50:
		item.bonus = 4;
		setNames(item, 107, 90, type);
		break;
	case 59:
		item.bonus = 1;
		item.saveBonus = 1;
		setNames(item, kPlusName + 1, 49, 46);
		break;
	default:
		setNames(item, 0, plusName, type);
		break;
	}
	setWeight(item);
	item.value = item.bonus * valuePerPlus(type);
	if (special)
		setFixed(item, kSpecialMace);
}

void makeScroll(CharacterItem &item, IItemRollSource &source) {
	const bool mage = item.typeIndex == kMageScrollType;
	const SpellRow *rows = mage ? kMageSpells : kClericSpells;
	const int levels = mage ? ARRAYSIZE(kMageSpells) : ARRAYSIZE(kClericSpells);
	uint8 *const spells[] = { &item.effect1, &item.effect2, &item.effect3 };

	const int count = source.rollDice(1, 3);
	setNames(item, static_cast<uint8>(99 + count), 39, mage ? 40 : 38);
	item.bonus = 1;
	item.hidden = mage ? 4 : 0;
	item.weight = 25;
	item.stackSize = 0;
	for (int i = 0; i < count; ++i) {
		const int level = source.rollDice(1, levels);
		const SpellRow &row = rows[level - 1];
		*spells[i] = row.spells[source.rollDice(1, row.count) - 1];
		item.value += level * 150;
	}
}

} // namespace

uint8 rollItemType(IItemRollSource &source) {
	const int roll = source.rollDice(1, 100);
	if (roll <= 31) {
		static const RollRow kCommon[] = {
			{ 2, 6 }, { 6, 8 }, { 8, 70 }, { 9, 15 }, { 10, 29 }
		};
		static const RollRow kMissiles[] = { { 1, 5 }, { 2, 12 }, { 3, 30 } };
		static const RollRow kWeapons[] = {
			{ 3, 7 }, { 6, 24 }, { 9, 22 }, { 12, 25 }, { 14, 23 }, { 17, 28 },
			{ 20, 15 }
		};
		static const RollRow kSwords[] = {
			{ 8, 18 }, { 13, 17 }, { 14, 13 }, { 15, 16 }, { 18, 19 }, { 20, 20 }
		};
		static const RollRow kRare[] = {
			{ 1, 1 }, { 3, 4 }, { 5, 9 }, { 6, 10 }, { 7, 14 }, { 8, 71 }
		};
		const int kind = source.rollDice(1, 100);
		if (kind <= 20)
			return rollType(source, 10, kCommon);
		if (kind <= 44)
			return rollType(source, 3, kMissiles);
		if (kind <= 60)
			return rollType(source, 20, kWeapons);
		if (source.rollDice(1, 4) < 4)
			return rollType(source, 20, kSwords);
		return rollType(source, 8, kRare);
	}
	if (roll <= 62)
		return kMageScrollType;
	if (roll <= 70)
		return kClericScrollType;
	if (roll <= 80)
		return 37;
	if (roll <= 85)
		return 59;
	if (roll <= 95) {
		static const RollRow kArmor[] = {
			{ 3, 31 }, { 11, 35 }, { 16, 36 }, { 17, 32 }, { 18, 33 }, { 20, 34 }
		};
		return rollType(source, 20, kArmor);
	}
	static const RollRow kMagic[] = {
		{ 2, 50 }, { 4, kPotionType }, { 5, 52 }, { 6, 53 }
	};
	return rollType(source, 6, kMagic);
}

CharacterItem generateItem(uint8 typeIndex, IItemRollSource &source) {
	CharacterItem item = CharacterItem();
	item.typeIndex = typeIndex;
	item.hidden = 6;

	if ((typeIndex >= 1 && typeIndex <= 37) || typeIndex == 50
			|| typeIndex == 59 || typeIndex == 70 || typeIndex == 71)
		makeWeaponOrArmor(item, source);
	else if (typeIndex == kMageScrollType || typeIndex == kClericScrollType)
		makeScroll(item, source);
	else if (typeIndex == kPotionType)
		setFixed(item, kPotions[(source.rollDice(1, 8) - 1) / 2]);
	else if (typeIndex == 52)
		setFixed(item, kType52Item);
	else if (typeIndex == 53)
		setFixed(item, kType53Item);
	return item;
}

} // namespace Secret
} // namespace Goldbox
