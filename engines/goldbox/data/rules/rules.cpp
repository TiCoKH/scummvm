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
 */

// Free-function forwarders to the currently active RulesProvider. This keeps
// existing call sites (Goldbox::Data::Rules::xxx(...)) working unchanged
// while the actual ruleset tables/logic live behind a per-game provider
// (see PoolradRulesProvider), mirroring how Combat::TilePropertyProvider is
// injected per game.

#include "goldbox/data/rules/rules.h"
#include "goldbox/engine.h"

namespace Goldbox {
namespace Data {
namespace Rules {

namespace {
RulesProvider *g_rulesProvider = nullptr;
}

// Defaults shared by the first-generation games; they use the tables only.

uint8 RulesProvider::computeItemLimitMask(const Common::Array<uint8> &levels) const {
	uint8 mask = 0;
	const uint sz = MIN<uint>(levels.size(), BASE_CLASS_NUM);
	for (uint i = 0; i < sz; ++i) {
		if (levels[i] > 0)
			mask |= classItemLimitBit(i);
	}
	return mask;
}

uint8 RulesProvider::maxSpellLevel() const {
	return 5;
}

uint8 RulesProvider::forcedBaseIndexForMulticlass(uint8 classId) const {
	// Map select multiclasses to a single base index for age calculation rules.
	// - Cleric-based combos -> Cleric
	// - Fighter/Magic-User (and with Thief) -> Magic-User
	// - Fighter/Thief -> Fighter
	switch (classId) {
	case C_CLERIC_FIGHTER:
	case C_CLERIC_FIGHTER_MAGICUSER:
	case C_CLERIC_MAGICUSER:
	case C_CLERIC_THIEF:
		return (uint8)C_CLERIC;
	case C_FIGHTER_MAGICUSER:
	case C_FIGHTER_MAGICUSER_THIEF:
	case C_MAGICUSER_THIEF:
		return (uint8)C_MAGICUSER;
	case C_FIGHTER_THIEF:
		return (uint8)C_FIGHTER;
	default:
		break;
	}
	return 0xFF;
}

// Constitution adjustment: the table figure per class held, plus +1 over 16
// and +1 more over 17 for a single-class fighter.
int RulesProvider::trainingConHpAdjustment(uint8 classType, uint8 con,
		uint8 heldCount) const {
	int adj = conHPModifier(con) * heldCount;
	if (classType == Goldbox::Data::C_FIGHTER)
		adj += (con > 16 ? 1 : 0) + (con > 17 ? 1 : 0);
	return adj;
}

uint8 RulesProvider::constitutionBonusLevelCap(uint8 baseClassIndex) const {
	(void)baseClassIndex;
	return 0xFF;
}

uint16 RulesProvider::rollInitialGold(const LevelData &levels) const {
	if (!Goldbox::g_engine)
		return 0;

	int totalGold = 0;
	int classCount = 0;
	for (uint8 base = 0; base < BASE_CLASS_NUM; ++base) {
		if (levels[static_cast<ClassADnD>(base)] == 0)
			continue;
		const DiceRoll &dr = getInitGoldRoll(base);
		totalGold += Goldbox::g_engine->rollDice(dr.diceNum, dr.diceSides) + 1;
		++classCount;
	}

	// Average across classes (truncate), scaled by 10 to match legacy gold units.
	return (classCount > 0) ? static_cast<uint16>((totalGold / classCount) * 10) : 0;
}

void RulesProvider::applyStatMinMax(uint8 race, uint8 gender, uint8 classType,
		const LevelData &levels, AbilityScores &abilities) const {
	// Not applied to monster race per requirement.
	if (race == R_MONSTER)
		return;

	const RaceStatMinMax &mm = getRaceStatMinMaxForRace(race);
	const bool isFemale = (gender == G_FEMALE);
	const uint8 strMin = isFemale ? mm.strengthMinFemale : mm.strengthMinMale;
	const uint8 strMax = isFemale ? mm.strengthMaxFemale : mm.strengthMaxMale;
	const uint8 extStrMax = isFemale ? mm.extStrengthMaxFemale : mm.extStrengthMaxMale;

	auto clampStatCur = [](Stat &s, uint8 minV, uint8 maxV) {
		if (s.current < minV) s.current = minV;
		if (s.current > maxV) s.current = maxV;
	};

	clampStatCur(abilities.strength, strMin, strMax);
	clampStatCur(abilities.intelligence, mm.intelligenceMin, mm.intelligenceMax);
	clampStatCur(abilities.wisdom, mm.wisdomMin, mm.wisdomMax);
	clampStatCur(abilities.dexterity, mm.dexterityMin, mm.dexterityMax);
	clampStatCur(abilities.constitution, mm.constitutionMin, mm.constitutionMax);
	clampStatCur(abilities.charisma, mm.charismaMin, mm.charismaMax);

	// After race bounds, enforce class minimum stats if below thresholds.
	const ClassMinStats &cms = getClassMinStats(classType);
	if (abilities.strength.current < cms.strength)
		abilities.strength.current = cms.strength;

	// Exceptional Strength rule: applicable if fighter level > 0 (any combination)
	// and Strength is at its 18 cap.
	const bool hasFighterLevel = levels[C_FIGHTER] > 0;
	if (hasFighterLevel && abilities.strength.current >= 18) {
		abilities.strException.current =
				Goldbox::g_engine ? (uint8)Goldbox::g_engine->rollDice(1, 100) : 0;
	} else {
		abilities.strException.current = 0;
	}
	// Clamp Exceptional Strength to gender/race maximum.
	if (abilities.strException.current > extStrMax)
		abilities.strException.current = extStrMax;

	if (abilities.intelligence.current < cms.intelligence)
		abilities.intelligence.current = cms.intelligence;
	if (abilities.wisdom.current < cms.wisdom)
		abilities.wisdom.current = cms.wisdom;
	if (abilities.dexterity.current < cms.dexterity)
		abilities.dexterity.current = cms.dexterity;
	if (abilities.constitution.current < cms.constitution)
		abilities.constitution.current = cms.constitution;
	if (abilities.charisma.current < cms.charisma)
		abilities.charisma.current = cms.charisma;
}

RulesProvider &getRulesProvider() {
	if (!g_rulesProvider)
		error("Goldbox::Data::Rules: no RulesProvider registered");
	return *g_rulesProvider;
}

void setRulesProvider(RulesProvider *provider) {
	g_rulesProvider = provider;
}

bool isClassAllowed(uint8 race, uint8 classId) {
	return getRulesProvider().isClassAllowed(race, classId);
}

bool isAlignmentAllowed(uint8 classId, uint8 alignmentId) {
	return getRulesProvider().isAlignmentAllowed(classId, alignmentId);
}

int thac0AtLevel(uint8 classId, uint8 level) {
	return getRulesProvider().thac0AtLevel(classId, level);
}

const AgeDefEntry &getAgeDef(uint8 race, uint8 baseClassIndex) {
	return getRulesProvider().getAgeDef(race, baseClassIndex);
}

const ClassAlignmentDef *getAlignmentTable() {
	return getRulesProvider().getAlignmentTable();
}

const RaceClassDef *getRaceClassTable() {
	return getRulesProvider().getRaceClassTable();
}

const thac0Bases *getThac0Table() {
	return getRulesProvider().getThac0Table();
}

const Common::Array< Common::Array<AgeDefEntry> > &getAgeDefs() {
	return getRulesProvider().getAgeDefs();
}

const Common::Array<Spells::SpellEntry> &getSpellEntries() {
	return getRulesProvider().getSpellEntries();
}

const DiceRoll &getInitGoldRoll(uint8 baseClassIndex) {
	return getRulesProvider().getInitGoldRoll(baseClassIndex);
}

const DiceRoll &getHPRoll(uint8 baseClassIndex) {
	return getRulesProvider().getHPRoll(baseClassIndex);
}

int8 conHPModifier(uint8 constitution) {
	return getRulesProvider().conHPModifier(constitution);
}

const AgeCategories &getAgeCategoriesForRace(uint8 race) {
	return getRulesProvider().getAgeCategoriesForRace(race);
}

const Common::Array<AgeingEffects> &getStatAgeingEffects() {
	return getRulesProvider().getStatAgeingEffects();
}

const RaceStatMinMax &getRaceStatMinMaxForRace(uint8 race) {
	return getRulesProvider().getRaceStatMinMaxForRace(race);
}

const ClassMinStats &getClassMinStats(uint8 classId) {
	return getRulesProvider().getClassMinStats(classId);
}

uint8 classEnumCount() {
	return getRulesProvider().classEnumCount();
}

uint8 alignmentEnumCount() {
	return getRulesProvider().alignmentEnumCount();
}

const ThiefSkills &getThiefSkillsForLevel(uint8 level) {
	return getRulesProvider().getThiefSkillsForLevel(level);
}

ThiefSkills computeThiefSkills(uint8 race, uint8 dexterity, uint8 thiefLevel) {
	return getRulesProvider().computeThiefSkills(race, dexterity, thiefLevel);
}

uint8 classItemLimitBit(uint8 baseClassIndex) {
	return getRulesProvider().classItemLimitBit(baseClassIndex);
}

uint8 computeItemLimitMask(const Common::Array<uint8> &levels) {
	return getRulesProvider().computeItemLimitMask(levels);
}

const SavingThrows &savingThrowsAt(uint8 baseClassIndex, uint8 level) {
	return getRulesProvider().savingThrowsAt(baseClassIndex, level);
}

const SpellSlots &getSpellSlotsForClassAtRow(uint8 baseClassIndex, uint8 row) {
	return getRulesProvider().getSpellSlotsForClassAtRow(baseClassIndex, row);
}

bool isTrainingLimited(uint8 race, uint8 baseClassIndex, uint8 level,
		uint8 strength, uint8 intelligence) {
	return getRulesProvider().isTrainingLimited(race, baseClassIndex, level,
		strength, intelligence);
}

int trainingConHpAdjustment(uint8 classType, uint8 constitution, uint8 heldCount) {
	return getRulesProvider().trainingConHpAdjustment(classType, constitution, heldCount);
}

uint8 constitutionBonusLevelCap(uint8 baseClassIndex) {
	return getRulesProvider().constitutionBonusLevelCap(baseClassIndex);
}

uint8 maxSpellLevel() {
	return getRulesProvider().maxSpellLevel();
}

int32 xpForClassAtLevel(uint8 baseClassIndex, uint8 level) {
	return getRulesProvider().xpForClassAtLevel(baseClassIndex, level);
}

uint8 forcedBaseIndexForMulticlass(uint8 classId) {
	return getRulesProvider().forcedBaseIndexForMulticlass(classId);
}

uint16 rollInitialGold(const LevelData &levels) {
	return getRulesProvider().rollInitialGold(levels);
}

void applyStatMinMax(uint8 race, uint8 gender, uint8 classType,
		const LevelData &levels, AbilityScores &abilities) {
	getRulesProvider().applyStatMinMax(race, gender, classType, levels, abilities);
}

uint8 getBlurEffectId() {
	return getRulesProvider().getBlurEffectId();
}

uint8 getEndlessRegenEffectId() {
	return getRulesProvider().getEndlessRegenEffectId();
}

} // namespace Rules
} // namespace Data
} // namespace Goldbox
