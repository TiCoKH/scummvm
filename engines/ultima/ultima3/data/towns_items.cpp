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

#include "ultima/ultima3/data/towns_items.h"

#include "common/util.h"
#include "ultima/shared/fmt/towns_sound.h"

namespace Ultima {
namespace Ultima3 {
namespace Data {

struct LetterName {
	char _letter;
	const char *_key;
};

static const char *const WEAPON_KEYS[TOWNS_WEAPON_COUNT] = {
	"weapon.hand",
	"weapon.dagger",
	"weapon.mace",
	"weapon.sling",
	"weapon.axe",
	"weapon.bow",
	"weapon.sword",
	"weapon.two_handed_sword",
	"weapon.axe_2",
	"weapon.bow_2",
	"weapon.sword_2",
	"weapon.gloves",
	"weapon.axe_4",
	"weapon.bow_4",
	"weapon.sword_4",
	"weapon.exotic",
	"weapon.hama",
	"weapon.ninjya"
};

static const char *const ARMOUR_KEYS[TOWNS_ARMOUR_COUNT] = {
	"armour.skin",
	"armour.cloth",
	"armour.leather",
	"armour.chain",
	"armour.plate",
	"armour.chain_2",
	"armour.plate_2",
	"armour.exotic"
};

static const char *const WIZARD_SPELL_KEYS[TOWNS_SPELL_COUNT] = {
	"wizard_spell.repond",
	"wizard_spell.mittar",
	"wizard_spell.lorum",
	"wizard_spell.dor_acron",
	"wizard_spell.sur_acron",
	"wizard_spell.fulgar",
	"wizard_spell.dag_acron",
	"wizard_spell.mentar",
	"wizard_spell.dag_lorum",
	"wizard_spell.fal_divi",
	"wizard_spell.noxum",
	"wizard_spell.decorp",
	"wizard_spell.altair",
	"wizard_spell.dag_mentar",
	"wizard_spell.necorp",
	"wizard_spell.none"
};

static const char *const CLERIC_SPELL_KEYS[TOWNS_SPELL_COUNT] = {
	"cleric_spell.pontori",
	"cleric_spell.appar_unem",
	"cleric_spell.sanctu",
	"cleric_spell.luminae",
	"cleric_spell.rec_su",
	"cleric_spell.rec_du",
	"cleric_spell.lib_rec",
	"cleric_spell.alcort",
	"cleric_spell.sequitu",
	"cleric_spell.sominae",
	"cleric_spell.sanctu_mani",
	"cleric_spell.vieda",
	"cleric_spell.excuun",
	"cleric_spell.surmandum",
	"cleric_spell.zxkuqyb",
	"cleric_spell.anju_sermani"
};

static const LetterName SEXES[] = {
	{ TSEX_MALE, "sex.male" },
	{ TSEX_FEMALE, "sex.female" },
	{ TSEX_OTHER, "sex.other" }
};

static const LetterName STATUSES[] = {
	{ TSTATUS_GOOD, "condition.good" },
	{ TSTATUS_POISONED, "condition.poisoned" },
	{ TSTATUS_DEAD, "condition.dead" },
	{ TSTATUS_ASHES, "condition.ashes" }
};

// The last weapons and armour aren't in the shops
static const uint16 WEAPON_PRICES[] = {
	0, 5, 30, 60, 125, 350, 200, 250, 400, 1050, 800, 1200, 2700, 6550, 4550
};
static const uint16 WEAPON_VALUES[] = {
	0, 1, 7, 15, 31, 85, 50, 60, 100, 260, 200, 300, 675, 1630, 1135
};
static const uint16 ARMOUR_PRICES[] = { 0, 75, 195, 575, 2500, 6130, 8250 };
static const uint16 ARMOUR_VALUES[] = { 0, 15, 39, 115, 500, 1225, 1650 };

static const TownsRaceInfo RACES[] = {
	{ TRACE_HUMAN, 75, 75, 75, 75, "race.human" },
	{ TRACE_ELF, 75, 99, 75, 50, "race.elf" },
	{ TRACE_DWARF, 99, 75, 50, 75, "race.dwarf" },
	{ TRACE_BOBBIT, 75, 50, 75, 99, "race.bobbit" },
	{ TRACE_FUZZY, 25, 99, 99, 75, "race.fuzzy" }
};

static const TownsProfessionInfo PROFESSIONS[] = {
	{ TPROFESSION_FIGHTER, 17, 8, TSPELLS_NONE, 0, "type.fighter" },
	{ TPROFESSION_CLERIC, 3, 4, TSPELLS_CLERIC, 4, "type.cleric" },
	{ TPROFESSION_WIZARD, 2, 2, TSPELLS_WIZARD, 8, "type.wizard" },
	{ TPROFESSION_THIEF, 7, 3, TSPELLS_NONE, 12, "type.thief" },
	{ TPROFESSION_PALADIN, 16, 5, TSPELLS_CLERIC, 16, "type.paladin" },
	{ TPROFESSION_LARK, 16, 2, TSPELLS_WIZARD, 24, "type.lark" },
	{ TPROFESSION_BARBARIAN, 16, 3, TSPELLS_NONE, 20, "type.barbarian" },
	{ TPROFESSION_DRUID, 3, 2, TSPELLS_BOTH, 32, "type.druid" },
	{ TPROFESSION_ILLUSIONIST, 3, 3, TSPELLS_CLERIC, 28, "type.illusionist" },
	{ TPROFESSION_ALCHEMIST, 2, 2, TSPELLS_WIZARD, 36, "type.alchemist" },
	{ TPROFESSION_RANGER, 11, 7, TSPELLS_BOTH, 40, "type.ranger" }
};

template<uint COUNT>
static const char *findName(const LetterName (&list)[COUNT], char letter) {
	for (const LetterName &name : list) {
		if (name._letter == letter)
			return name._key;
	}
	return nullptr;
}

template<class T, uint COUNT>
static const T *findInfo(const T (&list)[COUNT], char letter) {
	for (const T &info : list) {
		if (info._letter == letter)
			return &info;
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

const char *TownsItems::getWizardSpellKey(int spell) {
	assert(spell >= 0 && spell < TOWNS_SPELL_COUNT);
	return WIZARD_SPELL_KEYS[spell];
}

const char *TownsItems::getClericSpellKey(int spell) {
	assert(spell >= 0 && spell < TOWNS_SPELL_COUNT);
	return CLERIC_SPELL_KEYS[spell];
}

const char *TownsItems::getSexKey(char letter) {
	return findName(SEXES, letter);
}

const char *TownsItems::getStatusKey(char letter) {
	return findName(STATUSES, letter);
}

int TownsItems::getWeaponPrice(int weapon) {
	assert(weapon >= 0 && weapon < TOWNS_WEAPON_COUNT);
	return weapon < ARRAYSIZE(WEAPON_PRICES) ? WEAPON_PRICES[weapon] : 0;
}

int TownsItems::getArmourPrice(int armour) {
	assert(armour >= 0 && armour < TOWNS_ARMOUR_COUNT);
	return armour < ARRAYSIZE(ARMOUR_PRICES) ? ARMOUR_PRICES[armour] : 0;
}

int TownsItems::getWeaponValue(int weapon) {
	assert(weapon >= 0 && weapon < TOWNS_WEAPON_COUNT);
	return weapon < ARRAYSIZE(WEAPON_VALUES) ? WEAPON_VALUES[weapon] : 0;
}

int TownsItems::getArmourValue(int armour) {
	assert(armour >= 0 && armour < TOWNS_ARMOUR_COUNT);
	return armour < ARRAYSIZE(ARMOUR_VALUES) ? ARMOUR_VALUES[armour] : 0;
}

bool TownsItems::isMissileWeapon(int weapon) {
	return weapon == TWEAPON_SLING || weapon == TWEAPON_BOW || weapon == TWEAPON_BOW_2 ||
		weapon == TWEAPON_BOW_4 || weapon == TWEAPON_NINJYA;
}

int TownsItems::getSoundEffect(int weapon) {
	if (isMissileWeapon(weapon))
		return Shared::kEffectSpell;

	switch (weapon) {
	case TWEAPON_HAND:
	case TWEAPON_MACE:
	case TWEAPON_GLOVES:
		return Shared::kEffectPunch;
	default:
		return Shared::kEffectSword;
	}
}

const TownsRaceInfo *TownsItems::getRace(char letter) {
	return findInfo(RACES, letter);
}

const TownsProfessionInfo *TownsItems::getProfession(char letter) {
	return findInfo(PROFESSIONS, letter);
}

int TownsItems::getMaxMagic(char profession, int intelligence, int wisdom) {
	switch (profession) {
	case TPROFESSION_WIZARD:
		return intelligence;
	case TPROFESSION_CLERIC:
		return wisdom;
	case TPROFESSION_LARK:
	case TPROFESSION_ALCHEMIST:
		return intelligence / 2;
	case TPROFESSION_PALADIN:
	case TPROFESSION_ILLUSIONIST:
		return wisdom / 2;
	case TPROFESSION_DRUID:
		return MAX(intelligence, wisdom) / 2;
	case TPROFESSION_RANGER:
		return MIN(intelligence, wisdom) / 2;
	default:
		return 0;
	}
}

} // namespace Data
} // namespace Ultima3
} // namespace Ultima
