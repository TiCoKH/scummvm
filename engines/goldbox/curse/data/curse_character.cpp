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

#include "goldbox/curse/data/curse_character.h"
#include "goldbox/curse/data/curse_rules_provider.h"
#include "goldbox/data/effects/effect_system.h"
#include "goldbox/data/record_io.h"
#include "goldbox/data/rules/rules.h"
#include "goldbox/engine.h"
#include "goldbox/gfx/backend/gfx_backend.h"
#include "goldbox/vm_interface.h"

namespace Goldbox {
namespace Curse {

using namespace Goldbox::Data;

namespace {

// Effects CharGen adds (C_Effect).
const uint8 kProtectionFromEvil = 8;
const uint8 kGnomeAttackBonus = 18;
const uint8 kDwarfAttackBonus = 26;
const uint8 kDwarfGiantDefense = 47;
const uint8 kGnomeBugbearDefense = 48;
const uint8 kConstitutionSaveBonus = 97;
const uint8 kElfResistance = 107;
const uint8 kHalfElfResistance = 124;
const uint8 kRangerDamageBonus = 134;

// A new magic-user's spells. A cleric never knows spell 36.
const uint8 kStartingMageSpells[] = { 11, 18, 12, 21 };
const uint8 kClericSpellNotKnown = 36;

const uint16 kStartingPlatinum = 300;

// The item special that doubles the low magic-user slots.
const uint8 kDoubleMageSlots = 0x81;
// The item special that adjusts the save against paralysis by Constitution.
const uint8 kConstitutionSaveItem = 0x86;

uint8 classBit(uint8 baseClass) {
	return (uint8)(1 << baseClass);
}

uint8 conLevelCap(uint8 baseClass) {
	return CurseRulesProvider::instance().constitutionBonusLevelCap(baseClass);
}

/** The best of six rolls of 3d6 + 1. */
int rollAbility() {
	int best = 0;
	for (int i = 0; i < 6; ++i)
		best = MAX(best, VmInterface::rollDice(3, 6) + 1);
	return best;
}

/** Into the race's limits, then up to the class minimum. */
uint8 clampAbility(int value, uint8 raceMin, uint8 raceMax, uint8 classMin) {
	if (value < raceMin)
		value = raceMin;
	if (value > raceMax)
		value = raceMax;
	if (value < classMin)
		value = classMin;
	return (uint8)CLIP(value, 0, 255);
}

} // namespace

CurseCharacter::CurseCharacter() {
	spells.memorizedSpells.resize(kMemorizedSize);
	spells.knownSpells.resize(kKnownSize);
}

bool CurseCharacter::loadFile(Common::SeekableReadStream &stream) {
	if (stream.size() != (int64)kRecordSize)
		return false;
	load(stream, RecordLayout::dos());
	return !stream.err() && !stream.eos();
}

void CurseCharacter::load(Common::SeekableReadStream &stream) {
	load(stream, RecordLayout::dos());
}

void CurseCharacter::save(Common::WriteStream &stream) {
	save(stream, RecordLayout::dos());
}

void CurseCharacter::load(Common::SeekableReadStream &stream,
		const RecordLayout &layout) {
	RecordReader in(stream, layout);

	in.read(_nameField, sizeof(_nameField));                     // 0x000
	_nameRead = Common::String((const char *)_nameField + 1,
		MIN<uint>(_nameField[0], 15));
	name = _nameRead;

	Stat *const stats[6] = { &abilities.strength, &abilities.intelligence,
		&abilities.wisdom, &abilities.dexterity, &abilities.constitution,
		&abilities.charisma };
	for (int i = 0; i < 6; ++i) {                                 // 0x010
		stats[i]->base = in.readByte();
		stats[i]->current = in.readByte();
	}
	abilities.strException.current = in.readByte();               // 0x01C
	abilities.strException.base = in.readByte();

	spells.memorizedSpells.resize(kMemorizedSize);
	in.read(spells.memorizedSpells.data(), kMemorizedSize);       // 0x01E
	spellRegainRate = in.readByte();                              // 0x072
	thac0.base = in.readByte();
	race = in.readByte();
	classType = in.readByte();
	age = in.readUint16();                                        // 0x076
	hitPoints.max = in.readByte();
	spells.knownSpells.resize(kKnownSize);
	in.read(spells.knownSpells.data(), kKnownSize);               // 0x079

	attackLevel = in.readByte();                                  // 0x0DD
	iconDimension = in.readByte();
	savingThrows.vsParalysis = in.readByte();                     // 0x0DF
	savingThrows.vsPetrification = in.readByte();
	savingThrows.vsRodStaffWand = in.readByte();
	savingThrows.vsBreathWeapon = in.readByte();
	savingThrows.vsSpell = in.readByte();
	movement.base = in.readByte();                                // 0x0E4
	highestLevel = in.readByte();
	levelAtChange = in.readSByte();
	drainedLevels = in.readByte();
	drainedHPs = in.readByte();
	levelUndead = in.readByte();                                  // 0x0E9
	for (int i = 0; i < THIEF_SKILL_COUNT; ++i)                   // 0x0EA
		thiefSkills.set((ThiefSkill)i, in.readByte());

	_effectsAddr = in.readUint32();                               // 0x0F2
	afterEffects = in.readByte();
	npc = in.readSByte();
	modified = in.readByte();
	in.read(_reserved, sizeof(_reserved));
	for (int i = 0; i < VALUABLE_COUNT; ++i)                      // 0x0FB
		valuableItems.values[i] = in.readUint16();
	for (int i = 0; i < 8; ++i)                                   // 0x109
		levels.levels[i] = in.readByte();
	for (int i = 0; i < 8; ++i)                                   // 0x111
		oldClassLevels[i] = in.readByte();
	gender = (Gender)in.readByte();                               // 0x119
	monsterType = in.readByte();
	alignment = in.readByte();

	CombatRoll basePri, baseSec;                                  // 0x11C
	basePri.attacks = in.readByte();
	baseSec.attacks = in.readByte();
	basePri.action.roll.diceNum = in.readByte();
	baseSec.action.roll.diceNum = in.readByte();
	basePri.action.roll.diceSides = in.readByte();
	baseSec.action.roll.diceSides = in.readByte();
	basePri.action.modifier = in.readSByte();
	baseSec.action.modifier = in.readSByte();
	setBasePrimaryRoll(basePri);
	setBaseSecondaryRoll(baseSec);

	armorClass.base = in.readByte();                              // 0x124
	strengthBonusAllowed = in.readByte();
	randomId = in.readByte();
	experiencePoints = in.readUint32();                           // 0x127
	classMask = in.readByte();                                    // 0x12B
	hitPointsRolled = in.readByte();
	for (int i = 0; i < 5; ++i)                                   // 0x12D
		spellSlots.cleric.levels[i] = in.readByte();
	for (int i = 0; i < 5; ++i)
		druidSlots.levels[i] = in.readByte();
	for (int i = 0; i < 5; ++i)
		spellSlots.magicUser.levels[i] = in.readByte();
	xpForDefeating = in.readUint16();                             // 0x13C
	bonusXpPerHp = in.readByte();
	portrait.head = in.readByte();                                // 0x13F
	portrait.body = in.readByte();
	iconData.iconHead = in.readByte();
	iconData.iconBody = in.readByte();
	iconData.iconSlotId = in.readByte();                          // 0x143
	iconData.bodyType = in.readByte();
	iconData.setBodyColor(in.readByte());                         // 0x145
	iconData.setArmColor(in.readByte());
	iconData.setLegColor(in.readByte());
	iconData.setHairFaceColor(in.readByte());
	iconData.setShieldColor(in.readByte());
	iconData.setWeaponColor(in.readByte());
	creatureTypeFlags = in.readByte();                            // 0x14B
	numOfItems = in.readByte();
	itemsAddress = in.readUint32();                               // 0x14D
	for (int i = 0; i < 13; ++i)                                  // 0x151
		equippedOffsets[i] = in.readUint32();
	handsEquipped = in.readByte();                                // 0x185
	saveBonus = in.readByte();
	encumbrance = in.readUint16();
	_nextAddr = in.readUint32();                                  // 0x189
	_combatAddr = in.readUint32();
	cureDiseaseUses = in.readByte();                              // 0x191
	in.read(scriptFlags, sizeof(scriptFlags));
	healthStatus = in.readByte();                                 // 0x195
	_enabledRaw = in.readByte();
	enabled = _enabledRaw != 0;
	combatSide = static_cast<CombatSide>(in.readByte());
	_quickfightRaw = in.readByte();
	ai_control = _quickfightRaw != 0;
	thac0.current = in.readByte();                                // 0x199
	armorClass.current = in.readByte();
	armorClassRear = in.readByte();

	CombatRoll curPri, curSec;                                    // 0x19C
	curPri.attacks = in.readByte();
	curSec.attacks = in.readByte();
	curPri.action.roll.diceNum = in.readByte();
	curSec.action.roll.diceNum = in.readByte();
	curPri.action.roll.diceSides = in.readByte();
	curSec.action.roll.diceSides = in.readByte();
	curPri.action.modifier = in.readSByte();
	curSec.action.modifier = in.readSByte();
	setCurrentPrimaryRoll(curPri);
	setCurrentSecondaryRoll(curSec);

	hitPoints.current = in.readByte();                            // 0x1A4
	movement.current = in.readByte();
}

void CurseCharacter::save(Common::WriteStream &stream,
		const RecordLayout &layout) {
	RecordWriter out(stream, layout);

	if (name == _nameRead)
		out.write(_nameField, sizeof(_nameField));
	else
		out.writeName(name);

	const Stat *const stats[6] = { &abilities.strength, &abilities.intelligence,
		&abilities.wisdom, &abilities.dexterity, &abilities.constitution,
		&abilities.charisma };
	for (int i = 0; i < 6; ++i) {
		out.writeByte(stats[i]->base);
		out.writeByte(stats[i]->current);
	}
	out.writeByte(abilities.strException.current);
	out.writeByte(abilities.strException.base);

	spells.memorizedSpells.resize(kMemorizedSize);
	out.write(spells.memorizedSpells.data(), kMemorizedSize);
	out.writeByte(spellRegainRate);
	out.writeByte(thac0.base);
	out.writeByte(race);
	out.writeByte(classType);
	out.writeUint16(age);
	out.writeByte(hitPoints.max);
	spells.knownSpells.resize(kKnownSize);
	out.write(spells.knownSpells.data(), kKnownSize);

	out.writeByte(attackLevel);
	out.writeByte(iconDimension);
	out.writeByte(savingThrows.vsParalysis);
	out.writeByte(savingThrows.vsPetrification);
	out.writeByte(savingThrows.vsRodStaffWand);
	out.writeByte(savingThrows.vsBreathWeapon);
	out.writeByte(savingThrows.vsSpell);
	out.writeByte(movement.base);
	out.writeByte(highestLevel);
	out.writeSByte(levelAtChange);
	out.writeByte(drainedLevels);
	out.writeByte(drainedHPs);
	out.writeByte(levelUndead);
	for (int i = 0; i < THIEF_SKILL_COUNT; ++i)
		out.writeByte(thiefSkills.get((ThiefSkill)i));

	out.writeUint32(_effectsAddr);
	out.writeByte(afterEffects);
	out.writeSByte(npc);
	out.writeByte(modified);
	out.write(_reserved, sizeof(_reserved));
	for (int i = 0; i < VALUABLE_COUNT; ++i)
		out.writeUint16(valuableItems.values[i]);
	for (int i = 0; i < 8; ++i)
		out.writeByte(levels.levels[i]);
	for (int i = 0; i < 8; ++i)
		out.writeByte(oldClassLevels[i]);
	out.writeByte((uint8)gender);
	out.writeByte(monsterType);
	out.writeByte(alignment);

	const CombatRoll &basePri = basePrimaryRoll;
	const CombatRoll &baseSec = baseSecondaryRoll;
	out.writeByte(basePri.attacks);
	out.writeByte(baseSec.attacks);
	out.writeByte(basePri.action.roll.diceNum);
	out.writeByte(baseSec.action.roll.diceNum);
	out.writeByte(basePri.action.roll.diceSides);
	out.writeByte(baseSec.action.roll.diceSides);
	out.writeSByte(basePri.action.modifier);
	out.writeSByte(baseSec.action.modifier);

	out.writeByte(armorClass.base);
	out.writeByte(strengthBonusAllowed);
	out.writeByte(randomId);
	out.writeUint32(experiencePoints);
	out.writeByte(classMask);
	out.writeByte(hitPointsRolled);
	for (int i = 0; i < 5; ++i)
		out.writeByte(spellSlots.cleric.levels[i]);
	for (int i = 0; i < 5; ++i)
		out.writeByte(druidSlots.levels[i]);
	for (int i = 0; i < 5; ++i)
		out.writeByte(spellSlots.magicUser.levels[i]);
	out.writeUint16((uint16)xpForDefeating);
	out.writeByte(bonusXpPerHp);
	out.writeByte(portrait.head);
	out.writeByte(portrait.body);
	out.writeByte(iconData.iconHead);
	out.writeByte(iconData.iconBody);
	out.writeByte(iconData.iconSlotId);
	out.writeByte(iconData.bodyType);
	out.writeByte((iconData.iconColorBody2 << 4) | iconData.iconColorBody1);
	out.writeByte((iconData.iconColorArm2 << 4) | iconData.iconColorArm1);
	out.writeByte((iconData.iconColorLeg2 << 4) | iconData.iconColorLeg1);
	out.writeByte((iconData.iconColorFace << 4) | iconData.iconColorHair);
	out.writeByte((iconData.iconColorShield2 << 4) | iconData.iconColorShield1);
	out.writeByte((iconData.iconColorWeapon2 << 4) | iconData.iconColorWeapon1);
	out.writeByte(creatureTypeFlags);
	out.writeByte((uint8)numOfItems);
	out.writeUint32(itemsAddress);
	for (int i = 0; i < 13; ++i)
		out.writeUint32(equippedOffsets[i]);
	out.writeByte(handsEquipped);
	out.writeByte(saveBonus);
	out.writeUint16(encumbrance);
	out.writeUint32(_nextAddr);
	out.writeUint32(_combatAddr);
	out.writeByte(cureDiseaseUses);
	out.write(scriptFlags, sizeof(scriptFlags));
	out.writeByte(healthStatus);
	out.writeByte(enabled ? (_enabledRaw ? _enabledRaw : 1) : 0);
	out.writeByte((uint8)combatSide);
	out.writeByte(ai_control ? (_quickfightRaw ? _quickfightRaw : 1) : 0);
	out.writeByte(thac0.current);
	out.writeByte(armorClass.current);
	out.writeByte(armorClassRear);

	const CombatRoll &curPri = curPrimaryRoll;
	const CombatRoll &curSec = curSecondaryRoll;
	out.writeByte(curPri.attacks);
	out.writeByte(curSec.attacks);
	out.writeByte(curPri.action.roll.diceNum);
	out.writeByte(curSec.action.roll.diceNum);
	out.writeByte(curPri.action.roll.diceSides);
	out.writeByte(curSec.action.roll.diceSides);
	out.writeSByte(curPri.action.modifier);
	out.writeSByte(curSec.action.modifier);
	out.writeByte(hitPoints.current);
	out.writeByte(movement.current);
}

void CurseCharacter::initializeNewCharacter() {
	const Gfx::GfxBackend::ArtColors &colors = g_engine->getGfx().artColors();
	iconData.setBodyColor(colors.iconColorKeys[0]);
	iconData.setArmColor(colors.iconColorKeys[1]);
	iconData.setLegColor(colors.iconColorKeys[2]);
	iconData.setHairFaceColor(colors.iconColorKeys[3]);
	iconData.setShieldColor(colors.iconColorKeys[4]);
	iconData.setWeaponColor(colors.iconColorKeys[5]);
	armorClass.base = 50;
	thac0.base = 40;
	healthStatus = S_OKAY;
	enabled = true;
	portrait.head = 1;
	portrait.body = 1;
	iconDimension = 1;
	randomId = (uint8)g_engine->getRandomNumber(255);
}

int8 CurseCharacter::getConHPModifier() const {
	// A single-class fighter, paladin or ranger gets more over 16. A first
	// level ranger doubles the bonus counted so far.
	const uint8 con = abilities.constitution.current;
	const bool warrior = classType == C_FIGHTER || classType == C_PALADIN
		|| classType == C_RANGER;
	int bonus = 0;
	for (uint8 c = 0; c < BASE_CLASS_NUM; ++c) {
		const uint8 level = levels.levels[c];
		if (!level || level >= conLevelCap(c))
			continue;
		bonus += Rules::conHPModifier(con);
		if (warrior) {
			if (con == 17)
				bonus += 1;
			else if (con == 18)
				bonus += 2;
			else if (con >= 19 && con <= 20)
				bonus += 3;
			else if (con >= 21 && con <= 23)
				bonus += 4;
			else if (con >= 24)
				bonus += 5;
		}
		if (c == C_RANGER && level == 1)
			bonus *= 2;
	}
	return (int8)CLIP(bonus, -128, 127);
}

void CurseCharacter::computeSpellSlots() {
	for (int k = 0; k < 5; ++k) {
		spellSlots.cleric.levels[k] = 0;
		spellSlots.magicUser.levels[k] = 0;
		druidSlots.levels[k] = 0;
	}
	const Common::Array<Data::Spells::SpellEntry> &entries = Rules::getSpellEntries();

	// The class given up counts with its old level once it is active again.
	Common::Array<uint8> casting = levels.levels;
	if (earlierClassActive()) {
		for (uint8 c = 0; c < BASE_CLASS_NUM; ++c) {
			if (oldClassLevels[c])
				casting[c] = oldClassLevels[c];
		}
	}

	const uint8 cleric = casting[C_CLERIC];
	if (cleric) {
		uint8 *slots = spellSlots.cleric.levels;
		slots[0] = 1;
		for (uint8 lv = 2; lv <= cleric; ++lv) {
			const SpellSlots &gain = Rules::getSpellSlotsForClassAtRow(C_CLERIC, lv - 2);
			for (int k = 0; k < 5; ++k)
				slots[k] += gain.levels[k];
		}
		// RecalcClericSlots: the Wisdom bonus.
		const uint8 wis = abilities.wisdom.current;
		if (wis > 12 && slots[0])
			++slots[0];
		if (wis > 13 && slots[0])
			++slots[0];
		if (wis > 14 && slots[1])
			++slots[1];
		if (wis > 15 && slots[1])
			++slots[1];
		if (wis > 16 && slots[2])
			++slots[2];
		if (wis > 17 && slots[3])
			++slots[3];
		for (uint m = 1; m < entries.size(); ++m) {
			if (entries[m].spellClass == Data::Spells::SC_CLERIC
					&& spellSlots.cleric.at(entries[m].spellLevel) > 0
					&& m != kClericSpellNotKnown)
				learnSpell(m);
		}
	}

	const uint8 paladin = casting[C_PALADIN];
	if (paladin > 8) {
		for (uint8 lv = 9; lv <= paladin; ++lv) {
			const SpellSlots &gain = Rules::getSpellSlotsForClassAtRow(C_PALADIN, lv - 2);
			for (int k = 0; k < 5; ++k)
				spellSlots.cleric.levels[k] += gain.levels[k];
		}
		for (uint m = 1; m < entries.size(); ++m) {
			if (entries[m].spellClass == Data::Spells::SC_CLERIC
					&& spellSlots.cleric.at(entries[m].spellLevel) > 0)
				learnSpell(m);
		}
	}

	const uint8 ranger = casting[C_RANGER];
	if (ranger > 7) {
		// A ranger row holds druid slots 1-3, then magic-user slots 1-2.
		for (uint8 lv = 8; lv <= ranger; ++lv) {
			const SpellSlots &gain = Rules::getSpellSlotsForClassAtRow(C_RANGER, lv - 2);
			for (int k = 0; k < 3; ++k)
				druidSlots.levels[k] += gain.levels[k];
			for (int k = 3; k < 5; ++k)
				spellSlots.magicUser.levels[k - 3] += gain.levels[k];
		}
		for (uint m = 1; m < entries.size(); ++m) {
			if (entries[m].spellClass == Data::Spells::SC_DRUID)
				learnSpell(m);
		}
	}

	const uint8 mage = casting[C_MAGICUSER];
	if (mage) {
		++spellSlots.magicUser.levels[0];
		for (uint8 lv = 2; lv <= mage; ++lv) {
			const SpellSlots &gain = Rules::getSpellSlotsForClassAtRow(C_MAGICUSER, lv - 2);
			for (int k = 0; k < 5; ++k)
				spellSlots.magicUser.levels[k] += gain.levels[k];
		}
	}

	// Each equipped item with special 0x81 doubles spell levels 1 to 3.
	for (const Items::CharacterItem &item : inventory.items()) {
		if (item.effect3 != kDoubleMageSlots || !item.readied)
			continue;
		for (int k = 0; k < 3; ++k)
			spellSlots.magicUser.levels[k] *= 2;
	}
}

void CurseCharacter::applyCreationRace() {
	ADnDCharacter::applyCreationRace();
	switch (race) {
	case R_HALFLING:
		addEffect(kConstitutionSaveBonus, 0, 0xFF, false);
		break;
	case R_DWARF:
		addEffect(kConstitutionSaveBonus, 0, 0xFF, false);
		addEffect(kDwarfAttackBonus, 0, 0xFF, false);
		addEffect(kDwarfGiantDefense, 0, 0xFF, false);
		break;
	case R_GNOME:
		addEffect(kConstitutionSaveBonus, 0, 0xFF, false);
		addEffect(kGnomeAttackBonus, 0, 0xFF, false);
		addEffect(kDwarfGiantDefense, 0, 0xFF, false);
		addEffect(kGnomeBugbearDefense, 0, 0xFF, false);
		break;
	case R_ELF:
		addEffect(kElfResistance, 0, 0xFF, false);
		break;
	case R_HALF_ELF:
		addEffect(kHalfElfResistance, 0, 0xFF, false);
		break;
	default:
		break;
	}
}

void CurseCharacter::applyCreationClass() {
	ADnDCharacter::applyCreationClass();
	// 25000 experience, split between the classes.
	const uint8 count = countActiveBaseClasses();
	experiencePoints = count >= 3 ? 8333 : (count == 2 ? 12500 : 25000);
	if (classType == C_PALADIN) {
		cureDiseaseUses = 1;
		addEffect(kProtectionFromEvil, 0, 0xFF, false);
	}
	if (classType == C_RANGER || classType == C_CLERIC_RANGER)
		addEffect(kRangerDamageBonus, 0, 0xFF, false);
}

void CurseCharacter::rollCreation() {
	CombatRoll pri;
	pri.attacks = 2;
	pri.action.roll.diceNum = 1;
	pri.action.roll.diceSides = 2;
	pri.action.modifier = 0;
	basePrimaryRoll = curPrimaryRoll = pri;
	strengthBonusAllowed = 1;
	movement.base = 12;

	for (uint8 c = 0; c < BASE_CLASS_NUM; ++c) {
		if (levels.levels[c])
			levels.levels[c] = 1;
	}

	// Each ability: the best roll, aged, then held to the race's and the
	// class's limits. The racial roll adjustments never apply.
	const AgeCategories &ages = Rules::getAgeCategoriesForRace(race);
	const RaceStatMinMax &lim = Rules::getRaceStatMinMaxForRace(race);
	const ClassMinStats &cmin = Rules::getClassMinStats(classType);
	const bool female = gender == G_FEMALE;

	int v = rollAbility();
	if (v > 0 && ages.young < age)
		++v;
	if (v > 0 && ages.adult < age)
		--v;
	if (v > 0 && ages.middle < age)
		v -= 2;
	if (v > 0 && ages.old < age)
		--v;
	abilities.strength.current = clampAbility(v,
		female ? lim.strengthMinFemale : lim.strengthMinMale,
		female ? lim.strengthMaxFemale : lim.strengthMaxMale, cmin.strength);
	abilities.strException.current = 0;
	if (abilities.strength.current == 18 && (levels.levels[C_FIGHTER]
			|| levels.levels[C_RANGER] || levels.levels[C_PALADIN])) {
		const uint8 exMax = female ? lim.extStrengthMaxFemale : lim.extStrengthMaxMale;
		abilities.strException.current =
			MIN<uint8>(g_engine->getRandomNumber(99) + 1, exMax);
	}

	v = rollAbility();
	if (ages.adult < age)
		++v;
	if (ages.old < age)
		++v;
	abilities.intelligence.current = clampAbility(v, lim.intelligenceMin,
		lim.intelligenceMax, cmin.intelligence);

	v = rollAbility();
	if (ages.young >= age)
		--v;
	if (ages.adult < age)
		++v;
	if (ages.middle < age)
		++v;
	if (ages.old < age)
		++v;
	abilities.wisdom.current = clampAbility(v, lim.wisdomMin, lim.wisdomMax,
		cmin.wisdom);
	if (abilities.wisdom.current < 13 && classType >= C_CLERIC_FIGHTER
			&& classType <= C_CLERIC_THIEF)
		abilities.wisdom.current = 13;

	v = rollAbility();
	if (ages.middle < age)
		v -= 2;
	if (ages.old < age)
		--v;
	abilities.dexterity.current = clampAbility(v, lim.dexterityMin,
		lim.dexterityMax, cmin.dexterity);

	v = rollAbility();
	if (ages.adult < age)
		--v;
	if (ages.middle < age)
		--v;
	if (ages.old < age)
		--v;
	abilities.constitution.current = clampAbility(v, lim.constitutionMin,
		lim.constitutionMax, cmin.constitution);

	abilities.charisma.current = clampAbility(rollAbility(), lim.charismaMin,
		lim.charismaMax, cmin.charisma);

	computeSpellSlots();
	if (levels.levels[C_MAGICUSER]) {
		for (uint i = 0; i < ARRAYSIZE(kStartingMageSpells); ++i)
			learnSpell(kStartingMageSpells[i]);
	}

	for (int i = 0; i < VALUABLE_COUNT; ++i)
		valuableItems.values[i] = 0;
	valuableItems.values[VAL_PLATINUM] = kStartingPlatinum;

	// Every class's dice and the Constitution bonus, divided between the
	// classes; 1 when a negative bonus would leave too little.
	const int classCount = MAX<int>(countActiveBaseClasses(), 1);
	hitPointsRolled = rollClassHitPoints(0xFF);
	const int conBonus = getConHPModifier();
	int hp = hitPointsRolled;
	if (conBonus < 0 && hp <= classCount - conBonus)
		hp = 1;
	else
		hp = (hp + conBonus) / classCount;
	hitPoints.max = (uint8)CLIP(hp, 0, 255);
	hitPoints.current = hitPoints.max;
	hitPointsRolled = (uint8)(hitPointsRolled / classCount);

	trainAutomatically();
	recalcCombatStats();
}

void CurseCharacter::convertFromPool(const Data::ADnDCharacter &pool) {
	name = pool.name;
	race = pool.race;
	gender = pool.gender;
	classType = pool.classType;
	alignment = pool.alignment;
	age = pool.age;

	// Each ability into the race's limits.
	const RaceStatMinMax &mm = Rules::getRaceStatMinMaxForRace(race);
	const bool female = gender == G_FEMALE;
	struct {
		Stat *stat;
		const Stat &from;
		uint8 min, max;
	} kAbilities[] = {
		{ &abilities.strength, pool.abilities.strength,
		  female ? mm.strengthMinFemale : mm.strengthMinMale,
		  female ? mm.strengthMaxFemale : mm.strengthMaxMale },
		{ &abilities.intelligence, pool.abilities.intelligence, mm.intelligenceMin, mm.intelligenceMax },
		{ &abilities.wisdom, pool.abilities.wisdom, mm.wisdomMin, mm.wisdomMax },
		{ &abilities.dexterity, pool.abilities.dexterity, mm.dexterityMin, mm.dexterityMax },
		{ &abilities.constitution, pool.abilities.constitution, mm.constitutionMin, mm.constitutionMax },
		{ &abilities.charisma, pool.abilities.charisma, mm.charismaMin, mm.charismaMax }
	};
	for (uint i = 0; i < ARRAYSIZE(kAbilities); ++i) {
		const uint8 value = CLIP<uint8>(kAbilities[i].from.base,
			kAbilities[i].min, kAbilities[i].max);
		kAbilities[i].stat->base = kAbilities[i].stat->current = value;
	}
	// The original raises Strength here instead (its own slip); the
	// exceptional Strength is kept within the race's limit.
	const uint8 strExMax = female ? mm.extStrengthMaxFemale : mm.extStrengthMaxMale;
	abilities.strException.base = abilities.strException.current =
		MIN(pool.abilities.strException.base, strExMax);

	thac0 = pool.thac0;
	armorClass = pool.armorClass;
	hitPoints = pool.hitPoints;
	hitPointsRolled = pool.hitPointsRolled;
	movement = pool.movement;
	encumbrance = pool.encumbrance;
	experiencePoints = pool.experiencePoints;
	healthStatus = pool.healthStatus;
	enabled = pool.enabled;
	npc = pool.npc;
	modified = pool.modified;
	portrait = pool.portrait;
	iconData = pool.iconData;
	iconDimension = pool.iconDimension;
	strengthBonusAllowed = pool.strengthBonusAllowed;

	// Pool's 56 spell flags; spell 36 is never known.
	spells.knownSpells.clear();
	spells.knownSpells.resize(kKnownSize);
	for (uint i = 0; i < pool.spells.knownSpells.size() && i < 56; ++i)
		spells.knownSpells[i] = pool.spells.knownSpells[i];
	spells.knownSpells[kClericSpellNotKnown - 1] = 0;
	spells.memorizedSpells.clear();
	spells.memorizedSpells.resize(kMemorizedSize);
	spellSlots = pool.spellSlots;
	savingThrows = pool.savingThrows;
	thiefSkills = pool.thiefSkills;

	levels = pool.levels;
	highestLevel = pool.highestLevel;
	levelAtChange = (int8)highestLevel;
	attackLevel = pool.attackLevel;
	drainedLevels = pool.drainedLevels;
	drainedHPs = pool.drainedHPs;
	levelUndead = pool.levelUndead;
	xpForDefeating = pool.xpForDefeating;
	bonusXpPerHp = pool.bonusXpPerHp;
	saveBonus = pool.saveBonus;
	basePrimaryRoll = pool.basePrimaryRoll;
	baseSecondaryRoll = pool.baseSecondaryRoll;
	curPrimaryRoll = pool.curPrimaryRoll;
	curSecondaryRoll = pool.curSecondaryRoll;
	classMask = Rules::computeItemLimitMask(levels.levels);

	for (uint i = 0; i < VALUABLE_COUNT; ++i)
		valuableItems.values[i] = 0;
	valuableItems.values[VAL_PLATINUM] = kStartingPlatinum;
}

void CurseCharacter::finishImport() {
	recalcCombatStats();
	recalcClassStats();
}

void CurseCharacter::finishCreation() {
	abilities.strength.base = abilities.strength.current;
	abilities.intelligence.base = abilities.intelligence.current;
	abilities.wisdom.base = abilities.wisdom.current;
	abilities.dexterity.base = abilities.dexterity.current;
	abilities.constitution.base = abilities.constitution.current;
	abilities.charisma.base = abilities.charisma.current;
	abilities.strException.base = abilities.strException.current;
}

void CurseCharacter::computeSavingThrows() {
	SavingThrows best;
	best.vsParalysis = best.vsPetrification = best.vsRodStaffWand =
		best.vsBreathWeapon = best.vsSpell = 20;
	for (uint8 c = 0; c < BASE_CLASS_NUM; ++c) {
		const uint8 level = levels.levels[c];
		if (!level)
			continue;
		const SavingThrows &st = Rules::savingThrowsAt(c, level);
		best.vsParalysis = MIN(best.vsParalysis, st.vsParalysis);
		best.vsPetrification = MIN(best.vsPetrification, st.vsPetrification);
		best.vsRodStaffWand = MIN(best.vsRodStaffWand, st.vsRodStaffWand);
		best.vsBreathWeapon = MIN(best.vsBreathWeapon, st.vsBreathWeapon);
		best.vsSpell = MIN(best.vsSpell, st.vsSpell);
	}

	const uint8 con = abilities.constitution.current;
	bool adjusted = race == R_DWARF || race == R_HALFLING;
	for (const Items::CharacterItem &item : inventory.items())
		adjusted |= item.readied && item.effect3 == kConstitutionSaveItem;
	if (adjusted && con >= 4 && con <= 18)
		best.vsParalysis += con <= 6 ? 1 : con <= 10 ? 2 : con <= 13 ? 3
			: con <= 17 ? 4 : 5;
	else if (con >= 19 && con <= 25)
		best.vsParalysis += (con - 17) / 2;
	savingThrows = best;
}

void CurseCharacter::computeThac0() {
	uint8 best = 0;
	uint8 highest = 0;
	for (uint8 c = 0; c < BASE_CLASS_NUM; ++c) {
		const uint8 level = levels.levels[c];
		if (!level)
			continue;
		best = MAX<uint8>(best, (uint8)Rules::thac0AtLevel(c, level));
		highest = MAX(highest, level);
	}
	thac0.base = best;
	highestLevel = highest;
	classMask = Rules::computeItemLimitMask(levels.levels);
}

void CurseCharacter::recalcClassStats() {
	// Every class counts for THAC0, one without levels at its level 0 row.
	const bool earlier = earlierClassActive();
	uint8 warrior = MAX(levels.levels[C_FIGHTER], levels.levels[C_PALADIN]);
	uint8 ranger = levels.levels[C_RANGER];
	uint8 thief = levels.levels[C_THIEF];
	if (earlier) {
		warrior = MAX(warrior, MAX(oldClassLevels[C_FIGHTER], oldClassLevels[C_PALADIN]));
		ranger = MAX(ranger, oldClassLevels[C_RANGER]);
		thief += oldClassLevels[C_THIEF];
	}
	uint8 best = 0;
	for (uint8 c = 0; c < BASE_CLASS_NUM; ++c) {
		const uint8 level = levels.levels[c];
		best = MAX<uint8>(best, (uint8)Rules::thac0AtLevel(c, level));
		if (earlier)
			best = MAX<uint8>(best, (uint8)Rules::thac0AtLevel(c, oldClassLevels[c]));
		highestLevel = MAX(highestLevel, level);
	}
	thac0.base = best;
	if (warrior > 6 || ranger > 7)
		basePrimaryRoll.attacks = 3;
	computeSpellSlots();
	computeSavingThrows();
	if (thief)
		thiefSkills = Rules::computeThiefSkills(race,
			abilities.dexterity.current, thief);

	Common::Array<uint8> usable = levels.levels;
	for (uint8 c = 0; c < BASE_CLASS_NUM; ++c) {
		if (oldClassLevels[c] && oldClassLevels[c] < highestLevel)
			usable[c] = oldClassLevels[c];
	}
	classMask = Rules::computeItemLimitMask(usable);

	for (Items::CharacterItem *&item : equippedItems) {
		if (!item || item->cursed || (item->prop().classMask & classMask))
			continue;
		item->readied = 0;
		item = nullptr;
	}
}

uint8 CurseCharacter::rollClassHitPoints(uint8 mask) const {
	// The better of two rolls, of one die after the first level. At or over
	// the Constitution cap a fixed gain replaces the sum, as in the original.
	int sum = 0;
	for (uint8 c = 0; c < BASE_CLASS_NUM; ++c) {
		const uint8 level = levels.levels[c];
		if (!level || !(mask & classBit(c)))
			continue;
		if (level < conLevelCap(c)) {
			const DiceRoll &dice = Rules::getHPRoll(c);
			const int count = level > 1 ? 1 : dice.diceNum;
			const int first = VmInterface::rollDice(count, dice.diceSides);
			const int second = VmInterface::rollDice(count, dice.diceSides);
			sum += MAX(first, second);
		} else if (c == C_FIGHTER || c == C_PALADIN) {
			sum = 3;
		} else if (c == C_RANGER || c == C_CLERIC || c == C_THIEF) {
			sum = 2;
		} else if (c == C_MAGICUSER) {
			sum = 1;
		}
	}
	return (uint8)CLIP(sum, 0, 255);
}

void CurseCharacter::trainAutomatically() {
	for (;;) {
		uint8 ready = 0;
		for (uint8 c = 0; c < BASE_CLASS_NUM; ++c) {
			const uint8 level = levels.levels[c];
			if (!level || Rules::isTrainingLimited(race, c, level,
					abilities.strength.current, abilities.intelligence.current))
				continue;
			const int32 need = Rules::xpForClassAtLevel(c, level);
			if (need > 0 && (uint32)need <= experiencePoints)
				ready |= classBit(c);
		}
		if (!ready)
			return;

		int classCount = 0;
		for (uint8 c = 0; c < BASE_CLASS_NUM; ++c) {
			if (!levels.levels[c])
				continue;
			++classCount;
			if (ready & classBit(c))
				++levels.levels[c];
		}
		recalcClassStats();

		// The magic-user spells of each new level.
		switch (levels.levels[C_MAGICUSER]) {
		case 2:
			learnSpell(15);
			break;
		case 3:
			learnSpell(34);
			learnSpell(10);
			break;
		case 4:
			learnSpell(31);
			break;
		case 5:
			learnSpell(47);
			break;
		default:
			break;
		}

		if (highestLevel > levelAtChange) {
			const int rolled = rollClassHitPoints(ready);
			hitPointsRolled = (uint8)MIN(hitPointsRolled + MAX(rolled / classCount, 1), 255);
			const int gain = MAX((rolled + getConHPModifier()) / classCount, 1);
			const int damage = hitPoints.max - hitPoints.current;
			hitPoints.max = (uint8)MIN(hitPoints.max + gain, 255);
			hitPoints.current = (uint8)MAX(hitPoints.max - damage, 0);
		}
	}
}

} // namespace Curse
} // namespace Goldbox
