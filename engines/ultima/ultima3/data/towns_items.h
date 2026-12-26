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

#ifndef ULTIMA_ULTIMA3_DATA_TOWNS_ITEMS_H
#define ULTIMA_ULTIMA3_DATA_TOWNS_ITEMS_H

#include "common/scummsys.h"

namespace Ultima {
namespace Ultima3 {
namespace Data {

constexpr int TOWNS_WEAPON_COUNT = 18;
constexpr int TOWNS_ARMOUR_COUNT = 8;
constexpr int TOWNS_SPELL_COUNT = 16;

/** The character's record and the menus have the letter, 'A' plus this */
enum TownsWeapon {
	TWEAPON_HAND = 0,
	TWEAPON_DAGGER = 1,
	TWEAPON_MACE = 2,
	TWEAPON_SLING = 3,
	TWEAPON_AXE = 4,
	TWEAPON_BOW = 5,
	TWEAPON_SWORD = 6,
	TWEAPON_TWO_HANDED_SWORD = 7,
	TWEAPON_AXE_2 = 8,
	TWEAPON_BOW_2 = 9,
	TWEAPON_SWORD_2 = 10,
	TWEAPON_GLOVES = 11,
	TWEAPON_AXE_4 = 12,
	TWEAPON_BOW_4 = 13,
	TWEAPON_SWORD_4 = 14,
	TWEAPON_EXOTIC = 15,
	TWEAPON_HAMA = 16,
	TWEAPON_NINJYA = 17
};

enum TownsArmour {
	TARMOUR_SKIN = 0,
	TARMOUR_CLOTH = 1,
	TARMOUR_LEATHER = 2,
	TARMOUR_CHAIN = 3,
	TARMOUR_PLATE = 4,
	TARMOUR_CHAIN_2 = 5,
	TARMOUR_PLATE_2 = 6,
	TARMOUR_EXOTIC = 7
};

/** Letters as in the character's record */
enum TownsSex {
	TSEX_MALE = 'M',
	TSEX_FEMALE = 'F',
	TSEX_OTHER = 'O'
};

enum TownsRace {
	TRACE_HUMAN = 'H',
	TRACE_ELF = 'E',
	TRACE_DWARF = 'D',
	TRACE_BOBBIT = 'B',
	TRACE_FUZZY = 'F'
};

enum TownsProfession {
	TPROFESSION_FIGHTER = 'F',
	TPROFESSION_CLERIC = 'C',
	TPROFESSION_WIZARD = 'W',
	TPROFESSION_THIEF = 'T',
	TPROFESSION_PALADIN = 'P',
	TPROFESSION_LARK = 'L',
	TPROFESSION_BARBARIAN = 'B',
	TPROFESSION_DRUID = 'D',
	TPROFESSION_ILLUSIONIST = 'I',
	TPROFESSION_ALCHEMIST = 'A',
	TPROFESSION_RANGER = 'R'
};

enum TownsStatus {
	TSTATUS_GOOD = 'G',
	TSTATUS_POISONED = 'P',
	TSTATUS_DEAD = 'D',
	TSTATUS_ASHES = 'A'
};

enum TownsSpellKind {
	TSPELLS_NONE = 0,
	TSPELLS_WIZARD = 1,
	TSPELLS_CLERIC = 2,
	TSPELLS_BOTH = 3	// The player chooses one of them for each spell
};

struct TownsRaceInfo {
	char _letter;
	byte _maxStrength;		// Limits only what the shrines give
	byte _maxDexterity;
	byte _maxIntelligence;
	byte _maxWisdom;
	const char *_nameKey;
};

struct TownsProfessionInfo {
	char _letter;
	byte _weaponCount;		// How many of the weapons it can use, from the first one
	byte _armourCount;
	TownsSpellKind _spells;
	byte _combatTile;		// 2 more for a female character
	const char *_nameKey;
};

/** Weapons, armour, spells and kinds of characters of the FM Towns version */
class TownsItems {
public:
	static const int kMaxOwned = 99;
	static const int kMagicPerSpell = 5;	// Times the number of the spell

	/** String keys of the names */
	static const char *getWeaponKey(int weapon);
	static const char *getArmourKey(int armour);
	static const char *getWizardSpellKey(int spell);
	static const char *getClericSpellKey(int spell);
	/** These return nullptr for an unknown letter */
	static const char *getSexKey(char letter);
	static const char *getStatusKey(char letter);

	/** Prices in the shops, 0 for what they don't trade in */
	static int getWeaponPrice(int weapon);
	static int getArmourPrice(int armour);
	/** What the shops pay */
	static int getWeaponValue(int weapon);
	static int getArmourValue(int armour);

	/** Whether it hits from afar. The dagger is thrown only if nobody is next to it. */
	static bool isMissileWeapon(int weapon);
	/** Effect of TownsSound that belongs to a weapon */
	static int getSoundEffect(int weapon);

	/** These return nullptr for an unknown letter */
	static const TownsRaceInfo *getRace(char letter);
	static const TownsProfessionInfo *getProfession(char letter);

	/** Highest magic points of a character */
	static int getMaxMagic(char profession, int intelligence, int wisdom);
};

} // namespace Data
} // namespace Ultima3
} // namespace Ultima

#endif
