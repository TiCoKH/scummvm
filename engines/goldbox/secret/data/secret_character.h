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


#ifndef GOLDBOX_SECRET_DATA_SECRET_CHARACTER_H
#define GOLDBOX_SECRET_DATA_SECRET_CHARACTER_H

#include "goldbox/gen2/gen2_character.h"

namespace Goldbox {
namespace Secret {

/**
 * A Silver Blades character: the 0x1B7-byte record of the .SAV, .WHO and
 * MON*CHA files. Fields the shared character has no place for are kept here,
 * so a record writes back as it was read.
 */
class SecretCharacter : public Gen2::Gen2Character {
public:
	static const uint32 kRecordSize = 0x1B7;
	static const uint kMemorizedSize = 75;
	static const uint kKnownSize = 117;

	SecretCharacter();

	void load(Common::SeekableReadStream &stream) override;
	void save(Common::WriteStream &stream) override;
	void load(Common::SeekableReadStream &stream,
			const Data::RecordLayout &layout) override;
	void save(Common::WriteStream &stream,
			const Data::RecordLayout &layout) override;
	Data::ADnDCharacter *clone() const override { return new SecretCharacter(*this); }

	/** Load a whole record file; false for another size or a short read. */
	bool loadFile(Common::SeekableReadStream &stream);

	/** HasThrowableWeapon: one more item type can be thrown. */
	bool isEquippedRangedWeapon() const override;
	/** RecalcStats. */
	void recalcCombatStats() override;
	void initializeNewCharacter() override;
	/** The age CreateCharacterMenu sets; a cleric/thief gets none. */
	void rollInitialAge() override;
	/** ConHpBonus: the bonus of each class below its level cap. */
	int8 getConHPModifier() const override;
	/** RecalcSpellLists: slots by class level, and the spells they make known. */
	void computeSpellSlots() override;
	void applyCreationRace() override;
	void applyCreationClass() override;
	/** One pass of CreateCharacterMenu's stat loop, auto training included. */
	void rollCreation() override;
	void finishCreation() override;
	/** ModifyCharacterMenu: starting experience and never changed class. */
	bool canBeModified() const override;
	/** Raise or lower an ability (0 Strength .. 5 Charisma) by one. */
	void modifyAbility(int index, int change);
	void modifyHitPoints(int change);
	/** Keep the changes: spell slots, rolled hit points, natural abilities. */
	void finishModification();
	/** HpMinimum and HpMaximum: what the classes' dice can give. */
	uint8 minimumHitPoints() const;
	uint8 maximumHitPoints() const;
	/** The icon editor starts from the icon the character has. */
	void prepareIcon() override {}
	void computeSavingThrows() override;
	void computeThac0() override;
	/** RecalcClassStats after a level change. */
	void recalcClassStats();
	/**
	 * ConvertPoolRecord: a Curse character's record, without its items or
	 * money. Its effects file is added afterwards.
	 */
	void convertFromCurse(const Gen2::Gen2Character &curse);
	/** What LoadChar does after reading the record, its items and effects. */
	void finishLoading();
	/** EarlierClassActive: the levels of the class given up count again. */
	bool earlierClassActive() const;
	/** A class's level, with the levels given up when they count again. */
	uint8 effectiveLevel(uint8 baseClass) const;
	/** RecalcAbility: 0 Strength .. 5 Charisma from items and effects. */
	void recalcAbility(int index);
	void recalcAbilities();
	/** AdjustForNewStrength: whether newStr beats the natural Strength. */
	bool applyStrengthChange(uint8 newStr, uint8 newExtStr,
			uint8 &outEncoded) override;
	/** Recalculates the abilities whose effects changed, then the stats. */
	void onEffectsChanged() override;
	/** The race number of the original's record; 0 is a tribble. */
	uint8 recordRace() const;

	/** The original's race numbers against RaceADnD. */
	static uint8 raceFromRecord(uint8 recordRace);
	static uint8 raceToRecord(uint8 race);

	uint8 magicResistance = 0;
	uint8 targetFlags = 0;
	uint32 equippedOffsets[13] = {};

protected:
	/** RestoreHitPoints wakes the unconscious outside combat. */
	void removeUnconsciousEffect() override;
	/** ToggleItemEffect. */
	void onReadyItemEffect(Data::Items::CharacterItem *item,
			bool equipping) override;

private:
	/** A value that changes with the effects an ability depends on. */
	uint32 abilityEffects(int index) const;
	void recalcStrength();
	void recalcConstitution();
	/** The Constitution bonus over all levels, shared by the classes. */
	int constitutionHitPoints() const;
	/** Make the class's spells of every level with a slot known. */
	void learnSpellsWithSlots(Data::Spells::SpellClass spellClass,
			const Data::SpellSlots &slots);
	/** ConHpBonus of one class. */
	int conBonus(uint8 baseClass) const;
	/** DexterityArmorAdjustment. */
	int8 dexArmorAdjustment() const;
	/** WeaponAdjust, or the bare hands' Strength bonuses. */
	void applyWeapon();
	/** AddItemArmorAdjust of every readied item. */
	void recalcArmorClass();
	/** RecalcMovement. */
	void recalcMovement();
	/** RollFirstLevelHp for the classes in mask. */
	void rollHitPoints(uint8 mask, int divisor);
	/** SetDefaultIcon. */
	void setDefaultIcon();
	/** TrainingMenu in automatic mode, until no class is ready. */
	void trainAutomatically();

	// Bytes kept as read: the name field, pointers and spare bytes.
	uint8 _nameField[16] = {};
	Common::String _nameRead;
	uint8 _raceRead = 0;
	uint32 _abilityEffects[6] = {};
	uint8 _thiefSkillsLead = 0;
	uint32 _effectsAddr = 0;
	uint8 _formerClass[2] = {};
	uint8 _spareSlots[Data::kMaxSpellLevel] = {};
	uint8 _bonusXpTail[2] = {};
	uint8 _targetFlagsTail = 0;
	uint32 _nextAddr = 0;
	uint32 _combatAddr = 0;
	uint8 _enabledRaw = 0;
	uint8 _quickfightRaw = 0;
};

} // namespace Secret
} // namespace Goldbox

#endif // GOLDBOX_SECRET_DATA_SECRET_CHARACTER_H
