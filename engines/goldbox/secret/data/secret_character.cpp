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


#include "goldbox/secret/data/secret_character.h"
#include "goldbox/classic/ecl/classic_engine_host.h"
#include "goldbox/data/effects/effect_handler_base.h"
#include "goldbox/data/effects/effect_system.h"
#include "goldbox/data/record_io.h"
#include "goldbox/data/rules/rules.h"
#include "goldbox/engine.h"
#include "goldbox/gfx/backend/gfx_backend.h"
#include "goldbox/secret/data/secret_rules_provider.h"
#include "goldbox/vm_interface.h"

namespace Goldbox {
namespace Secret {

using namespace Goldbox::Data;

namespace {

// Effects (C_Effect).
const uint8 kProtectionFromEvil = 8;
const uint8 kHalfElfResistance = 18;
const uint8 kDwarfAttackBonus = 26;
const uint8 kHasted = 39;
const uint8 kSlowed = 42;
const uint8 kDwarfGiantDefense = 47;
const uint8 kGnomeAttackBonus = 7;
const uint8 kGnomeBugbearDefense = 48;
const uint8 kDoubleMovement = 74;
const uint8 kFriends = 14;
const uint8 kEnlarged = 12;
const uint8 kSpiritualHammer = 23;
const uint8 kStrengthBonus = 38;
const uint8 kRegeneration = 62;
const uint8 kFeebleminded = 68;
const uint8 kGiantStrength = 113;
const uint8 kElfResistance = 95;
const uint8 kConstitutionSaveBonus = 97;
const uint8 kRangerDamageBonus = 105;

// Item specials: the one that doubles the fifth level magic-user slots, and
// the one that adds the Constitution bonus to the paralyzation save.
const uint8 kDoubleMageSlots = 0x81;
const uint8 kConstitutionSaveItem = 0x86;

// What a readied item does (effect3 without its top bit).
const uint8 kItemGrantsEffect = 0;
const uint8 kItemDoublesMageSlots = 1;
const uint8 kItemDexterity = 2;
const uint8 kItemOgreStrength = 3;
const uint8 kItemGiantStrength = 5;
const uint8 kItemHealth = 6;
const uint8 kItemAbilityPlusOne = 8;
const uint8 kItemHammer = 9;
const uint8 kItemClumsiness = 10;
const uint8 kItemDullness = 12;
const uint8 kItemFeebleness = 13;

enum Ability {
	kAbilityStrength,
	kAbilityIntelligence,
	kAbilityWisdom,
	kAbilityDexterity,
	kAbilityConstitution,
	kAbilityCharisma,
	kAbilityCount
};

// Item types that go into the ammunition slots.
const uint8 kItemTypeArrow = 30;
const uint8 kItemTypeBolt = 12;
// Can be thrown whatever its missile flags say.
const uint8 kTypeThrownAlways = 67;

// How a weapon attacks (ItemProperty::missileType).
const uint8 kWeaponUsesArrows = 0x01;
const uint8 kWeaponUsesDexterity = 0x02;
const uint8 kWeaponUsesStrength = 0x04;
const uint8 kWeaponUsesBolts = 0x80;

const uint8 kStartingMageSpells[] = { 11, 18, 19, 21 };

// The spells a magic-user of each level gets while training automatically.
const uint8 kMageSpells6[] = { 12, 15, 30, 3, 34, 47, 51, 54 };
const uint8 kMageSpells7[] = { 14, 16, 29, 35, 45, 48, 81 };
const uint8 kMageSpells8[] = { 10, 9, 32, 55, 85 };
const uint8 kMageSpells9[] = { 50, 52, 82, 88, 94 };

const uint8 kNoIconSlot = 10;

uint8 classBit(uint8 baseClass) {
	return (uint8)(1 << baseClass);
}

uint8 conLevelCap(uint8 baseClass) {
	return SecretRulesProvider::instance().constitutionBonusLevelCap(baseClass);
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
	value = CLIP<int>(value, raceMin, raceMax);
	return (uint8)MAX<int>(value, classMin);
}

uint8 clipByte(int value) {
	return (uint8)CLIP(value, 0, 255);
}

int8 clipSByte(int value) {
	return (int8)CLIP(value, -128, 127);
}

void lowerSaves(SavingThrows &saves, const SavingThrows &other) {
	saves.vsParalysis = MIN(saves.vsParalysis, other.vsParalysis);
	saves.vsPetrification = MIN(saves.vsPetrification, other.vsPetrification);
	saves.vsRodStaffWand = MIN(saves.vsRodStaffWand, other.vsRodStaffWand);
	saves.vsBreathWeapon = MIN(saves.vsBreathWeapon, other.vsBreathWeapon);
	saves.vsSpell = MIN(saves.vsSpell, other.vsSpell);
}

} // namespace

SecretCharacter::SecretCharacter() {
	spells.memorizedSpells.resize(kMemorizedSize);
	spells.knownSpells.resize(kKnownSize);
}

void SecretCharacter::load(Common::SeekableReadStream &stream) {
	load(stream, RecordLayout::dos());
}

void SecretCharacter::save(Common::WriteStream &stream) {
	save(stream, RecordLayout::dos());
}

void SecretCharacter::load(Common::SeekableReadStream &stream,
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
	spellRegainRate = in.readByte();                              // 0x069
	thac0.base = in.readByte();
	_raceRead = in.readByte();                                    // 0x06B
	race = raceFromRecord(_raceRead);
	classType = in.readByte();
	cureDiseaseUses = in.readByte();
	age = in.readUint16();                                        // 0x06E
	hitPoints.max = in.readByte();
	spells.knownSpells.resize(kKnownSize);
	in.read(spells.knownSpells.data(), kKnownSize);               // 0x071

	attackLevel = in.readByte();                                  // 0x0E6
	iconDimension = in.readByte();
	savingThrows.vsParalysis = in.readByte();                     // 0x0E8
	savingThrows.vsPetrification = in.readByte();
	savingThrows.vsRodStaffWand = in.readByte();
	savingThrows.vsBreathWeapon = in.readByte();
	savingThrows.vsSpell = in.readByte();
	movement.base = in.readByte();                                // 0x0ED
	highestLevel = in.readByte();
	levelAtChange = in.readSByte();
	drainedLevels = in.readByte();
	drainedHPs = in.readByte();
	_thiefSkillsLead = in.readByte();                             // 0x0F2
	for (int i = 0; i < THIEF_SKILL_COUNT; ++i)
		thiefSkills.set((ThiefSkill)i, in.readByte());

	_effectsAddr = in.readUint32();                               // 0x0FB
	npc = in.readSByte();
	modified = in.readByte();
	in.read(_formerClass, sizeof(_formerClass));
	for (int i = 0; i < VALUABLE_COUNT; ++i)                      // 0x103
		valuableItems.values[i] = in.readUint16();
	for (int i = 0; i < 7; ++i)                                   // 0x111
		levels.levels[i] = in.readByte();
	for (int i = 0; i < 7; ++i)                                   // 0x118
		oldClassLevels[i] = in.readByte();
	gender = (Gender)in.readByte();                               // 0x11F
	alignment = in.readByte();

	CombatRoll basePri, baseSec;                                  // 0x121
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

	armorClass.base = in.readByte();                              // 0x129
	strengthBonusAllowed = in.readByte();
	randomId = in.readByte();
	experiencePoints = in.readUint32();                           // 0x12C
	classMask = in.readByte();                                    // 0x130
	hitPointsRolled = in.readByte();
	in.read(spellSlots.cleric.levels, kMaxSpellLevel);            // 0x132
	in.read(druidSlots.levels, kMaxSpellLevel);
	in.read(_spareSlots, kMaxSpellLevel);
	in.read(spellSlots.magicUser.levels, kMaxSpellLevel);
	xpForDefeating = in.readUint16();                             // 0x14E
	bonusXpPerHp = in.readByte();
	in.read(_bonusXpTail, sizeof(_bonusXpTail));
	iconData.iconHead = in.readByte();                            // 0x153
	iconData.iconBody = in.readByte();
	iconData.iconSlotId = in.readByte();
	iconData.bodyType = in.readByte();
	iconData.setBodyColor(in.readByte());                         // 0x157
	iconData.setArmColor(in.readByte());
	iconData.setLegColor(in.readByte());
	iconData.setHairFaceColor(in.readByte());
	iconData.setShieldColor(in.readByte());
	iconData.setWeaponColor(in.readByte());
	creatureTypeFlags = in.readByte();                            // 0x15D
	targetFlags = in.readByte();
	_targetFlagsTail = in.readByte();
	numOfItems = in.readByte();                                   // 0x160
	itemsAddress = in.readUint32();
	for (int i = 0; i < 13; ++i)                                  // 0x165
		equippedOffsets[i] = in.readUint32();
	handsEquipped = in.readByte();                                // 0x199
	saveBonus = in.readByte();
	encumbrance = in.readUint16();
	_nextAddr = in.readUint32();                                  // 0x19D
	_combatAddr = in.readUint32();
	magicResistance = in.readByte();                              // 0x1A5
	healthStatus = in.readByte();
	_enabledRaw = in.readByte();
	enabled = _enabledRaw != 0;
	combatSide = static_cast<CombatSide>(in.readByte());
	_quickfightRaw = in.readByte();
	ai_control = _quickfightRaw != 0;
	thac0.current = in.readByte();                                // 0x1AA
	armorClass.current = in.readByte();
	armorClassRear = in.readByte();

	CombatRoll curPri, curSec;                                    // 0x1AD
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

	hitPoints.current = in.readByte();                            // 0x1B5
	movement.current = in.readByte();
}

void SecretCharacter::save(Common::WriteStream &stream,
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
	out.writeByte(raceFromRecord(_raceRead) == race ? _raceRead : raceToRecord(race));
	out.writeByte(classType);
	out.writeByte(cureDiseaseUses);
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
	out.writeByte(_thiefSkillsLead);
	for (int i = 0; i < THIEF_SKILL_COUNT; ++i)
		out.writeByte(thiefSkills.get((ThiefSkill)i));

	out.writeUint32(_effectsAddr);
	out.writeSByte(npc);
	out.writeByte(modified);
	out.write(_formerClass, sizeof(_formerClass));
	for (int i = 0; i < VALUABLE_COUNT; ++i)
		out.writeUint16(valuableItems.values[i]);
	for (int i = 0; i < 7; ++i)
		out.writeByte(levels.levels[i]);
	for (int i = 0; i < 7; ++i)
		out.writeByte(oldClassLevels[i]);
	out.writeByte((uint8)gender);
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
	out.write(spellSlots.cleric.levels, kMaxSpellLevel);
	out.write(druidSlots.levels, kMaxSpellLevel);
	out.write(_spareSlots, kMaxSpellLevel);
	out.write(spellSlots.magicUser.levels, kMaxSpellLevel);
	out.writeUint16((uint16)xpForDefeating);
	out.writeByte(bonusXpPerHp);
	out.write(_bonusXpTail, sizeof(_bonusXpTail));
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
	out.writeByte(targetFlags);
	out.writeByte(_targetFlagsTail);
	out.writeByte((uint8)numOfItems);
	out.writeUint32(itemsAddress);
	for (int i = 0; i < 13; ++i)
		out.writeUint32(equippedOffsets[i]);
	out.writeByte(handsEquipped);
	out.writeByte(saveBonus);
	out.writeUint16(encumbrance);
	out.writeUint32(_nextAddr);
	out.writeUint32(_combatAddr);
	out.writeByte(magicResistance);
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

bool SecretCharacter::loadFile(Common::SeekableReadStream &stream) {
	if (stream.size() != (int64)kRecordSize)
		return false;
	load(stream, RecordLayout::dos());
	return !stream.err() && !stream.eos();
}

bool SecretCharacter::isEquippedRangedWeapon() const {
	if (ADnDCharacter::isEquippedRangedWeapon())
		return true;
	const Items::CharacterItem *weapon = getEquippedItem(Items::Slot::S_MAIN_HAND);
	return weapon && weapon->typeIndex == kTypeThrownAlways && hasRangedWeapon();
}

void SecretCharacter::recalcCombatStats() {
	using namespace Goldbox::Data::Items;

	equippedItems.clear();
	numOfItems = (int8)inventory.items().size();
	uint32 weight = valuableItems.getTotalWeight();
	uint8 hands = 0;
	for (CharacterItem &item : inventory.items()) {
		weight += (uint32)item.weight * MAX<uint8>(item.stackSize, 1);
		if (!item.readied)
			continue;
		const uint8 slot = item.prop().slotID;
		if (slot < (uint8)Slot::S_RING1) {
			equippedItems.slots[slot] = &item;
		} else if (slot == (uint8)Slot::S_RING1) {
			if (!equippedItems.slots[slot])
				equippedItems.slots[slot] = &item;
			else if (!equippedItems.slots[(int)Slot::S_RING2])
				equippedItems.slots[(int)Slot::S_RING2] = &item;
		}
		if (item.typeIndex == kItemTypeArrow)
			equippedItems.slots[(int)Slot::S_ARROW] = &item;
		if (item.typeIndex == kItemTypeBolt)
			equippedItems.slots[(int)Slot::S_BOLT] = &item;
		hands += item.prop().hands;
	}
	handsEquipped = hands;
	encumbrance = (uint16)MIN<uint32>(weight, 0xFFFF);

	resetCurrentRollsFromBase();
	saveBonus = 0;
	thac0.resetToBase();
	applyWeapon();

	recalcArmorClass();
	recalcMovement();

	attackLevel = 1;
	const bool warrior = levels.levels[C_FIGHTER] || levels.levels[C_PALADIN]
		|| levels.levels[C_RANGER]
		|| (oldClassLevels[C_FIGHTER] && earlierClassActive());
	if (warrior && race != R_MONSTER)
		attackLevel = MAX(levels.levels[C_FIGHTER],
			MAX(levels.levels[C_RANGER], levels.levels[C_PALADIN]));
}

void SecretCharacter::initializeNewCharacter() {
	const Gfx::GfxBackend::ArtColors &colors = g_engine->getGfx().artColors();
	iconData.setBodyColor(colors.iconColorKeys[0]);
	iconData.setArmColor(colors.iconColorKeys[1]);
	iconData.setLegColor(colors.iconColorKeys[2]);
	iconData.setHairFaceColor(colors.iconColorKeys[3]);
	iconData.setShieldColor(colors.iconColorKeys[4]);
	iconData.setWeaponColor(colors.iconColorKeys[5]);
	iconData.iconSlotId = kNoIconSlot;
	armorClass.base = 50;
	thac0.base = 40;
	healthStatus = S_OKAY;
	enabled = true;
	iconDimension = 1;
	randomId = (uint8)g_engine->getRandomNumber(255);
}

void SecretCharacter::rollInitialAge() {
	if (classType == C_CLERIC_THIEF)
		age = 0;
	else
		ADnDCharacter::rollInitialAge();
}

int8 SecretCharacter::getConHPModifier() const {
	int bonus = 0;
	for (uint8 c = C_CLERIC; c <= C_THIEF; ++c) {
		const uint8 level = levels.levels[c];
		if (!level || level >= conLevelCap(c))
			continue;
		bonus += conBonus(c) * (c == C_RANGER && level == 1 ? 2 : 1);
	}
	return clipSByte(bonus);
}

void SecretCharacter::computeSpellSlots() {
	uint8 *clericSlots = spellSlots.cleric.levels;
	uint8 *mageSlots = spellSlots.magicUser.levels;
	for (int k = 0; k < kMaxSpellLevel; ++k) {
		clericSlots[k] = 0;
		druidSlots.levels[k] = 0;
		mageSlots[k] = 0;
	}

	const bool earlier = earlierClassActive();
	for (uint8 c = C_CLERIC; c <= C_THIEF; ++c) {
		const uint8 level = earlier && oldClassLevels[c]
			? oldClassLevels[c] : levels.levels[c];
		if (!level)
			continue;
		switch (c) {
		case C_CLERIC: {
			const uint8 total = levels.levels[c] + (earlier ? oldClassLevels[c] : 0);
			clericSlots[0] = 1;
			for (uint8 lv = 2; lv <= total; ++lv) {
				const SpellSlots &gain = Rules::getSpellSlotsForClassAtRow(c, lv - 2);
				for (int k = 0; k < kMaxSpellLevel; ++k)
					clericSlots[k] += gain.levels[k];
			}
			const uint8 wis = abilities.wisdom.current;
			clericSlots[0] += (wis > 12) + (wis > 13);
			if (clericSlots[1])
				clericSlots[1] += (wis > 14) + (wis > 15);
			if (wis > 16 && clericSlots[2])
				++clericSlots[2];
			if (wis > 17 && clericSlots[3])
				++clericSlots[3];
			if (wis < 17)
				clericSlots[5] = 0;
			if (wis < 18)
				clericSlots[6] = 0;
			learnSpellsWithSlots(Data::Spells::SC_CLERIC, spellSlots.cleric);
			break;
		}
		case C_PALADIN:
			for (uint8 lv = 9; lv <= level; ++lv) {
				const SpellSlots &gain = Rules::getSpellSlotsForClassAtRow(c, lv - 2);
				for (int k = 0; k < kMaxSpellLevel; ++k)
					clericSlots[k] += gain.levels[k];
			}
			learnSpellsWithSlots(Data::Spells::SC_CLERIC, spellSlots.cleric);
			break;
		case C_RANGER:
			// A ranger row holds druid slots 1-3, then magic-user slots 1-2.
			for (uint8 lv = 8; lv <= level; ++lv) {
				const SpellSlots &gain = Rules::getSpellSlotsForClassAtRow(c, lv - 2);
				for (int k = 0; k < 3; ++k)
					druidSlots.levels[k] += gain.levels[k];
				for (int k = 3; k < 5; ++k)
					mageSlots[k - 3] += gain.levels[k];
			}
			learnSpellsWithSlots(Data::Spells::SC_DRUID, druidSlots);
			learnSpellsWithSlots(Data::Spells::SC_MAGICUSER, spellSlots.magicUser);
			break;
		case C_MAGICUSER: {
			// Unlike the others, a magic-user does not know the new spells.
			++mageSlots[0];
			for (uint8 lv = 2; lv <= level; ++lv) {
				const SpellSlots &gain = Rules::getSpellSlotsForClassAtRow(c, lv - 2);
				for (int k = 0; k < kMaxSpellLevel; ++k)
					mageSlots[k] += gain.levels[k];
			}
			const uint8 intel = abilities.intelligence.current;
			if (intel < 12)
				mageSlots[5] = 0;
			if (intel < 14)
				mageSlots[6] = 0;
			break;
		}
		default:
			break;
		}
	}

	for (const Items::CharacterItem &item : inventory.items()) {
		if (item.effect3 == kDoubleMageSlots && item.readied)
			mageSlots[4] *= 2;
	}
}

void SecretCharacter::applyCreationRace() {
	ADnDCharacter::applyCreationRace();
	switch (race) {
	case R_HALFLING:
		addEffect(kConstitutionSaveBonus, 0, 0xFF, false);
		break;
	case R_DWARF:
		addEffect(kDwarfGiantDefense, 0, 0xFF, false);
		addEffect(kDwarfAttackBonus, 0, 0xFF, false);
		addEffect(kConstitutionSaveBonus, 0, 0xFF, false);
		break;
	case R_GNOME:
		addEffect(kGnomeBugbearDefense, 0, 0xFF, false);
		addEffect(kGnomeAttackBonus, 0, 0xFF, false);
		addEffect(kConstitutionSaveBonus, 0, 0xFF, false);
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

void SecretCharacter::applyCreationClass() {
	ADnDCharacter::applyCreationClass();
	const bool mageThief = classType == C_MAGICUSER_THIEF;
	const uint8 count = countActiveBaseClasses();
	experiencePoints = count >= 3 || mageThief ? 66667
		: (count == 2 ? 100000 : 200000);
	if (classType == C_PALADIN) {
		cureDiseaseUses = 1;
		addEffect(kProtectionFromEvil, 0, 0xFF, false);
	}
	if (classType == C_RANGER || classType == C_CLERIC_RANGER)
		addEffect(kRangerDamageBonus, 0, 0xFF, false);
	setDefaultIcon();
}

void SecretCharacter::rollCreation() {
	CombatRoll pri;
	pri.attacks = 2;
	pri.action.roll.diceNum = 1;
	pri.action.roll.diceSides = 2;
	pri.action.modifier = 0;
	basePrimaryRoll = curPrimaryRoll = pri;
	strengthBonusAllowed = 1;
	movement.base = 12;

	for (uint8 c = C_CLERIC; c <= C_THIEF; ++c) {
		if (levels.levels[c])
			levels.levels[c] = 1;
	}
	highestLevel = 1;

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
	finishCreation();

	spells.knownSpells.clear();
	spells.knownSpells.resize(kKnownSize);
	computeSpellSlots();
	if (levels.levels[C_MAGICUSER]) {
		for (uint i = 0; i < ARRAYSIZE(kStartingMageSpells); ++i)
			learnSpell(kStartingMageSpells[i]);
	}

	for (int i = 0; i < VALUABLE_COUNT; ++i)
		valuableItems.values[i] = 0;
	valuableItems.values[VAL_GOLD] = Rules::rollInitialGold(levels);

	hitPoints.max = hitPoints.current = hitPointsRolled = 0;
	rollHitPoints(0xFF, MAX<int>(countActiveBaseClasses(), 1));
	trainAutomatically();
	recalcCombatStats();
}

void SecretCharacter::finishCreation() {
	abilities.strength.base = abilities.strength.current;
	abilities.intelligence.base = abilities.intelligence.current;
	abilities.wisdom.base = abilities.wisdom.current;
	abilities.dexterity.base = abilities.dexterity.current;
	abilities.constitution.base = abilities.constitution.current;
	abilities.charisma.base = abilities.charisma.current;
	abilities.strException.base = abilities.strException.current;
}

bool SecretCharacter::canBeModified() const {
	// What a new character of each kind of class starts with.
	return levelAtChange == 0 && (experiencePoints == 0
		|| experiencePoints == 66667 || experiencePoints == 100000
		|| experiencePoints == 200000);
}

void SecretCharacter::modifyAbility(int index, int change) {
	const RaceStatMinMax &limits = Rules::getRaceStatMinMaxForRace(race);
	const ClassMinStats &lowest = Rules::getClassMinStats(classType);
	const bool female = gender == G_FEMALE;
	const struct {
		Stat *stat;
		uint8 raceMin, classMin, raceMax;
	} kAbilities[6] = {
		{ &abilities.strength,
			female ? limits.strengthMinFemale : limits.strengthMinMale, lowest.strength,
			female ? limits.strengthMaxFemale : limits.strengthMaxMale },
		{ &abilities.intelligence, limits.intelligenceMin, lowest.intelligence,
			limits.intelligenceMax },
		{ &abilities.wisdom, limits.wisdomMin, lowest.wisdom, limits.wisdomMax },
		{ &abilities.dexterity, limits.dexterityMin, lowest.dexterity,
			limits.dexterityMax },
		{ &abilities.constitution, limits.constitutionMin, lowest.constitution,
			limits.constitutionMax },
		{ &abilities.charisma, limits.charismaMin, lowest.charisma, limits.charismaMax }
	};
	if (index < 0 || index >= 6 || change == 0)
		return;
	uint8 &value = kAbilities[index].stat->current;
	uint8 &exceptional = abilities.strException.current;

	if (change < 0) {
		if (index == 0 && exceptional > 0)
			--exceptional;
		else if (value > MAX(kAbilities[index].raceMin, kAbilities[index].classMin))
			--value;
	} else if (value < kAbilities[index].raceMax) {
		++value;
	} else if (index == 0 && value >= 18 && (levels.levels[C_FIGHTER]
			|| levels.levels[C_PALADIN] || levels.levels[C_RANGER])
			&& exceptional < (female ? limits.extStrengthMaxFemale
				: limits.extStrengthMaxMale)) {
		++exceptional;
	}

	if (index == 2 && spellSlots.cleric.levels[0] > 0)
		spellSlots.cleric.levels[0] = 1;
	if (index == 4) {
		hitPoints.max = change < 0 ? MIN(hitPoints.max, maximumHitPoints())
			: MAX(hitPoints.max, minimumHitPoints());
		hitPoints.current = hitPoints.max;
	}
	recalcCombatStats();
}

void SecretCharacter::modifyHitPoints(int change) {
	if (change < 0)
		hitPoints.max = clipByte(MAX<int>(hitPoints.max + change, minimumHitPoints()));
	else
		hitPoints.max = clipByte(MIN<int>(hitPoints.max + change, maximumHitPoints()));
	hitPoints.current = hitPoints.max;
}

void SecretCharacter::finishModification() {
	computeSpellSlots();
	modified = 1;

	hitPointsRolled = clipByte(hitPoints.max - constitutionHitPoints());
	finishCreation();
}

uint8 SecretCharacter::minimumHitPoints() const {
	int sum = 0;
	int bonus = 0;
	int classes = 0;
	for (uint8 c = C_CLERIC; c <= C_THIEF; ++c) {
		const uint8 level = levels.levels[c];
		if (!level)
			continue;
		sum += level + (c == C_RANGER ? 1 : 0);
		bonus += conBonus(c);
		++classes;
	}
	if (!classes || (bonus < 0 && sum <= classes - bonus))
		return 1;
	return clipByte((sum + bonus) / classes);
}

uint8 SecretCharacter::maximumHitPoints() const {
	int total = 0;
	int classes = 0;
	for (uint8 c = C_CLERIC; c <= C_THIEF; ++c) {
		const uint8 level = levels.levels[c];
		if (!level)
			continue;
		++classes;
		if (level < conLevelCap(c)) {
			total += (conBonus(c) + Rules::getHPRoll(c).diceSides)
				* (level + (c == C_RANGER ? 1 : 0));
			continue;
		}
		// From the level cap on a fixed sum, which replaces the total as in
		// the original.
		const int over = level - conLevelCap(c) + 1;
		if (c == C_CLERIC)
			total = over * 2 + 72;
		else if (c == C_MAGICUSER)
			total = over + 44;
		else if (c == C_THIEF)
			total = over * 2 + 60;
		else
			total = over * 2 + 88;
	}
	return classes ? clipByte(total / classes) : 1;
}

void SecretCharacter::computeSavingThrows() {
	SavingThrows best;
	best.vsParalysis = best.vsPetrification = best.vsRodStaffWand =
		best.vsBreathWeapon = best.vsSpell = 20;
	for (uint8 c = C_CLERIC; c <= C_THIEF; ++c) {
		if (levels.levels[c])
			lowerSaves(best, Rules::savingThrowsAt(c, levels.levels[c]));
	}
	// A thief also gets the row of the thief level given up. Without one the
	// original reads the row before the table, a level 18 magic-user's.
	const uint8 oldThief = oldClassLevels[C_THIEF];
	if (levels.levels[C_THIEF] > oldThief)
		lowerSaves(best, oldThief ? Rules::savingThrowsAt(C_THIEF, oldThief)
			: Rules::savingThrowsAt(C_MAGICUSER, SecretRulesProvider::kMaxLevel));

	const uint8 con = abilities.constitution.current;
	for (const Items::CharacterItem &item : inventory.items()) {
		if (!item.readied || item.effect3 != kConstitutionSaveItem)
			continue;
		if (con >= 4 && con <= 18)
			best.vsParalysis += con <= 6 ? 1 : con <= 10 ? 2 : con <= 13 ? 3
				: con <= 17 ? 4 : 5;
		break;
	}
	if (con >= 19 && con <= 25)
		best.vsParalysis += (con - 17) / 2;
	savingThrows = best;
}

void SecretCharacter::computeThac0() {
	// Every class counts, one without levels at its level 0 row.
	const bool earlier = earlierClassActive();
	uint8 best = 0;
	for (uint8 c = C_CLERIC; c <= C_THIEF; ++c) {
		best = MAX<uint8>(best, (uint8)Rules::thac0AtLevel(c, levels.levels[c]));
		if (earlier)
			best = MAX<uint8>(best, (uint8)Rules::thac0AtLevel(c, oldClassLevels[c]));
	}
	thac0.base = best;
}

void SecretCharacter::recalcClassStats() {
	const bool earlier = earlierClassActive();
	uint8 warrior = MAX(levels.levels[C_FIGHTER], levels.levels[C_PALADIN]);
	uint8 ranger = levels.levels[C_RANGER];
	uint8 thief = levels.levels[C_THIEF];
	if (earlier) {
		warrior = MAX(warrior, MAX(oldClassLevels[C_FIGHTER], oldClassLevels[C_PALADIN]));
		ranger = MAX(ranger, oldClassLevels[C_RANGER]);
		thief += oldClassLevels[C_THIEF];
	}
	for (uint8 c = C_CLERIC; c <= C_THIEF; ++c)
		highestLevel = MAX(highestLevel, levels.levels[c]);
	if (warrior > 12 || ranger > 14)
		basePrimaryRoll.attacks = 4;
	else if (warrior > 6 || ranger > 7)
		basePrimaryRoll.attacks = 3;

	computeThac0();
	computeSpellSlots();
	computeSavingThrows();
	if (thief)
		thiefSkills = Rules::computeThiefSkills(race,
			abilities.dexterity.current, thief);

	Common::Array<uint8> usable = levels.levels;
	for (uint8 c = C_CLERIC; c <= C_THIEF; ++c) {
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

void SecretCharacter::convertFromCurse(const Gen2::Gen2Character &curse) {
	name = curse.name;
	name.trim();
	race = curse.race == R_HALF_ORC ? (uint8)R_MONSTER : curse.race;
	gender = curse.gender;
	classType = curse.classType;
	alignment = curse.alignment;
	age = curse.age;
	abilities = curse.abilities;
	const RaceStatMinMax &limits = Rules::getRaceStatMinMaxForRace(race);
	abilities.strength.base = MIN(abilities.strength.base, gender == G_FEMALE
		? limits.strengthMaxFemale : limits.strengthMaxMale);

	thac0 = curse.thac0;
	armorClass = curse.armorClass;
	armorClassRear = curse.armorClassRear;
	hitPoints = curse.hitPoints;
	hitPointsRolled = curse.hitPointsRolled;
	movement = curse.movement;
	experiencePoints = curse.experiencePoints;
	healthStatus = curse.healthStatus;
	enabled = curse.enabled;
	combatSide = curse.combatSide;
	npc = curse.npc;
	modified = curse.modified;
	iconData = curse.iconData;
	iconData.iconSlotId = 0;
	iconDimension = curse.iconDimension;
	strengthBonusAllowed = curse.strengthBonusAllowed;
	randomId = curse.randomId;
	_bonusXpTail[0] = curse.portrait.head;
	_bonusXpTail[1] = curse.portrait.body;

	// These are other spells here.
	for (uint i = 1; i <= curse.spells.knownSpells.size() && i <= 100; ++i) {
		const bool other = i == 36 || i == 56 || i == 63 || i == 90 || i == 96
			|| i == 98 || i == 100;
		spells.knownSpells[i - 1] = other ? 0 : curse.spells.knownSpells[i - 1];
	}
	spellSlots = curse.spellSlots;
	druidSlots = curse.druidSlots;
	savingThrows = curse.savingThrows;
	thiefSkills = curse.thiefSkills;

	for (uint8 c = C_CLERIC; c <= C_THIEF; ++c) {
		levels.levels[c] = curse.levels.levels[c];
		oldClassLevels[c] = curse.oldClassLevels[c];
	}
	highestLevel = curse.highestLevel;
	levelAtChange = curse.levelAtChange;
	attackLevel = curse.attackLevel;
	drainedLevels = curse.drainedLevels;
	drainedHPs = curse.drainedHPs;
	classMask = curse.classMask;
	xpForDefeating = curse.xpForDefeating;
	bonusXpPerHp = curse.bonusXpPerHp;
	saveBonus = curse.saveBonus;
	handsEquipped = curse.handsEquipped;
	basePrimaryRoll = curse.basePrimaryRoll;
	baseSecondaryRoll = curse.baseSecondaryRoll;
	curPrimaryRoll = curse.curPrimaryRoll;
	curSecondaryRoll = curse.curSecondaryRoll;

	const bool earlier = earlierClassActive();
	if (levels.levels[C_RANGER] || (earlier && oldClassLevels[C_RANGER]))
		addEffect(kRangerDamageBonus, 0, 0xFF, false);
	if (levels.levels[C_PALADIN] || (earlier && oldClassLevels[C_PALADIN]))
		addEffect(kProtectionFromEvil, 0, 0xFF, false);
}

void SecretCharacter::finishLoading() {
	if (levels.levels[C_PALADIN]
			|| (oldClassLevels[C_PALADIN] && earlierClassActive()))
		cureDiseaseUses = 1;
	for (int i = 0; i < kAbilityCount; ++i)
		_abilityEffects[i] = abilityEffects(i);
	recalcCombatStats();
	recalcClassStats();
}

bool SecretCharacter::earlierClassActive() const {
	return currentDualClassLevel() > levelAtChange;
}

uint8 SecretCharacter::effectiveLevel(uint8 baseClass) const {
	return levels.levels[baseClass]
		+ (earlierClassActive() ? oldClassLevels[baseClass] : 0);
}

void SecretCharacter::recalcAbility(int index) {
	if (index < 0 || index >= kAbilityCount)
		return;
	_abilityEffects[index] = abilityEffects(index);
	if (index == kAbilityStrength) {
		recalcStrength();
		return;
	}

	Stat *const stats[] = {
		&abilities.strength, &abilities.intelligence, &abilities.wisdom,
		&abilities.dexterity, &abilities.constitution, &abilities.charisma
	};
	const int natural = stats[index]->base;
	int value = natural;
	int limit = 0xFF;
	for (const Items::CharacterItem &item : inventory.items()) {
		if (!item.readied || item.effect3 <= 0x80)
			continue;
		switch (item.effect3 & 0x7F) {
		case kItemDexterity:
			if (index == kAbilityDexterity)
				value += natural <= 6 ? 4 : natural <= 13 ? 2 : 1;
			break;
		case kItemHealth:
			if (index == kAbilityConstitution)
				++value;
			else if (index == kAbilityCharisma)
				--value;
			break;
		case kItemAbilityPlusOne:
			if (item.effect2 == index && natural < 18)
				++value;
			break;
		case kItemClumsiness:
			if (index == kAbilityDexterity)
				value -= 2;
			break;
		case kItemDullness:
			if (index == kAbilityIntelligence)
				limit = MIN(limit, 7);
			break;
		case kItemFeebleness:
			if (index == kAbilityIntelligence)
				limit = 3;
			break;
		default:
			break;
		}
	}

	if (index == kAbilityIntelligence || index == kAbilityWisdom) {
		if (effects.hasEffect(kFeebleminded))
			limit = 3;
	} else if (index == kAbilityCharisma) {
		if (const Effects::Effect *friends = effects.findEffectById(kFriends))
			value += friends->power;
	}
	stats[index]->current = clipByte(MIN(value, limit));
	if (index == kAbilityConstitution)
		recalcConstitution();
}

void SecretCharacter::recalcAbilities() {
	for (int i = 0; i < kAbilityCount; ++i)
		recalcAbility(i);
	recalcCombatStats();
}

bool SecretCharacter::applyStrengthChange(uint8 newStr, uint8 newExtStr,
		uint8 &outEncoded) {
	if (newStr <= abilities.strength.base
			&& (newStr != 18 || abilities.strength.base != 18
				|| newExtStr <= abilities.strException.base))
		return false;
	outEncoded = Effects::strengthEncode(newStr, newExtStr);
	return true;
}

void SecretCharacter::onEffectsChanged() {
	for (int i = 0; i < kAbilityCount; ++i) {
		if (_abilityEffects[i] != abilityEffects(i))
			recalcAbility(i);
	}
	recalcCombatStats();
}

uint8 SecretCharacter::recordRace() const {
	return raceFromRecord(_raceRead) == race ? _raceRead : raceToRecord(race);
}

void SecretCharacter::removeUnconsciousEffect() {
	healthStatus = S_OKAY;
	enabled = true;
}

void SecretCharacter::onReadyItemEffect(Items::CharacterItem *item, bool equipping) {
	if (item->effect3 < 0x80)
		return;

	// Removing the hammer's effect may delete the item, so it is read first.
	const uint8 kind = item->effect3 & 0x7F;
	const uint8 effectId = kind == kItemHammer ? kSpiritualHammer : item->effect2;
	Effects::EffectSystem effectSystem(Effects::g_effectHandler,
		Classic::getEffectHostBridge());
	switch (kind) {
	case kItemGrantsEffect:
		if (equipping)
			addEffect(effectId, 0, 255, true);
		else
			effectSystem.removeEffectById(*this, effects, effectId);
		break;
	case kItemDoublesMageSlots: {
		computeSpellSlots();
		if (equipping)
			break;
		// Forget what no longer fits.
		const Common::Array<Data::Spells::SpellEntry> &entries = Rules::getSpellEntries();
		int count = 0;
		for (uint i = 0; i < spells.memorizedSpells.size(); ++i) {
			const uint8 id = spells.memorizedSpells[i] & 0x7F;
			if (id == 0 || id >= entries.size()
					|| entries[id].spellClass != Data::Spells::SC_MAGICUSER
					|| entries[id].spellLevel != 5)
				continue;
			if (++count > spellSlots.magicUser.levels[4])
				spells.memorizedSpells[i] = 0;
		}
		break;
	}
	case kItemHammer:
		if (!equipping)
			effectSystem.removeEffectById(*this, effects, effectId);
		break;
	default:
		recalcAbilities();
		break;
	}
	recalcCombatStats();
}

uint32 SecretCharacter::abilityEffects(int index) const {
	uint32 value = 0;
	for (const Effects::Effect &effect : effects.effects()) {
		bool counts = false;
		switch (effect.id) {
		case kEnlarged:
		case kStrengthBonus:
		case kGiantStrength:
			counts = index == kAbilityStrength;
			break;
		case kFriends:
			counts = index == kAbilityCharisma;
			break;
		case kFeebleminded:
			counts = index == kAbilityIntelligence || index == kAbilityWisdom;
			break;
		default:
			break;
		}
		if (counts)
			value = value * 31 + effect.id * 256 + effect.power + 1;
	}
	return value;
}

void SecretCharacter::recalcStrength() {
	const uint8 natural = abilities.strength.base;
	const uint8 naturalExc = abilities.strException.base;
	int best = natural;
	int bestExc = naturalExc;
	bool weakened = false;
	auto consider = [&best, &bestExc](int str, int exc) {
		if (str > best || (str == 18 && best == 18 && exc > bestExc)) {
			best = str;
			bestExc = exc;
		}
	};

	for (const Items::CharacterItem &item : inventory.items()) {
		if (!item.readied || item.effect3 <= 0x80)
			continue;
		switch (item.effect3 & 0x7F) {
		case kItemOgreStrength:
			consider(18, 100);
			break;
		case kItemGiantStrength:
			if (item.effect2 == 0)
				consider(18, 100);
			else if (item.effect2 <= 6)
				consider(18 + item.effect2, 0);
			break;
		case kItemAbilityPlusOne:
			if (item.effect2 == kAbilityStrength && natural < 18)
				consider(natural + 1, 0);
			break;
		case kItemFeebleness:
			weakened = true;
			break;
		default:
			break;
		}
	}

	for (const Effects::Effect &effect : effects.effects()) {
		if (effect.id == kStrengthBonus) {
			// The Strength spell adds its roll to the natural value.
			if (natural > 18 || naturalExc >= 100)
				continue;
			const int raised = natural + MAX((effect.power & 0x7F) - 100, 0);
			if (raised <= 18)
				consider(raised, raised == 18 ? naturalExc : 0);
			else if (effectiveLevel(C_FIGHTER) || effectiveLevel(C_PALADIN)
					|| effectiveLevel(C_RANGER))
				consider(18, MIN(naturalExc + (raised - 18) * 10, 100));
			else
				consider(18, 0);
		} else if (effect.id == kEnlarged || effect.id == kGiantStrength) {
			uint8 str = 0;
			uint8 exc = 0;
			Effects::strengthDecode(effect.power, str, exc);
			if (effect.id == kGiantStrength)
				str = 21;
			consider(str, str == 18 ? exc : 0);
		}
	}

	abilities.strength.current = weakened ? 3 : clipByte(best);
	abilities.strException.current = weakened ? 0 : clipByte(best == 18 ? bestExc : 0);
}

void SecretCharacter::recalcConstitution() {
	const int newMax = MAX(hitPointsRolled + constitutionHitPoints(), 1);
	const int change = newMax - hitPoints.max;
	hitPoints.max = clipByte(newMax);
	if (hitPoints.current > 0)
		hitPoints.current = (uint8)CLIP<int>(hitPoints.current + change, 1,
			hitPoints.max);

	const bool regenerates = abilities.constitution.current >= 20;
	if (regenerates && !effects.hasEffect(kRegeneration))
		addEffect(kRegeneration, 60, 255, true);
	else if (!regenerates)
		effects.eraseEffectById(kRegeneration);
}

int SecretCharacter::constitutionHitPoints() const {
	int bonus = 0;
	int classes = 0;
	for (uint8 c = C_CLERIC; c <= C_THIEF; ++c) {
		const uint8 level = levels.levels[c];
		if (!level)
			continue;
		if (level < conLevelCap(c))
			bonus += conBonus(c) * (level + (c == C_RANGER ? 1 : 0));
		else
			bonus += conBonus(c) * (conLevelCap(c) - 1);
		++classes;
	}
	return classes ? bonus / classes : 0;
}

uint8 SecretCharacter::raceFromRecord(uint8 recordRace) {
	static const uint8 kRaces[] = {
		R_MONSTER, R_ELF, R_HALF_ELF, R_DWARF, R_GNOME, R_HALFLING, R_HUMAN
	};
	return recordRace < ARRAYSIZE(kRaces) ? kRaces[recordRace] : (uint8)R_MONSTER;
}

uint8 SecretCharacter::raceToRecord(uint8 race) {
	for (uint8 r = 1; r < 7; ++r) {
		if (raceFromRecord(r) == race)
			return r;
	}
	return 7;
}

void SecretCharacter::learnSpellsWithSlots(Data::Spells::SpellClass spellClass,
		const SpellSlots &slots) {
	const Common::Array<Data::Spells::SpellEntry> &entries = Rules::getSpellEntries();
	for (uint8 m = 1; m < entries.size(); ++m) {
		if (entries[m].spellClass == spellClass && slots.at(entries[m].spellLevel))
			learnSpell(m);
	}
}

int SecretCharacter::conBonus(uint8 baseClass) const {
	const uint8 con = abilities.constitution.current;
	int bonus = Rules::conHPModifier(con);
	if (baseClass == C_FIGHTER || baseClass == C_RANGER || baseClass == C_PALADIN) {
		if (con >= 24)
			bonus += 5;
		else if (con >= 21)
			bonus += 4;
		else if (con >= 19)
			bonus += 3;
		else if (con >= 17)
			bonus += con - 16;
	}
	return bonus;
}

int8 SecretCharacter::dexArmorAdjustment() const {
	const uint8 dex = abilities.dexterity.current;
	if (dex <= 3)
		return dex ? -4 : 0;
	if (dex <= 6)
		return (int8)(dex - 7);
	if (dex <= 14)
		return 0;
	if (dex <= 18)
		return (int8)(dex - 14);
	if (dex <= 20)
		return 4;
	return dex <= 23 ? 5 : 6;
}

void SecretCharacter::applyWeapon() {
	using namespace Goldbox::Data::Items;

	const CharacterItem *weapon = equippedItems.slots[(int)Slot::S_MAIN_HAND];
	int toHit = thac0.current;
	int damage = curPrimaryRoll.action.modifier;
	if (!weapon) {
		thac0.current = clipByte(toHit + getStrengthBonus());
		curPrimaryRoll.action.modifier = clipSByte(damage + getMeleeDamageBonus());
		return;
	}

	const ItemProperty &prop = weapon->prop();
	damage = prop.dmgSmallMed.bonus;
	if (prop.missileType & kWeaponUsesDexterity)
		toHit += getDexSpeedBonus();
	if (prop.missileType & kWeaponUsesStrength) {
		toHit += getStrengthBonus();
		damage += getMeleeDamageBonus();
	}
	int plus = (int8)weapon->bonus;
	const CharacterItem *bolts = equippedItems.slots[(int)Slot::S_BOLT];
	const CharacterItem *arrows = equippedItems.slots[(int)Slot::S_ARROW];
	if ((prop.missileType & kWeaponUsesBolts) && bolts)
		plus += (int8)bolts->bonus;
	if ((prop.missileType & kWeaponUsesArrows) && arrows)
		plus += (int8)arrows->bonus;
	damage += plus;
	const uint8 type = weapon->typeIndex;
	if ((type >= 22 && type <= 26) || type == 18 || type == 19)
		++plus;
	thac0.current = clipByte(toHit + plus);
	curPrimaryRoll.action.modifier = clipSByte(damage);
	curPrimaryRoll.action.roll.diceNum = prop.dmgSmallMed.dices;
	curPrimaryRoll.action.roll.diceSides = prop.dmgSmallMed.sides;
}

void SecretCharacter::recalcArmorClass() {
	using namespace Goldbox::Data::Items;

	int armor = armorClass.base;
	int shield = 0;
	int misc = 0;
	int ring = 0;
	bool magicArmor = false;
	for (const CharacterItem &item : inventory.items()) {
		const ItemProperty &prop = item.prop();
		if (!item.readied || !(prop.protect & 0x80))
			continue;
		const int plus = (int8)item.bonus;
		const int protection = prop.protect & 0x7F;
		if (prop.slotID == (uint8)Slot::S_OFF_HAND) {
			shield = protection + plus;
		} else if (protection == 0) {
			if (prop.slotID == (uint8)Slot::S_RING1)
				ring = MAX(ring, plus);
			else
				misc += plus;
			saveBonus += item.saveBonus;
		} else if (protection + plus > armor) {
			armor = protection + plus;
			if (plus > 0 && prop.slotID == (uint8)Slot::S_BODY_ARMOR)
				magicArmor = true;
		}
	}
	if (magicArmor)
		ring = 0;
	armorClassRear = clipByte(armor + misc + ring - 2);
	armorClass.current = clipByte(armor + misc + ring + shield + dexArmorAdjustment());
}

void SecretCharacter::recalcMovement() {
	movement.resetToBase();
	for (const Items::CharacterItem &item : inventory.items()) {
		if (!item.readied || item.prop().slotID != (uint8)Items::Slot::S_BODY_ARMOR)
			continue;
		if (item.weight <= 150)
			movement.current = movement.base;
		else
			movement.current = item.weight < 400 ? 9 : 6;
		if (item.bonus && movement.current <= 9)
			movement.current += 3;
	}
	setMovement();
	if (effects.hasEffect(kHasted))
		movement.current *= 2;
	if (effects.hasEffect(kSlowed))
		movement.current /= 2;
	if (effects.hasEffect(kDoubleMovement))
		movement.current *= 2;
}

void SecretCharacter::rollHitPoints(uint8 mask, int divisor) {
	// The better of two rolls, of one die after the first level. At or over
	// the level cap a fixed gain replaces the sum, as in the original.
	int rolled = 0;
	int bonus = 0;
	for (uint8 c = C_CLERIC; c <= C_THIEF; ++c) {
		const uint8 level = levels.levels[c];
		if (!level || !(mask & classBit(c)))
			continue;
		if (level < conLevelCap(c)) {
			const DiceRoll &dice = Rules::getHPRoll(c);
			const int count = level > 1 ? 1 : dice.diceNum;
			const int first = VmInterface::rollDice(count, dice.diceSides);
			const int second = VmInterface::rollDice(count, dice.diceSides);
			rolled += MAX(first, second);
			bonus += count * conBonus(c);
		} else if (c == C_FIGHTER || c == C_PALADIN) {
			rolled = 3;
		} else {
			rolled = c == C_MAGICUSER ? 1 : 2;
		}
	}
	rolled = MAX(rolled / divisor, 1);
	const int damage = hitPoints.max - hitPoints.current;
	hitPointsRolled = clipByte(hitPointsRolled + rolled);
	hitPoints.max = clipByte(MAX(hitPoints.max + rolled + bonus / divisor, 1));
	hitPoints.current = clipByte(hitPoints.max - damage);
}

void SecretCharacter::setDefaultIcon() {
	const bool tall = iconData.bodyType == 2;
	if (gender == G_FEMALE)
		iconData.iconHead = tall ? 9 : 7;
	else
		iconData.iconHead = tall ? 5 : 0;
	if (levels.levels[C_CLERIC])
		iconData.iconBody = 23;
	else if (levels.levels[C_RANGER])
		iconData.iconBody = 1;
	else if (levels.levels[C_PALADIN] || levels.levels[C_FIGHTER])
		iconData.iconBody = 24;
	else if (levels.levels[C_MAGICUSER])
		iconData.iconBody = 29;
	else
		iconData.iconBody = 5;
}

void SecretCharacter::trainAutomatically() {
	const int classCount = MAX<int>(countActiveBaseClasses(), 1);
	for (;;) {
		uint8 ready = 0;
		for (uint8 c = C_CLERIC; c <= C_THIEF; ++c) {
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

		for (uint8 c = C_CLERIC; c <= C_THIEF; ++c) {
			if (ready & classBit(c))
				++levels.levels[c];
		}
		recalcClassStats();

		const uint8 *gained = nullptr;
		uint count = 0;
		switch (levels.levels[C_MAGICUSER]) {
		case 6:
			gained = kMageSpells6;
			count = ARRAYSIZE(kMageSpells6);
			break;
		case 7:
			gained = kMageSpells7;
			count = ARRAYSIZE(kMageSpells7);
			break;
		case 8:
			gained = kMageSpells8;
			count = ARRAYSIZE(kMageSpells8);
			break;
		case 9:
			gained = kMageSpells9;
			count = ARRAYSIZE(kMageSpells9);
			break;
		default:
			break;
		}
		for (uint i = 0; i < count; ++i)
			learnSpell(gained[i]);

		if (highestLevel > levelAtChange)
			rollHitPoints(ready, classCount);
	}
}

} // namespace Secret
} // namespace Goldbox
