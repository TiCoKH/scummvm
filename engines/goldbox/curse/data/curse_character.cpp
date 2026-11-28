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
#include "goldbox/data/record_io.h"
#include "goldbox/data/rules/rules.h"
#include "goldbox/engine.h"
#include "goldbox/gfx/backend/gfx_backend.h"

namespace Goldbox {
namespace Curse {

using namespace Goldbox::Data;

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
		druidSlots[i] = in.readByte();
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
		out.writeByte(druidSlots[i]);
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
	// The table figure per class held; fighters, paladins and rangers get
	// +1 over 16 and +1 more over 17.
	const uint8 con = abilities.constitution.current;
	int perClass = Rules::conHPModifier(con);
	if (levels.levels[C_FIGHTER] || levels.levels[C_PALADIN] || levels.levels[C_RANGER])
		perClass += (con >= 17 ? 1 : 0) + (con >= 18 ? 1 : 0);
	int total = 0;
	for (uint8 c = 0; c < BASE_CLASS_NUM; ++c) {
		if (levels.levels[c])
			total += perClass;
	}
	return (int8)CLIP(total, -128, 127);
}

void CurseCharacter::computeSpellSlots() {
	// A new cleric or magic-user starts with one first-level spell.
	if (levels.levels[C_CLERIC])
		spellSlots.cleric.levels[0] = 1;
	if (levels.levels[C_MAGICUSER])
		spellSlots.magicUser.levels[0] = 1;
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

void CurseCharacter::addClericBonusSpells() {
	// Curse's Wisdom bonus spells come with spell memorizing.
}

void CurseCharacter::clearMemorizedSpellState() {
	for (uint i = 0; i < spells.memorizedSpells.size(); ++i) {
		if (spells.memorizedSpells[i] > 0x7F)
			spells.memorizedSpells[i] = 0;
	}
	spellRegainRate = 0;
	inventory.clearMemorizedSpellFlagsOnEligibleItems();
}

} // namespace Curse
} // namespace Goldbox
