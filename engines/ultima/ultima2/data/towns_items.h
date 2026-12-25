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

#ifndef ULTIMA_ULTIMA2_DATA_TOWNS_ITEMS_H
#define ULTIMA_ULTIMA2_DATA_TOWNS_ITEMS_H

#include "common/scummsys.h"

namespace Ultima {
namespace Ultima2 {
namespace Data {

constexpr int TOWNS_WEAPON_COUNT = 10;
constexpr int TOWNS_ARMOUR_COUNT = 7;
constexpr int TOWNS_ITEM_COUNT = 16;
constexpr int TOWNS_SPELL_COUNT = 10;

/** In the character's order. The letters in the game's menus are 'A' plus this. */
enum TownsWeapon {
	TWEAPON_HANDS = 0,
	TWEAPON_DAGGER = 1,
	TWEAPON_MACE = 2,
	TWEAPON_AXE = 3,
	TWEAPON_BOW = 4,
	TWEAPON_SWORD = 5,
	TWEAPON_GREAT_SWORD = 6,
	TWEAPON_LIGHT_SWORD = 7,
	TWEAPON_PHASER = 8,
	TWEAPON_QUICK_SWORD = 9
};

enum TownsArmour {
	TARMOUR_SKIN = 0,
	TARMOUR_CLOTH = 1,
	TARMOUR_LEATHER = 2,
	TARMOUR_CHAIN = 3,
	TARMOUR_PLATE = 4,
	TARMOUR_REFLECT = 5,
	TARMOUR_POWER = 6
};

enum TownsItem {
	TITEM_RING = 0,
	TITEM_WAND = 1,
	TITEM_STAFF = 2,
	TITEM_BOOTS = 3,
	TITEM_CLOAK = 4,
	TITEM_HELM = 5,
	TITEM_GEM = 6,
	TITEM_ANKH = 7,
	TITEM_RED_GEM = 8,
	TITEM_SKULL_KEY = 9,
	TITEM_GREEN_GEM = 10,
	TITEM_BRASS_BUTTON = 11,
	TITEM_BLUE_TASSLE = 12,
	TITEM_STRANGE_COIN = 13,
	TITEM_GREEN_IDOL = 14,
	TITEM_TRI_LITHIUM = 15
};

enum TownsSpell {
	TSPELL_NONE = 0,
	TSPELL_LIGHT = 1,
	TSPELL_DOWN_LADDER = 2,
	TSPELL_UP_LADDER = 3,
	TSPELL_PASS_WALL = 4,
	TSPELL_SURFACE = 5,
	TSPELL_PRAYER = 6,
	TSPELL_MAGIC_MISSILE = 7,
	TSPELL_BLINK = 8,
	TSPELL_KILL = 9
};

/** Letters as in the character's record */
enum TownsRace {
	TRACE_BOBBIT = 'B',
	TRACE_DWARF = 'D',
	TRACE_ELF = 'E',
	TRACE_HUMAN = 'H'
};

enum TownsClass {
	TCLASS_CLERIC = 'C',
	TCLASS_FIGHTER = 'F',
	TCLASS_THIEF = 'T',
	TCLASS_WIZARD = 'W'
};

enum TownsSex {
	TSEX_FEMALE = 'F',
	TSEX_MALE = 'M',
	TSEX_OTHER = 'O'
};

/** What a new character gets for the race, sex and class */
struct TownsBonus {
	char _letter;
	int8 _strength;
	int8 _agility;
	int8 _stamina;
	int8 _charisma;
	int8 _wisdom;
	int8 _intelligence;
	const char *_nameKey;
};

/** Weapons, armour, items and spells of the FM Towns version */
class TownsItems {
public:
	static const int kFoodArticle = 3;
	static const int kHorseArticle = 4;
	static const int kSpellsPerSale = 5;
	static const int kDrinkPrice = 5;

	/** String keys of the names */
	static const char *getWeaponKey(int weapon);
	static const char *getArmourKey(int armour);
	static const char *getItemKey(int item);
	static const char *getSpellKey(int spell);

	/** Cells that a weapon reaches in a dungeon */
	static int getRange(int weapon);
	/** Effect of TownsSound that belongs to a weapon */
	static int getSoundEffect(int weapon);
	/** Agility needed for a weapon, or strength for an armour */
	static int getRequirement(int number) { return number * 8; }

	/**
	 * Price in a shop, from the number of the article (from 1) and the
	 * character's intelligence and charisma together
	 */
	static int getPrice(int article, int intelligenceAndCharisma);

	/** These return nullptr for an unknown letter */
	static const TownsBonus *getRace(char letter);
	static const TownsBonus *getSex(char letter);
	static const TownsBonus *getClass(char letter);
};

} // namespace Data
} // namespace Ultima2
} // namespace Ultima

#endif
