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
#include "wizardry/game/werdna.h"

namespace Wizardry {

namespace {

enum {
	kStartLevel = 11,
	kStartX = 10,
	kStartY = 9,
	kLastMageSpell = 21,

	// Words of the character record that SHOPS 6 sets
	kWordInMaze = 16,
	kWordRace = 17,
	kWordClass = 18,
	kWordAge = 19,
	kWordStatus = 20,
	kWordAlignment = 21,
	kWordAttributes = 22,    // two words of three five-bit numbers
	kWordSavingThrows = 24,  // the same
	kWordExperience = 62,    // three words of four decimal digits
	kWordLevel = 66,
	kWordHp = 67,
	kWordHpMax = 68,
	kWordSpellsKnown = 69,   // one bit per spell
	kWordHitBonus = 87,
	kWordArmorClass = 88,
	kWordSwingCount = 91,
	kWordDamage = 92,        // dice, sides, bonus
	kWordLostPosition = 101, // 100 * x + y
	kWordLostLevel = 102
};

void putWord(byte *record, uint word, int value) {
	WRITE_LE_UINT16(record + word * 2, (uint16)value);
}

void putName(byte *dst, const char *name) {
	const uint length = strlen(name);
	dst[0] = length;
	memcpy(dst + 1, name, length);
}

} // End of anonymous namespace

Character Werdna::create() {
	byte record[Character::kRecordSize] = {};

	putName(record, "WERDNA");
	putWord(record, kWordInMaze, 0);
	putWord(record, kWordRace, 1);
	putWord(record, kWordClass, kClassMage);
	putWord(record, kWordAge, 5200);
	putWord(record, kWordStatus, kStatusOk);
	putWord(record, kWordAlignment, kAlignEvil);
	// All six attributes 8, all five saving throws 16
	putWord(record, kWordAttributes, 8 | 8 << 5 | 8 << 10);
	putWord(record, kWordAttributes + 1, 8 | 8 << 5 | 8 << 10);
	putWord(record, kWordSavingThrows, 16 | 16 << 5 | 16 << 10);
	putWord(record, kWordSavingThrows + 1, 16 | 16 << 5);
	// 1,000,000 experience at level 0
	putWord(record, kWordExperience + 1, 100);
	putWord(record, kWordLevel, 0);
	putWord(record, kWordHp, 1);
	putWord(record, kWordHpMax, 1);
	// He knows every mage spell, with no slots to cast them
	for (uint spell = 1; spell <= kLastMageSpell; ++spell)
		record[kWordSpellsKnown * 2 + spell / 8] |= 1 << (spell % 8);
	putWord(record, kWordHitBonus, 1);
	putWord(record, kWordArmorClass, 10);
	putWord(record, kWordSwingCount, 1);
	putWord(record, kWordDamage, 1);
	putWord(record, kWordDamage + 1, 4);
	putWord(record, kWordLostPosition, kStartX * 100 + kStartY);
	putWord(record, kWordLostLevel, kStartLevel);

	Character c;
	c.load(record);
	return c;
}

MazeState Werdna::startPosition() {
	MazeState state;
	state.level = kStartLevel;
	state.x = kStartX;
	state.y = kStartY;
	state.facing = kWest;
	return state;
}

} // End of namespace Wizardry
