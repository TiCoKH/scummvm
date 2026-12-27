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

#ifndef WIZARDRY_GAME_CHARACTER_H
#define WIZARDRY_GAME_CHARACTER_H

#include "common/scummsys.h"
#include "common/str.h"

namespace Wizardry {

/** The most gold or experience a character can have */
const int64 kMaxAmount = 999999999999LL;

enum CharacterClass {
	kClassFighter, kClassMage, kClassPriest, kClassThief,
	kClassBishop, kClassSamurai, kClassLord, kClassNinja
};

enum CharacterStatus {
	kStatusOk, kStatusAfraid, kStatusAsleep, kStatusParalysed,
	kStatusStoned, kStatusDead, kStatusAshes, kStatusLost
};

enum Attribute {
	kStrength, kIQ, kPiety, kVitality, kAgility, kLuck, kAttributeCount
};

enum Alignment {
	kAlignGood = 1,
	kAlignNeutral = 2,
	kAlignEvil = 3
};

/**
 * Bits of the marks of honour; the sheet shows each as the letter at its
 * place in kHonorMarks
 */
enum Honor {
	kHonorChevron = 0,   ///< Wizardry I: the amulet brought back
	kHonorStar = 5,      ///< Wizardry III: the Star of Llylgamyn
	kHonorKnight = 11,   ///< Wizardry II: made a knight of the city
	kHonorLegacy = 13,   ///< Wizardry III: went through the Rite of Passage
	kHonorGnilda = 14,   ///< Wizardry II: the staff brought back
	kHonorGuardian = 15  ///< Wizardry V: the Sorn slain, a Guardian of the Triaxial Gate
};

extern const char *const kHonorMarks;

/**
 * Dice: so many of so many sides, and something added
 */
struct Dice3 {
	int16 count, sides, bonus;

	/** Rolls them; dice with no sides add nothing */
	int roll() const;
};

/**
 * One place in a character's pack
 */
struct ItemSlot {
	bool equipped;
	bool cursed;
	bool identified;
	int16 id;   ///< number of the item record
	bool armor; ///< Wizardry V: the body armour worn
};

/**
 * A character, as kept in record type 5 of the scenario file of IBM-PC
 * Wizardry I (208 bytes). A free place in the roster is a record with the
 * status "lost".
 *
 * Only the fields the town needs so far are taken out. The whole record is
 * kept, and the fields are written back into it, so nothing is lost.
 */
struct Character {
	enum {
		kRecordSize = 208,
		kRecordSizeWizardry5 = 246,
		kMaxItems = 8,
		kMazeStateWords = 12
	};

	Common::String name;
	Common::String password;
	bool inMaze = false;       ///< in the party, or left in the maze
	int16 race = 0;
	int16 classType = 0;       ///< CharacterClass
	int16 age = 0;             ///< in weeks
	int16 status = kStatusLost;
	int16 alignment = kAlignNeutral;
	int64 gold = 0;
	int16 attributes[6] = {};  ///< strength, IQ, piety, vitality, agility, luck
	int64 experience = 0;
	int16 maxLevel = 0;        ///< highest level reached
	int16 level = 0;
	int16 mageSlots[7] = {};   ///< spells that can be cast, by spell level
	int16 priestSlots[7] = {};
	int16 hp = 0, hpMax = 0;
	int16 armorClass = 0;

	// Battle figures. They follow from level, class, race and what is
	// equipped, and are worked out again by Equip::recalc().
	int16 savingThrows[5] = {};   ///< lower is better: a roll of 0 to 19 above it saves
	int16 hitBonus = 0;
	int16 healPoints = 0;         ///< hit points regained every round
	bool criticalHits = false;
	int16 swingCount = 0;         ///< attacks in a round
	Dice3 damage = { 0, 0, 0 };
	uint16 protectVs = 0;         ///< a bit for each kind of monster
	uint16 resist = 0;
	uint16 doubleDamageVs = 0;
	int16 poison = 0;
	int16 lostPosition = 0;    ///< where in the maze the body lies; 0 in town
	int16 lostLevel = 0;       ///< maze level where the body lies; 0 in town
	uint16 honors = 0;         ///< marks of honour, a bit each (Honor)
	int64 marks = 0;           ///< Wizardry V: monsters killed
	int16 deaths = 0;          ///< Wizardry V: RIP, times died
	int16 swimSkill = 0;       ///< Wizardry V: added to agility for the SWIM level
	uint8 resistChance[2] = { 0, 0 };   ///< Wizardry V: from the items worn
	int16 weaponRange = 0;     ///< Wizardry V: 0 close, 1 short, 2 medium, 3 long
	int16 bodyArmor = 0;       ///< Wizardry V: the armour class the body armour gives
	int16 itemCount = 0;
	ItemSlot items[kMaxItems] = {};

	byte record[kRecordSize] = {};
	byte recordWizardry5[kRecordSizeWizardry5] = {};   ///< Wizardry V: the record as read, with what is not modelled

	/**
	 * @param itemBase  What the record adds to the id of each item carried:
	 *                  1000 in the scenario file of Wizardry III
	 */
	void load(const byte *src, int16 itemBase = 0);
	/** A record of Wizardry V's PLAYER.DATA; record stays empty */
	void loadWizardry5(const byte *src);
	void save(byte *dst);
	/** Writes a Wizardry V record: the fields modelled over the one read */
	void saveWizardry5(byte *dst);

	bool isFree() const { return status == kStatusLost; }

	bool addItem(int16 id, bool identified);
	bool carries(int16 id) const;
	void removeItem(uint index);

	/**
	 * Spells are numbered 1 to 21 (mage) and 22 to 50 (priest)
	 */
	bool knowsSpell(uint spell) const;
	void learnSpell(uint spell);
	void forgetSpell(uint spell);
	/** Wizardry V's spells, in recordWizardry5: 1 to 31 mage, 32 to 63 priest */
	bool knowsSpellWizardry5(uint spell) const;
	void learnSpellWizardry5(uint spell);
	void forgetSpellWizardry5(uint spell);
	/** Wizardry V: word 79, the elements resisted, by bit (CASTASPE 15) */
	uint16 elementResistWizardry5() const;
	/** Wizardry V: word 77; bit 3 keeps thieves off (SWINGASW 19) */
	uint16 protectVs2Wizardry5() const;
	/** Wizardry V: clears words 77 and 79, which equipping starts with */
	void clearExtraProtectionWizardry5();
	/**
	 * Wizardry V: words 103 to 114, the maze as it was when the party
	 * quit (UTILITIE 14): the level's flags, then globals 44, 46, 47, 43,
	 * 42, 41 and 40 in one word, and 36
	 */
	uint16 mazeStateWizardry5(uint word) const;
	void setMazeStateWizardry5(uint word, uint16 value);
};

} // End of namespace Wizardry

#endif
