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

#ifndef GOLDBOX_CURSE_DATA_CURSE_RULES_PROVIDER_H
#define GOLDBOX_CURSE_DATA_CURSE_RULES_PROVIDER_H

#include "goldbox/data/rules/rules.h"

namespace Goldbox {
namespace Curse {

/**
 * Curse of the Azure Bonds rules (DOS v1.3). Levels run to 12, paladins and
 * rangers are playable and spells go to level 5.
 */
class CurseRulesProvider : public Data::Rules::RulesProvider {
public:
	static const uint8 kMaxLevel = 12;
	static const uint8 kSpellCount = 100;

	/** The last level of a class that still adds the Constitution bonus. */
	uint8 constitutionBonusLevelCap(uint8 baseClassIndex) const override;

	bool isClassAllowed(uint8 race, uint8 classId) const override;
	bool isAlignmentAllowed(uint8 classId, uint8 alignmentId) const override;
	int thac0AtLevel(uint8 classId, uint8 level) const override;
	const Data::Rules::AgeDefEntry &getAgeDef(uint8 race, uint8 baseClassIndex) const override;
	const Data::Rules::ClassAlignmentDef *getAlignmentTable() const override;
	const Data::Rules::RaceClassDef *getRaceClassTable() const override;
	const Data::Rules::thac0Bases *getThac0Table() const override;
	const Common::Array< Common::Array<Data::Rules::AgeDefEntry> > &getAgeDefs() const override;
	const Common::Array<Data::Spells::SpellEntry> &getSpellEntries() const override;
	const Data::DiceRoll &getInitGoldRoll(uint8 baseClassIndex) const override;
	const Data::DiceRoll &getHPRoll(uint8 baseClassIndex) const override;
	int8 conHPModifier(uint8 constitution) const override;
	const Data::AgeCategories &getAgeCategoriesForRace(uint8 race) const override;
	const Common::Array<Data::AgeingEffects> &getStatAgeingEffects() const override;
	const Data::RaceStatMinMax &getRaceStatMinMaxForRace(uint8 race) const override;
	const Data::ClassMinStats &getClassMinStats(uint8 classId) const override;
	uint8 classEnumCount() const override;
	uint8 alignmentEnumCount() const override;
	/** The base chances at a thief level (1..12). */
	const Data::ThiefSkills &getThiefSkillsForLevel(uint8 level) const override;
	Data::ThiefSkills computeThiefSkills(uint8 race, uint8 dexterity, uint8 thiefLevel) const override;
	uint8 classItemLimitBit(uint8 baseClassIndex) const override;
	const Data::SavingThrows &savingThrowsAt(uint8 baseClassIndex, uint8 level) const override;
	/**
	 * The spell slots a class gains on reaching level row + 2, as Curse
	 * stores them; a character adds them up for its level.
	 */
	const Data::SpellSlots &getSpellSlotsForClassAtRow(uint8 baseClassIndex, uint8 row) const override;
	/** The experience a class needs to leave this level. */
	int32 xpForClassAtLevel(uint8 baseClassIndex, uint8 level) const override;
	uint8 forcedBaseIndexForMulticlass(uint8 classId) const override;
	bool isTrainingLimited(uint8 race, uint8 baseClassIndex, uint8 level,
			uint8 strength, uint8 intelligence) const override;
	uint8 getBlurEffectId() const override;
	uint8 getEndlessRegenEffectId() const override;

	static CurseRulesProvider &instance();
};

} // namespace Curse
} // namespace Goldbox

#endif // GOLDBOX_CURSE_DATA_CURSE_RULES_PROVIDER_H
