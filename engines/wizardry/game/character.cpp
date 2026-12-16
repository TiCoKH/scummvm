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
#include "common/util.h"
#include "wizardry/game/character.h"
#include "wizardry/game/random.h"

namespace Wizardry {

int Dice3::roll() const {
	int result = bonus;
	for (int i = 0; i < count; ++i) {
		if (sides > 0)
			result += Wizardry::roll(sides) + 1;
	}
	return result;
}

// Offsets in the record
enum {
	kOfsName = 0,          // length byte and 15 characters
	kOfsPassword = 16,     // the same
	kOfsInMaze = 32,
	kOfsRace = 34,
	kOfsClass = 36,
	kOfsAge = 38,
	kOfsStatus = 40,
	kOfsAlignment = 42,
	kOfsAttributes = 44,   // two words with three attributes of five bits each
	kOfsSavingThrows = 48, // two words with five numbers of five bits
	kOfsGold = 52,         // three words of four decimal digits, lowest first
	kOfsItemCount = 58,
	kOfsItems = 60,        // eight times four words: equipped, cursed, identified, item
	kOfsExperience = 124,  // the same
	kOfsMaxLevel = 130,
	kOfsSpellsKnown = 138, // one bit per spell
	kOfsMageSlots = 146,   // seven words
	kOfsPriestSlots = 160, // seven words
	kOfsLevel = 132,
	kOfsHp = 134,
	kOfsHpMax = 136,
	kOfsHitBonus = 174,
	kOfsArmorClass = 176,
	kOfsHealPoints = 178,
	kOfsCriticalHits = 180,
	kOfsSwingCount = 182,
	kOfsDamage = 184,      // three words: dice, sides, bonus
	kOfsProtectVs = 190,
	kOfsResist = 194,
	kOfsDoubleDamageVs = 198,
	kOfsPoison = 200,
	kOfsLostPosition = 202,
	kOfsLostLevel = 204,
	kOfsHonors = 206
};

// Wizardry V's offsets, from CAMP's inspect screen
enum {
	kOfs5Race = 32,
	kOfs5Class = 34,
	kOfs5Alignment = 36,
	kOfs5InMaze = 38,
	kOfs5Status = 40,
	kOfs5Age = 42,
	kOfs5Attributes = 44,
	kOfs5SavingThrows = 48,
	kOfs5Gold = 52,
	kOfs5ItemCount = 58,
	kOfs5Items = 60,         // eight times two words: item, flags
	kOfs5Experience = 92,
	kOfs5MaxLevel = 98,
	kOfs5Level = 100,
	kOfs5Hp = 102,
	kOfs5HpMax = 104,
	kOfs5SpellsKnown = 106,  // a bit for each spell, from bit 1
	kOfs5MageSlots = 114,    // bytes, then the priest's at 122
	kOfs5HitBonus = 130,
	kOfs5ArmorClass = 132,
	kOfs5ResistChance = 134, // two bytes
	kOfs5HealPoints = 136,
	kOfs5Poison = 138,
	kOfs5CriticalHits = 140,
	kOfs5SwingCount = 142,
	kOfs5Damage = 144,
	kOfs5WeaponRange = 150,
	kOfs5ProtectVs = 152,
	kOfs5ProtectVs2 = 154,
	kOfs5Resist = 156,
	kOfs5Resist2 = 158,
	kOfs5DoubleDamageVs = 160,
	kOfs5Marks = 162,
	kOfs5Deaths = 168,
	kOfs5LostPlace = 170,   // a place: y, x, block, level in bits 10-13
	kOfs5Honors = 172,
	kOfs5SwimSkill = 192,
	kOfs5BodyArmor = 204,
	kOfs5MazeState = 206    // UTILITIE 14: twelve words
};

// Bits of the second word of a Wizardry V item
enum {
	kItem5Equipped = 1,
	kItem5Identified = 2,
	kItem5Cursed = 4,
	kItem5Armor = 8
};

const char *const kHonorMarks = ">!$#&*<?BCPKODG@";

static Common::String readPascalString(const byte *src) {
	return Common::String((const char *)src + 1, MIN<uint>(src[0], 15));
}

static void writePascalString(byte *dst, const Common::String &str) {
	const uint length = MIN<uint>(str.size(), 15);
	dst[0] = length;
	for (uint i = 0; i < 15; ++i)
		dst[1 + i] = (i < length) ? str[i] : 0;
}

static int64 readLong(const byte *src) {
	return READ_LE_UINT16(src) + READ_LE_UINT16(src + 2) * (int64)10000 +
		READ_LE_UINT16(src + 4) * (int64)100000000;
}

static void writeLong(byte *dst, int64 value) {
	// The original stops at twelve digits
	value = CLIP<int64>(value, 0, 999999999999LL);
	WRITE_LE_UINT16(dst, value % 10000);
	WRITE_LE_UINT16(dst + 2, value / 10000 % 10000);
	WRITE_LE_UINT16(dst + 4, value / 100000000);
}

bool Character::knowsSpell(uint spell) const {
	return (record[kOfsSpellsKnown + spell / 8] >> (spell % 8)) & 1;
}

void Character::learnSpell(uint spell) {
	record[kOfsSpellsKnown + spell / 8] |= 1 << (spell % 8);
}

bool Character::addItem(int16 id, bool identified) {
	if (itemCount >= kMaxItems)
		return false;

	const ItemSlot slot = { false, false, identified, id };
	items[itemCount++] = slot;
	return true;
}

bool Character::carries(int16 id) const {
	for (int i = 0; i < itemCount; ++i) {
		if (items[i].id == id)
			return true;
	}
	return false;
}

void Character::removeItem(uint index) {
	if ((int)index >= itemCount)
		return;

	for (int i = index; i + 1 < itemCount; ++i)
		items[i] = items[i + 1];
	--itemCount;
}

void Character::forgetSpell(uint spell) {
	record[kOfsSpellsKnown + spell / 8] &= ~(1 << (spell % 8));
}

bool Character::knowsSpellWizardry5(uint spell) const {
	return (recordWizardry5[kOfs5SpellsKnown + spell / 8] >> (spell % 8)) & 1;
}

void Character::learnSpellWizardry5(uint spell) {
	recordWizardry5[kOfs5SpellsKnown + spell / 8] |= 1 << (spell % 8);
}

void Character::forgetSpellWizardry5(uint spell) {
	recordWizardry5[kOfs5SpellsKnown + spell / 8] &= ~(1 << (spell % 8));
}

uint16 Character::elementResistWizardry5() const {
	return READ_LE_UINT16(recordWizardry5 + kOfs5Resist2);
}

uint16 Character::protectVs2Wizardry5() const {
	return READ_LE_UINT16(recordWizardry5 + kOfs5ProtectVs2);
}

void Character::clearExtraProtectionWizardry5() {
	WRITE_LE_UINT16(recordWizardry5 + kOfs5ProtectVs2, READ_LE_UINT16(recordWizardry5 + kOfs5ProtectVs2) & ~0x3fff);
	WRITE_LE_UINT16(recordWizardry5 + kOfs5Resist2, READ_LE_UINT16(recordWizardry5 + kOfs5Resist2) & ~0x7f);
}

uint16 Character::mazeStateWizardry5(uint word) const {
	return word < kMazeStateWords ? READ_LE_UINT16(recordWizardry5 + kOfs5MazeState + word * 2) : 0;
}

void Character::setMazeStateWizardry5(uint word, uint16 value) {
	if (word < kMazeStateWords)
		WRITE_LE_UINT16(recordWizardry5 + kOfs5MazeState + word * 2, value);
}

void Character::load(const byte *src, int16 itemBase) {
	memcpy(record, src, kRecordSize);

	name = readPascalString(src + kOfsName);
	password = readPascalString(src + kOfsPassword);
	inMaze = (READ_LE_UINT16(src + kOfsInMaze) & 1) != 0;
	race = READ_LE_INT16(src + kOfsRace);
	classType = READ_LE_INT16(src + kOfsClass);
	age = READ_LE_INT16(src + kOfsAge);
	status = READ_LE_INT16(src + kOfsStatus);
	alignment = READ_LE_INT16(src + kOfsAlignment);
	gold = readLong(src + kOfsGold);
	experience = readLong(src + kOfsExperience);
	maxLevel = READ_LE_INT16(src + kOfsMaxLevel);
	for (uint i = 0; i < kAttributeCount; ++i)
		attributes[i] = (READ_LE_UINT16(src + kOfsAttributes + (i / 3) * 2) >> ((i % 3) * 5)) & 0x1f;
	for (uint i = 0; i < 7; ++i) {
		mageSlots[i] = READ_LE_INT16(src + kOfsMageSlots + i * 2);
		priestSlots[i] = READ_LE_INT16(src + kOfsPriestSlots + i * 2);
	}
	level = READ_LE_INT16(src + kOfsLevel);
	hp = READ_LE_INT16(src + kOfsHp);
	hpMax = READ_LE_INT16(src + kOfsHpMax);
	armorClass = READ_LE_INT16(src + kOfsArmorClass);
	for (uint i = 0; i < 5; ++i)
		savingThrows[i] = (READ_LE_UINT16(src + kOfsSavingThrows + (i / 3) * 2) >> ((i % 3) * 5)) & 0x1f;
	hitBonus = READ_LE_INT16(src + kOfsHitBonus);
	healPoints = READ_LE_INT16(src + kOfsHealPoints);
	criticalHits = (READ_LE_UINT16(src + kOfsCriticalHits) & 1) != 0;
	swingCount = READ_LE_INT16(src + kOfsSwingCount);
	damage.count = READ_LE_INT16(src + kOfsDamage);
	damage.sides = READ_LE_INT16(src + kOfsDamage + 2);
	damage.bonus = READ_LE_INT16(src + kOfsDamage + 4);
	protectVs = READ_LE_UINT16(src + kOfsProtectVs);
	resist = READ_LE_UINT16(src + kOfsResist);
	doubleDamageVs = READ_LE_UINT16(src + kOfsDoubleDamageVs);
	poison = READ_LE_INT16(src + kOfsPoison);
	lostPosition = READ_LE_INT16(src + kOfsLostPosition);
	lostLevel = READ_LE_INT16(src + kOfsLostLevel);
	honors = READ_LE_UINT16(src + kOfsHonors);

	itemCount = CLIP<int>(READ_LE_INT16(src + kOfsItemCount), 0, kMaxItems);
	for (uint i = 0; i < kMaxItems; ++i) {
		const byte *p = src + kOfsItems + i * 8;
		items[i].equipped = (READ_LE_UINT16(p) & 1) != 0;
		items[i].cursed = (READ_LE_UINT16(p + 2) & 1) != 0;
		items[i].identified = (READ_LE_UINT16(p + 4) & 1) != 0;
		items[i].id = READ_LE_INT16(p + 6);
		if (itemBase && items[i].id >= itemBase)
			items[i].id -= itemBase;
	}
}

void Character::loadWizardry5(const byte *src) {
	*this = Character();
	memcpy(recordWizardry5, src, kRecordSizeWizardry5);
	name = readPascalString(src + kOfsName);
	password = readPascalString(src + kOfsPassword);
	race = READ_LE_INT16(src + kOfs5Race);
	classType = READ_LE_INT16(src + kOfs5Class);
	alignment = READ_LE_INT16(src + kOfs5Alignment);
	inMaze = (READ_LE_UINT16(src + kOfs5InMaze) & 1) != 0;
	status = READ_LE_INT16(src + kOfs5Status);
	age = READ_LE_INT16(src + kOfs5Age);
	for (uint i = 0; i < kAttributeCount; ++i)
		attributes[i] = (READ_LE_UINT16(src + kOfs5Attributes + (i / 3) * 2) >> ((i % 3) * 5)) & 0x1f;
	for (uint i = 0; i < 5; ++i)
		savingThrows[i] = (READ_LE_UINT16(src + kOfs5SavingThrows + (i / 3) * 2) >> ((i % 3) * 5)) & 0x1f;
	gold = readLong(src + kOfs5Gold);
	experience = readLong(src + kOfs5Experience);
	maxLevel = READ_LE_INT16(src + kOfs5MaxLevel);
	level = READ_LE_INT16(src + kOfs5Level);
	hp = READ_LE_INT16(src + kOfs5Hp);
	hpMax = READ_LE_INT16(src + kOfs5HpMax);
	for (uint i = 0; i < 7; ++i) {
		mageSlots[i] = src[kOfs5MageSlots + i];
		priestSlots[i] = src[kOfs5MageSlots + 8 + i];
	}
	hitBonus = READ_LE_INT16(src + kOfs5HitBonus);
	armorClass = READ_LE_INT16(src + kOfs5ArmorClass);
	healPoints = READ_LE_INT16(src + kOfs5HealPoints);
	poison = READ_LE_INT16(src + kOfs5Poison);
	criticalHits = (READ_LE_UINT16(src + kOfs5CriticalHits) & 1) != 0;
	swingCount = READ_LE_INT16(src + kOfs5SwingCount);
	damage.count = READ_LE_INT16(src + kOfs5Damage);
	damage.sides = READ_LE_INT16(src + kOfs5Damage + 2);
	damage.bonus = READ_LE_INT16(src + kOfs5Damage + 4);
	protectVs = READ_LE_UINT16(src + kOfs5ProtectVs);
	resist = READ_LE_UINT16(src + kOfs5Resist);
	doubleDamageVs = READ_LE_UINT16(src + kOfs5DoubleDamageVs);
	marks = readLong(src + kOfs5Marks);
	deaths = READ_LE_INT16(src + kOfs5Deaths);
	honors = READ_LE_UINT16(src + kOfs5Honors);
	swimSkill = READ_LE_INT16(src + kOfs5SwimSkill);
	resistChance[0] = src[kOfs5ResistChance];
	resistChance[1] = src[kOfs5ResistChance + 1];
	weaponRange = READ_LE_INT16(src + kOfs5WeaponRange);
	bodyArmor = READ_LE_INT16(src + kOfs5BodyArmor);
	lostPosition = READ_LE_UINT16(src + kOfs5LostPlace) & 0x3ff;
	lostLevel = (READ_LE_UINT16(src + kOfs5LostPlace) >> 10) & 0xf;

	itemCount = CLIP<int>(READ_LE_INT16(src + kOfs5ItemCount), 0, kMaxItems);
	for (uint i = 0; i < kMaxItems; ++i) {
		const byte *p = src + kOfs5Items + i * 4;
		const uint flags = READ_LE_UINT16(p + 2);
		items[i].id = READ_LE_INT16(p);
		items[i].equipped = (flags & kItem5Equipped) != 0;
		items[i].identified = (flags & kItem5Identified) != 0;
		items[i].cursed = (flags & kItem5Cursed) != 0;
		items[i].armor = (flags & kItem5Armor) != 0;
	}
}

void Character::save(byte *dst) {
	writePascalString(record + kOfsName, name);
	writePascalString(record + kOfsPassword, password);
	WRITE_LE_UINT16(record + kOfsInMaze, inMaze ? 1 : 0);
	WRITE_LE_INT16(record + kOfsRace, race);
	WRITE_LE_INT16(record + kOfsClass, classType);
	WRITE_LE_INT16(record + kOfsAge, age);
	WRITE_LE_INT16(record + kOfsStatus, status);
	WRITE_LE_INT16(record + kOfsAlignment, alignment);

	writeLong(record + kOfsGold, gold);
	writeLong(record + kOfsExperience, experience);
	WRITE_LE_INT16(record + kOfsMaxLevel, maxLevel);
	for (uint w = 0; w < 2; ++w) {
		// Bit 15 of these words is not an attribute; keep it
		uint word = READ_LE_UINT16(record + kOfsAttributes + w * 2) & 0x8000;
		for (uint i = 0; i < 3; ++i)
			word |= (attributes[w * 3 + i] & 0x1f) << (i * 5);
		WRITE_LE_UINT16(record + kOfsAttributes + w * 2, word);
	}
	for (uint i = 0; i < 7; ++i) {
		WRITE_LE_INT16(record + kOfsMageSlots + i * 2, mageSlots[i]);
		WRITE_LE_INT16(record + kOfsPriestSlots + i * 2, priestSlots[i]);
	}

	WRITE_LE_INT16(record + kOfsLevel, level);
	WRITE_LE_INT16(record + kOfsHp, hp);
	WRITE_LE_INT16(record + kOfsHpMax, hpMax);
	WRITE_LE_INT16(record + kOfsArmorClass, armorClass);
	for (uint w = 0; w < 2; ++w) {
		// The bits above the numbers are kept as they were
		uint word = READ_LE_UINT16(record + kOfsSavingThrows + w * 2) & (w ? 0xfc00 : 0x8000);
		for (uint i = 0; i < (w ? 2u : 3u); ++i)
			word |= (savingThrows[w * 3 + i] & 0x1f) << (i * 5);
		WRITE_LE_UINT16(record + kOfsSavingThrows + w * 2, word);
	}
	WRITE_LE_INT16(record + kOfsHitBonus, hitBonus);
	WRITE_LE_INT16(record + kOfsHealPoints, healPoints);
	WRITE_LE_UINT16(record + kOfsCriticalHits, criticalHits ? 1 : 0);
	WRITE_LE_INT16(record + kOfsSwingCount, swingCount);
	WRITE_LE_INT16(record + kOfsDamage, damage.count);
	WRITE_LE_INT16(record + kOfsDamage + 2, damage.sides);
	WRITE_LE_INT16(record + kOfsDamage + 4, damage.bonus);
	WRITE_LE_UINT16(record + kOfsProtectVs, protectVs);
	WRITE_LE_UINT16(record + kOfsResist, resist);
	WRITE_LE_UINT16(record + kOfsDoubleDamageVs, doubleDamageVs);
	WRITE_LE_INT16(record + kOfsPoison, poison);
	WRITE_LE_INT16(record + kOfsLostPosition, lostPosition);
	WRITE_LE_INT16(record + kOfsLostLevel, lostLevel);
	WRITE_LE_UINT16(record + kOfsHonors, honors);

	// Places past the last item keep whatever the record had
	WRITE_LE_INT16(record + kOfsItemCount, itemCount);
	for (int i = 0; i < itemCount; ++i) {
		byte *p = record + kOfsItems + i * 8;
		WRITE_LE_UINT16(p, items[i].equipped ? 1 : 0);
		WRITE_LE_UINT16(p + 2, items[i].cursed ? 1 : 0);
		WRITE_LE_UINT16(p + 4, items[i].identified ? 1 : 0);
		WRITE_LE_INT16(p + 6, items[i].id);
	}

	memcpy(dst, record, kRecordSize);
}

void Character::saveWizardry5(byte *dst) {
	byte *r = recordWizardry5;
	writePascalString(r + kOfsName, name);
	writePascalString(r + kOfsPassword, password);
	WRITE_LE_INT16(r + kOfs5Race, race);
	WRITE_LE_INT16(r + kOfs5Class, classType);
	WRITE_LE_INT16(r + kOfs5Alignment, alignment);
	WRITE_LE_UINT16(r + kOfs5InMaze, inMaze ? 1 : 0);
	WRITE_LE_INT16(r + kOfs5Status, status);
	WRITE_LE_INT16(r + kOfs5Age, age);
	for (uint w = 0; w < 2; ++w) {
		// Bit 15 is not an attribute; keep it
		uint word = READ_LE_UINT16(r + kOfs5Attributes + w * 2) & 0x8000;
		for (uint i = 0; i < 3; ++i)
			word |= (attributes[w * 3 + i] & 0x1f) << (i * 5);
		WRITE_LE_UINT16(r + kOfs5Attributes + w * 2, word);
	}
	writeLong(r + kOfs5Gold, gold);
	writeLong(r + kOfs5Experience, experience);
	WRITE_LE_INT16(r + kOfs5MaxLevel, maxLevel);
	WRITE_LE_INT16(r + kOfs5Level, level);
	WRITE_LE_INT16(r + kOfs5Hp, hp);
	WRITE_LE_INT16(r + kOfs5HpMax, hpMax);
	for (uint i = 0; i < 7; ++i) {
		r[kOfs5MageSlots + i] = (byte)mageSlots[i];
		r[kOfs5MageSlots + 8 + i] = (byte)priestSlots[i];
	}
	for (uint w = 0; w < 2; ++w) {
		uint word = READ_LE_UINT16(r + kOfs5SavingThrows + w * 2) & (w ? 0xfc00 : 0x8000);
		for (uint i = 0; i < 3 && w * 3 + i < 5; ++i)
			word |= (savingThrows[w * 3 + i] & 0x1f) << (i * 5);
		WRITE_LE_UINT16(r + kOfs5SavingThrows + w * 2, word);
	}
	WRITE_LE_INT16(r + kOfs5HitBonus, hitBonus);
	WRITE_LE_INT16(r + kOfs5ArmorClass, armorClass);
	r[kOfs5ResistChance] = resistChance[0];
	r[kOfs5ResistChance + 1] = resistChance[1];
	WRITE_LE_INT16(r + kOfs5HealPoints, healPoints);
	WRITE_LE_INT16(r + kOfs5Poison, poison);
	WRITE_LE_UINT16(r + kOfs5CriticalHits, (READ_LE_UINT16(r + kOfs5CriticalHits) & ~1) | (criticalHits ? 1 : 0));
	WRITE_LE_INT16(r + kOfs5SwingCount, swingCount);
	WRITE_LE_INT16(r + kOfs5Damage, damage.count);
	WRITE_LE_INT16(r + kOfs5Damage + 2, damage.sides);
	WRITE_LE_INT16(r + kOfs5Damage + 4, damage.bonus);
	WRITE_LE_INT16(r + kOfs5WeaponRange, weaponRange);
	WRITE_LE_UINT16(r + kOfs5ProtectVs, protectVs);
	WRITE_LE_UINT16(r + kOfs5Resist, resist);
	WRITE_LE_UINT16(r + kOfs5DoubleDamageVs, doubleDamageVs);
	WRITE_LE_INT16(r + kOfs5BodyArmor, bodyArmor);
	writeLong(r + kOfs5Marks, marks);
	WRITE_LE_INT16(r + kOfs5Deaths, deaths);
	WRITE_LE_UINT16(r + kOfs5Honors, honors);
	WRITE_LE_INT16(r + kOfs5SwimSkill, swimSkill);
	WRITE_LE_UINT16(r + kOfs5LostPlace, (READ_LE_UINT16(r + kOfs5LostPlace) & 0xc000) |
		((lostLevel & 0xf) << 10) | (lostPosition & 0x3ff));

	WRITE_LE_INT16(r + kOfs5ItemCount, itemCount);
	for (uint i = 0; i < kMaxItems; ++i) {
		byte *p = r + kOfs5Items + i * 4;
		// The bits above the four known ones are kept
		uint flags = READ_LE_UINT16(p + 2) & ~(kItem5Equipped | kItem5Identified | kItem5Cursed | kItem5Armor);
		if (items[i].equipped)
			flags |= kItem5Equipped;
		if (items[i].identified)
			flags |= kItem5Identified;
		if (items[i].cursed)
			flags |= kItem5Cursed;
		if (items[i].armor)
			flags |= kItem5Armor;
		WRITE_LE_INT16(p, items[i].id);
		WRITE_LE_UINT16(p + 2, flags);
	}
	memcpy(dst, r, kRecordSizeWizardry5);
}

} // End of namespace Wizardry
