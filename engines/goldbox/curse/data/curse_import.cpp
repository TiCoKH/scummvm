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

#include "goldbox/curse/data/curse_import.h"
#include "goldbox/curse/data/curse_character.h"

namespace Goldbox {
namespace Curse {

using namespace Goldbox::Data;

namespace {

// GDConsts.importClassMap: the Hillsfar class (low four bits) to a class.
const uint8 kImportClassMap[16] = {
	17, 6, 2, 14, 5, 16, 13, 15, 0, 12, 8, 17, 11, 17, 9, 17
};

// A new magic-user from Hillsfar knows these spells.
const uint8 kHillsfarMageSpells[] = { 11, 18, 19, 21 };

// Pool .SPC effects that come along: racial abilities.
const uint8 kPoolRaceEffects[] = { 18, 26, 47, 48, 97, 107, 124 };

const uint16 kStartingPlatinum = 300;

// A Curse item record (TItem, 63 bytes) as CharHlp.MakeItem builds it.
struct ItemRecord {
	uint8 type, name1, name2, name3;
	int8 plus;
	uint16 weight;
	uint8 quantity;
	uint16 value;
	uint8 charges, effect;
};

void appendItem(Common::Array<byte> &out, const ItemRecord &item) {
	byte rec[63] = {};
	// 0-40 name, 41 in use, 42-45 next.
	rec[46] = item.type;
	rec[47] = item.name1;
	rec[48] = item.name2;
	rec[49] = item.name3;
	rec[50] = (byte)item.plus;
	// 51 save bonus, 52 equipped, 53 unidentified mask, 54 cursed.
	rec[55] = item.weight & 0xFF;
	rec[56] = item.weight >> 8;
	rec[57] = item.quantity;
	rec[58] = item.value & 0xFF;
	rec[59] = item.value >> 8;
	rec[60] = item.charges;
	rec[61] = item.effect;
	// 62 special.
	for (uint i = 0; i < sizeof(rec); ++i)
		out.push_back(rec[i]);
}

/** The Hillsfar class flags as level 1 or 0, then automatic training and hit points. */
void trainFromHillsfar(CurseCharacter &pc, const HillsfarRecord &rec) {
	pc.levels.levels[C_CLERIC] = rec.isCleric > 0 ? 1 : 0;
	pc.levels.levels[C_MAGICUSER] = rec.isMage > 0 ? 1 : 0;
	pc.levels.levels[C_FIGHTER] = rec.isFighter > 0 ? 1 : 0;
	pc.levels.levels[C_THIEF] = rec.isThief > 0 ? 1 : 0;
	pc.highestLevel = 1;
	pc.trainImported();
}

void takeHillsfarHitPoints(CurseCharacter &pc, const HillsfarRecord &rec) {
	pc.hitPoints.max = rec.hpMax;
	pc.hitPointsRolled = (uint8)(rec.hpMax - pc.getConHPModifier());
	pc.hitPoints.current = rec.hpCurrent;
}

} // namespace

bool HillsfarRecord::load(Common::SeekableReadStream &stream) {
	if (stream.size() != (int64)kSize)
		return false;
	byte data[kSize];
	stream.seek(0);
	if (stream.read(data, kSize) != kSize)
		return false;

	name.clear();
	for (uint i = 4; i < 20 && data[i]; ++i)
		name += (char)data[i];
	strength = data[0x14];
	strException = data[0x15];
	for (uint i = 0; i < 5; ++i)
		otherAbilities[i] = data[0x16 + i];
	alignment = data[0x1C];
	chimeCharges = data[0x1D];
	age = READ_LE_UINT16(data + 0x1E);
	hpCurrent = data[0x20];
	hpMax = data[0x21];
	wandCharges = data[0x23];
	setsScriptFlag = data[0x26];
	gold = READ_LE_UINT32(data + 0x28);
	gender = data[0x2C];
	race = data[0x2D];
	experience = READ_LE_UINT32(data + 0x2E);
	classCode = data[0x35];
	ringCharges = data[0x86];
	healingPotions = data[0x87];
	isCleric = data[0xB7];
	isMage = data[0xB8];
	isFighter = data[0xB9];
	isThief = data[0xBA];
	return true;
}

void mergeHillsfar(CurseCharacter &pc, const HillsfarRecord &rec) {
	if (pc.abilities.strength.base < rec.strength)
		pc.abilities.strength.base = pc.abilities.strength.current = rec.strength;
	if (pc.abilities.strException.current < rec.strException)
		pc.abilities.strException.base = pc.abilities.strException.current = rec.strException;
	Stat *const others[5] = {
		&pc.abilities.intelligence, &pc.abilities.wisdom, &pc.abilities.dexterity,
		&pc.abilities.constitution, &pc.abilities.charisma
	};
	for (uint i = 0; i < 5; ++i) {
		if (others[i]->base < rec.otherAbilities[i])
			others[i]->base = others[i]->current = rec.otherAbilities[i];
	}
	if (pc.experiencePoints < rec.experience)
		pc.experiencePoints = rec.experience;

	// The Hillsfar gold as platinum when it is worth more than the coins.
	if (pc.valuableItems.getGoldValue() < rec.gold) {
		for (int i = 0; i < ValuableItems::kCoinSlotCount; ++i)
			pc.valuableItems.values[i] = 0;
		pc.valuableItems.values[VAL_PLATINUM] = (uint16)MIN<uint32>(rec.gold / 5, 0xFFFF);
	}
	if (pc.age < rec.age)
		pc.age = rec.age;
	if (rec.setsScriptFlag)
		pc.scriptFlags[0] = 1;

	trainFromHillsfar(pc, rec);
	takeHillsfarHitPoints(pc, rec);
}

void createFromHillsfar(CurseCharacter &pc, const HillsfarRecord &rec) {
	pc.initializeNewCharacter();
	pc.basePrimaryRoll.attacks = 2;
	pc.basePrimaryRoll.action.roll.diceNum = 1;
	pc.basePrimaryRoll.action.roll.diceSides = 2;
	pc.strengthBonusAllowed = 1;
	pc.movement.base = 12;
	pc.name = rec.name;

	pc.abilities.strength.base = pc.abilities.strength.current = rec.strength;
	pc.abilities.strException.base = pc.abilities.strException.current = rec.strException;
	Stat *const others[5] = {
		&pc.abilities.intelligence, &pc.abilities.wisdom, &pc.abilities.dexterity,
		&pc.abilities.constitution, &pc.abilities.charisma
	};
	for (uint i = 0; i < 5; ++i)
		others[i]->base = others[i]->current = rec.otherAbilities[i];

	// Hillsfar counts races from 0; a half-orc becomes a human.
	pc.race = (uint8)(rec.race + 1);
	if (pc.race == R_HALF_ORC)
		pc.race = R_HUMAN;
	pc.applyCreationRace();

	pc.classType = kImportClassMap[rec.classCode & 0x0F];
	pc.age = rec.age;
	pc.gender = (Gender)rec.gender;
	pc.alignment = rec.alignment;
	pc.experiencePoints = rec.experience;
	if (rec.isMage > 0) {
		for (uint i = 0; i < ARRAYSIZE(kHillsfarMageSpells); ++i)
			pc.spells.knownSpells[kHillsfarMageSpells[i] - 1] = 1;
	}

	trainFromHillsfar(pc, rec);
	pc.valuableItems.values[VAL_PLATINUM] = (uint16)MIN<uint32>(
		pc.valuableItems.values[VAL_PLATINUM] + kStartingPlatinum, 0xFFFF);
	takeHillsfarHitPoints(pc, rec);
}

void appendHillsfarItems(const HillsfarRecord &rec, Common::Array<byte> &items) {
	if (rec.chimeCharges > 0)
		appendItem(items, { 70, 168, 167, 87, 0, 0, 0,
			(uint16)(rec.chimeCharges * 200), rec.chimeCharges, 31 });
	if (rec.wandCharges > 0)
		appendItem(items, { 79, 206, 167, 69, 1, 1, 0,
			(uint16)(rec.wandCharges * 350), rec.wandCharges, 65 });
	if (rec.ringCharges > 0)
		appendItem(items, { 69, 168, 167, 66, 0, 0, 0,
			(uint16)(rec.ringCharges * 200), rec.ringCharges, 31 });
	if (rec.healingPotions > 0)
		appendItem(items, { 70, 185, 167, 64, 0, (uint16)(rec.healingPotions * 10), 0,
			(uint16)(rec.healingPotions * 400), rec.healingPotions, 62 });
}

bool isImportedPoolEffect(uint8 id) {
	for (uint i = 0; i < ARRAYSIZE(kPoolRaceEffects); ++i) {
		if (kPoolRaceEffects[i] == id)
			return true;
	}
	return false;
}

} // namespace Curse
} // namespace Goldbox
