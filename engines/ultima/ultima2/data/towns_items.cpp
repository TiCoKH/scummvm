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

#include "ultima/ultima2/data/towns_items.h"

#include "common/util.h"

namespace Ultima {
namespace Ultima2 {
namespace Data {

static const char *const WEAPON_KEYS[TOWNS_WEAPON_COUNT] = {
	"weapon.hands",
	"weapon.dagger",
	"weapon.mace",
	"weapon.axe",
	"weapon.bow",
	"weapon.sword",
	"weapon.great_sword",
	"weapon.light_sword",
	"weapon.phaser",
	"weapon.quick_sword"
};

static const char *const ARMOUR_KEYS[TOWNS_ARMOUR_COUNT] = {
	"armour.skin",
	"armour.cloth",
	"armour.leather",
	"armour.chain",
	"armour.plate",
	"armour.reflect",
	"armour.power"
};

static const char *const ITEM_KEYS[TOWNS_ITEM_COUNT] = {
	"item.ring",
	"item.wand",
	"item.staff",
	"item.boots",
	"item.cloak",
	"item.helm",
	"item.gem",
	"item.ankh",
	"item.red_gem",
	"item.skull_key",
	"item.green_gem",
	"item.brass_button",
	"item.blue_tassle",
	"item.strange_coin",
	"item.green_idol",
	"item.tri_lithium"
};

static const char *const SPELL_KEYS[TOWNS_SPELL_COUNT] = {
	"spell.none",
	"spell.light",
	"spell.down_ladder",
	"spell.up_ladder",
	"spell.pass_wall",
	"spell.surface",
	"spell.prayer",
	"spell.magic_missile",
	"spell.blink",
	"spell.kill"
};

static const byte WEAPON_RANGES[TOWNS_WEAPON_COUNT] = { 1, 1, 1, 1, 3, 1, 1, 1, 3, 1 };
static const byte WEAPON_EFFECTS[TOWNS_WEAPON_COUNT] = { 13, 6, 13, 6, 10, 6, 6, 6, 10, 6 };

static const TownsBonus RACES[] = {
	{ TRACE_HUMAN, 0, 0, 0, 0, 0, 5, "race.human" },
	{ TRACE_ELF, 0, 5, 0, 0, 0, 0, "race.elf" },
	{ TRACE_DWARF, 5, 0, 0, 0, 0, 0, "race.dwarf" },
	{ TRACE_BOBBIT, -5, 0, 0, 0, 10, 0, "race.bobbit" }
};

static const TownsBonus SEXES[] = {
	{ TSEX_MALE, 0, 0, 10, 0, 0, 0, "sex.male" },
	{ TSEX_FEMALE, 0, 0, 0, 10, 0, 0, "sex.female" },
	{ TSEX_OTHER, 0, 0, 0, 0, 0, 0, "sex.other" }
};

static const TownsBonus CLASSES[] = {
	{ TCLASS_FIGHTER, 10, 10, 0, 0, 0, 0, "class.fighter" },
	{ TCLASS_CLERIC, 0, 0, 0, 0, 10, 0, "class.cleric" },
	{ TCLASS_WIZARD, 0, 0, 0, 0, 0, 10, "class.wizard" },
	{ TCLASS_THIEF, 0, 10, 0, 0, 0, 0, "class.thief" }
};

template<uint COUNT>
static const TownsBonus *findBonus(const TownsBonus (&list)[COUNT], char letter) {
	for (const TownsBonus &bonus : list) {
		if (bonus._letter == letter)
			return &bonus;
	}
	return nullptr;
}

const char *TownsItems::getWeaponKey(int weapon) {
	assert(weapon >= 0 && weapon < TOWNS_WEAPON_COUNT);
	return WEAPON_KEYS[weapon];
}

const char *TownsItems::getArmourKey(int armour) {
	assert(armour >= 0 && armour < TOWNS_ARMOUR_COUNT);
	return ARMOUR_KEYS[armour];
}

const char *TownsItems::getItemKey(int item) {
	assert(item >= 0 && item < TOWNS_ITEM_COUNT);
	return ITEM_KEYS[item];
}

const char *TownsItems::getSpellKey(int spell) {
	assert(spell >= 0 && spell < TOWNS_SPELL_COUNT);
	return SPELL_KEYS[spell];
}

int TownsItems::getRange(int weapon) {
	assert(weapon >= 0 && weapon < TOWNS_WEAPON_COUNT);
	return WEAPON_RANGES[weapon];
}

int TownsItems::getSoundEffect(int weapon) {
	assert(weapon >= 0 && weapon < TOWNS_WEAPON_COUNT);
	return WEAPON_EFFECTS[weapon];
}

int TownsItems::getPrice(int article, int intelligenceAndCharisma) {
	// One step cheaper each time the sum doubles
	int discount = 0;
	while (discount < 8 && (intelligenceAndCharisma >> discount) > 0)
		++discount;

	int price = 4;
	int previous = 4;
	for (int i = article + 7 - discount; i >= 0; --i) {
		const int next = price + previous;
		previous = price;
		price = next;
	}
	return price;
}

const TownsBonus *TownsItems::getRace(char letter) {
	return findBonus(RACES, letter);
}

const TownsBonus *TownsItems::getSex(char letter) {
	return findBonus(SEXES, letter);
}

const TownsBonus *TownsItems::getClass(char letter) {
	return findBonus(CLASSES, letter);
}

} // namespace Data
} // namespace Ultima2
} // namespace Ultima
