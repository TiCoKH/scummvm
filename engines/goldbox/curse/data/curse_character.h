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

#ifndef GOLDBOX_CURSE_DATA_CURSE_CHARACTER_H
#define GOLDBOX_CURSE_DATA_CURSE_CHARACTER_H

#include "goldbox/data/adnd_character.h"
#include "goldbox/data/items/base_items.h"

namespace Goldbox {
namespace Curse {

/**
 * A Curse character: the 0x1A6-byte record of the .SAV, .GUY and MON*CHA
 * files. Fields the shared character has no place for are kept here, so a
 * record writes back as it was read.
 */
class CurseCharacter : public Data::ADnDCharacter {
public:
	static const uint32 kRecordSize = 0x1A6;
	static const uint kMemorizedSize = 84;
	static const uint kKnownSize = 100;

	CurseCharacter();

	void load(Common::SeekableReadStream &stream) override;
	void save(Common::WriteStream &stream) override;
	void load(Common::SeekableReadStream &stream,
			const Data::RecordLayout &layout) override;
	void save(Common::WriteStream &stream,
			const Data::RecordLayout &layout) override;
	Data::ADnDCharacter *clone() const override { return new CurseCharacter(*this); }

	/** Load a whole record file; false for another size or a short read. */
	bool loadFile(Common::SeekableReadStream &stream);

	void initializeNewCharacter() override;
	/** ConHpBonus: the bonus of each class below its level cap. */
	int8 getConHPModifier() const override;
	/** RecalcSpellSlots: slots by class level, and the spells they make known. */
	void computeSpellSlots() override;
	void applyCreationRace() override;
	void applyCreationClass() override;
	/** One pass of CreateCharacterMenu's stat loop, auto training included. */
	void rollCreation() override;
	void finishCreation() override;
	void computeSavingThrows() override;
	void computeThac0() override;
	void addClericBonusSpells() override;
	void clearMemorizedSpellState() override;
	void addEffect(uint8 type, uint16 durationMin, uint8 power, bool immediate) override;

	/**
	 * SaveLoad.LoadChar's ConvertPoolRecord: a Pool character's record,
	 * without its items, effects or money; it gets 300 platinum.
	 */
	void convertFromPool(const Data::ADnDCharacter &pool);
	/** TrainingMenu in automatic mode, as importing a Hillsfar character does. */
	void trainImported() { trainAutomatically(); }
	/** RecalcStats and RecalcClassStats, the end of loading an imported character. */
	void finishImport();

	const char *getRaceName() const override { return "RaceName"; }
	const char *getClassName() const override { return "ClassName"; }
	const char *getGenderName() const override { return "GenderName"; }
	const char *getAlignmentName() const override { return "AlignmentName"; }
	const char *getStatusName() const override { return "StatusName"; }

	// Curse's own fields.
	int8 levelAtChange = 0;           ///< Highest level when the class changed
	uint8 oldClassLevels[8] = {};     ///< Levels of the class given up
	uint8 afterEffects = 0;
	uint8 randomId = 0;               ///< Tells same-named characters apart
	uint8 classMask = 0;              ///< Item classes the character may use
	uint8 druidSlots[5] = {};         ///< The ranger's druid spell slots
	uint8 creatureTypeFlags = 0;
	uint8 cureDiseaseUses = 0;
	uint8 scriptFlags[3] = {};
	uint32 equippedOffsets[13] = {};

protected:
	uint8 getReadyAllowedClassMask() const override { return classMask; }

private:
	/** RollFirstLevelHp: hit points of a level in each class of mask. */
	uint8 rollClassHitPoints(uint8 mask) const;
	/** RecalcClassStats after a level change. */
	void recalcClassStats();
	/** TrainingMenu in automatic mode, until no class is ready. */
	void trainAutomatically();
	void learnSpell(uint8 spellId);

	// Bytes kept as read: the name field, pointers and spare bytes.
	uint8 _nameField[16] = {};
	Common::String _nameRead;
	uint32 _effectsAddr = 0;
	uint8 _reserved[2] = {};
	uint32 _nextAddr = 0;
	uint32 _combatAddr = 0;
	uint8 _enabledRaw = 0;
	uint8 _quickfightRaw = 0;
};

} // namespace Curse
} // namespace Goldbox

#endif // GOLDBOX_CURSE_DATA_CURSE_CHARACTER_H
