#include <cxxtest/TestSuite.h>

#include "goldbox/curse/data/curse_character.h"
#include "goldbox/curse/data/curse_rules_provider.h"
#include "goldbox/data/rules/rules.h"
#include "goldbox/data/rules/rules_types.h"
#include "goldbox/poolrad/data/poolrad_character.h"
#include "goldbox/poolrad/data/poolrad_rules_provider.h"
#include "goldbox/secret/data/secret_character.h"
#include "goldbox/secret/data/secret_rules_provider.h"
#include "goldbox/classic/training_rules.h"

using namespace Goldbox::Data;
using Goldbox::Classic::TrainingRules;
using Goldbox::Poolrad::Data::PoolradCharacter;

namespace {

/** Every die shows its highest or its lowest side. */
class FixedDice : public TrainingRules::RngSource {
public:
	explicit FixedDice(bool high) : _high(high) {}
	int rollDice(int number, int sides) override {
		return _high ? number * sides : number;
	}

private:
	bool _high;
};

} // namespace

class GoldboxTrainingRulesTestSuite : public CxxTest::TestSuite {
public:
	void setUp() {
		Rules::setRulesProvider(&Goldbox::Poolrad::PoolradRulesProvider::instance());
	}

	void tearDown() {
		Rules::setRulesProvider(nullptr);
	}

	void test_race_limits() {
		// The level at which each race stops, for Strength below 17, 17 and 18.
		static const struct {
			uint8 race;
			uint8 baseClass;
			uint8 stop[3];
		} kLimits[] = {
			{ R_DWARF, C_FIGHTER, { 7, 8, 0 } },
			{ R_ELF, C_FIGHTER, { 5, 6, 7 } },
			{ R_GNOME, C_FIGHTER, { 5, 5, 6 } },
			{ R_HALF_ELF, C_FIGHTER, { 6, 7, 8 } },
			{ R_HALF_ELF, C_CLERIC, { 5, 5, 5 } },
			{ R_HALFLING, C_FIGHTER, { 4, 5, 6 } },
			{ R_HUMAN, C_FIGHTER, { 0, 0, 0 } },
			{ R_ELF, C_MAGICUSER, { 0, 0, 0 } },
			{ R_HALF_ELF, C_MAGICUSER, { 0, 0, 0 } },
			{ R_DWARF, C_THIEF, { 0, 0, 0 } }
		};
		static const uint8 kStrength[] = { 16, 17, 18 };

		for (uint i = 0; i < ARRAYSIZE(kLimits); ++i) {
			for (uint s = 0; s < ARRAYSIZE(kStrength); ++s) {
				const uint8 stop = kLimits[i].stop[s];
				// Every level the experience table goes on from trains, but
				// the limit itself.
				for (uint8 level = 1; level <= (stop ? stop : 8); ++level) {
					PoolradCharacter c;
					make(c, kLimits[i].race, kLimits[i].baseClass, level);
					c.abilities.strength.current = kStrength[s];
					uint32 kept = 0;
					const bool ready = TrainingRules::readyClasses(&c, kept) != 0;
					const bool expected = level != stop && Rules::xpForClassAtLevel(
						kLimits[i].baseClass, level) > 0;
					TSM_ASSERT_EQUALS(Common::String::format(
						"race %d class %d strength %d level %d", kLimits[i].race,
						kLimits[i].baseClass, kStrength[s], level).c_str(),
						ready, expected);
				}
			}
		}
	}

	void test_experience_decides() {
		PoolradCharacter c;
		make(c, R_HUMAN, C_FIGHTER, 1);
		uint32 kept = 0;
		c.experiencePoints = 2000;
		TS_ASSERT_EQUALS(TrainingRules::readyClasses(&c, kept), 0);
		c.experiencePoints = 2001;
		TS_ASSERT_EQUALS(TrainingRules::readyClasses(&c, kept),
			TrainingRules::classMask(C_FIGHTER));
	}

	void test_level_nine_cannot_train() {
		PoolradCharacter c;
		make(c, R_HUMAN, C_FIGHTER, 9);
		uint32 kept = 0;
		TS_ASSERT_EQUALS(TrainingRules::readyClasses(&c, kept), 0);
	}

	void test_single_class_fighter_hit_points() {
		// Constitution, high roll gain, low roll gain of a d10.
		static const struct {
			uint8 con;
			uint8 high;
			uint8 low;
		} kCases[] = {
			{ 3, 8, 1 }, { 7, 10, 1 }, { 15, 11, 2 }, { 16, 12, 3 },
			{ 17, 13, 4 }, { 18, 14, 5 }
		};
		for (uint i = 0; i < ARRAYSIZE(kCases); ++i) {
			TS_ASSERT_EQUALS(gain(C_FIGHTER, classBit(C_FIGHTER), kCases[i].con, true, 10), kCases[i].high);
			TS_ASSERT_EQUALS(gain(C_FIGHTER, classBit(C_FIGHTER), kCases[i].con, false, 1), kCases[i].low);
		}
	}

	void test_other_classes_have_no_fighter_bonus() {
		TS_ASSERT_EQUALS(gain(C_CLERIC, classBit(C_CLERIC), 18, true, 8), 10);
		TS_ASSERT_EQUALS(gain(C_MAGICUSER, classBit(C_MAGICUSER), 18, true, 4), 6);
		TS_ASSERT_EQUALS(gain(C_THIEF, classBit(C_THIEF), 18, true, 6), 8);
	}

	void test_multiclass_hit_points() {
		// The rolls and one Constitution figure per class, shared.
		const uint8 both = classBit(C_FIGHTER) | classBit(C_MAGICUSER);
		TS_ASSERT_EQUALS(gain(C_FIGHTER_MAGICUSER, both, 18, true, 7), 9);
		TS_ASSERT_EQUALS(gain(C_FIGHTER_MAGICUSER, both, 18, false, 1), 3);
		TS_ASSERT_EQUALS(gain(C_FIGHTER_MAGICUSER, both, 3, false, 1), 1);
		// One of the two classes trains: half its roll.
		TS_ASSERT_EQUALS(gain(C_FIGHTER_MAGICUSER, both, 10, true, 5,
			classBit(C_FIGHTER)), 5);
	}

	void test_constitution_table() {
		static const int8 kExpected[] = {
			-2, -2, -2, -2, -1, -1, -1, 0, 0, 0, 0, 0, 0, 0, 0, 1,
			2, 2, 2, 2, 2, 2, 2, 2, 2, 2
		};
		for (uint con = 0; con < ARRAYSIZE(kExpected); ++con)
			TS_ASSERT_EQUALS(Rules::conHPModifier(con), kExpected[con]);
	}

	void test_training_updates_the_record() {
		PoolradCharacter c;
		make(c, R_HUMAN, C_FIGHTER, 2);
		c.abilities.constitution.current = 18;
		c.hitPoints.max = 30;
		c.hitPoints.current = 25;
		c.hitPointsRolled = 20;

		TrainingRules rules;
		TS_ASSERT_EQUALS(rules.begin(&c, TrainingRules::kAllClasses, true),
			TrainingRules::RESULT_OK);
		FixedDice dice(true);
		rules.confirm(dice);
		TS_ASSERT(rules.isFinished());
		TS_ASSERT_EQUALS(c.levels.levels[C_FIGHTER], 3);
		TS_ASSERT_EQUALS(c.hitPoints.max, 44);
		TS_ASSERT_EQUALS(c.hitPoints.current, 39);
		TS_ASSERT_EQUALS(c.hitPointsRolled, 30);
	}

	void test_hall_must_train_the_class() {
		PoolradCharacter c;
		make(c, R_HUMAN, C_FIGHTER, 2);
		TrainingRules rules;
		TS_ASSERT_EQUALS(rules.begin(&c, classBit(C_CLERIC), true),
			TrainingRules::RESULT_BLOCKED_WRONG_HALL);
		TS_ASSERT_EQUALS(rules.begin(&c, classBit(C_FIGHTER), true),
			TrainingRules::RESULT_OK);
	}

	void test_limited_race_is_refused_at_the_hall() {
		PoolradCharacter c;
		make(c, R_HALFLING, C_FIGHTER, 6);
		c.abilities.strength.current = 18;
		TrainingRules rules;
		TS_ASSERT_EQUALS(rules.begin(&c, TrainingRules::kAllClasses, true),
			TrainingRules::RESULT_BLOCKED_XP);
		TS_ASSERT_EQUALS(c.levels.levels[C_FIGHTER], 6);
	}

	void test_levels_above_eleven() {
		Rules::setRulesProvider(&Goldbox::Secret::SecretRulesProvider::instance());
		Goldbox::Secret::SecretCharacter c;
		make(c, R_HUMAN, C_FIGHTER, 11);
		c.abilities.constitution.current = 18;
		c.hitPoints.max = c.hitPoints.current = 80;

		TrainingRules rules;
		TS_ASSERT_EQUALS(rules.begin(&c, TrainingRules::kAllClasses, true),
			TrainingRules::RESULT_OK);
		FixedDice dice(true);
		rules.confirm(dice);
		TS_ASSERT_EQUALS(c.levels.levels[C_FIGHTER], 12);
		TS_ASSERT_EQUALS(c.hitPoints.max, 83);
		// The same experience does not train a second level.
		TS_ASSERT_EQUALS(rules.begin(&c, TrainingRules::kAllClasses, true),
			TrainingRules::RESULT_BLOCKED_XP);
	}

	void test_training_updates_class_stats() {
		Rules::setRulesProvider(&Goldbox::Secret::SecretRulesProvider::instance());
		Goldbox::Secret::SecretCharacter secret;
		checkClassStats(secret);
		Rules::setRulesProvider(&Goldbox::Curse::CurseRulesProvider::instance());
		Goldbox::Curse::CurseCharacter curse;
		checkClassStats(curse);
	}

	void test_class_given_up_counts_when_passed() {
		Rules::setRulesProvider(&Goldbox::Curse::CurseRulesProvider::instance());
		Goldbox::Curse::CurseCharacter c;
		make(c, R_HUMAN, C_FIGHTER, 5);
		c.oldClassLevels[C_MAGICUSER] = 5;
		c.levelAtChange = 5;
		c.recalcClassStats();
		TS_ASSERT_EQUALS(c.spellSlots.magicUser.levels[0], 0);
		train(c);
		TS_ASSERT_EQUALS(c.levels.levels[C_FIGHTER], 6);
		TS_ASSERT(c.spellSlots.magicUser.levels[2] > 0);
	}

	void test_last_level_of_a_class() {
		Rules::setRulesProvider(&Goldbox::Secret::SecretRulesProvider::instance());
		Goldbox::Secret::SecretCharacter c;
		make(c, R_HUMAN, C_FIGHTER, 15);
		uint32 kept = 0;
		TS_ASSERT_EQUALS(TrainingRules::readyClasses(&c, kept), 0);
	}

	void test_fixed_hit_points() {
		Rules::setRulesProvider(&Goldbox::Curse::CurseRulesProvider::instance());
		static const uint8 kGains[][2] = {
			{ C_CLERIC, 2 }, { C_FIGHTER, 3 }, { C_PALADIN, 3 }, { C_RANGER, 2 },
			{ C_MAGICUSER, 1 }, { C_THIEF, 2 }
		};
		for (uint i = 0; i < ARRAYSIZE(kGains); ++i) {
			const uint8 baseClass = kGains[i][0];
			Goldbox::Secret::SecretCharacter c;
			make(c, R_HUMAN, baseClass, Rules::constitutionBonusLevelCap(baseClass));
			c.abilities.constitution.current = 18;
			FixedDice dice(true);
			uint8 rolled = 0;
			TS_ASSERT_EQUALS(TrainingRules::computeHpGain(dice, &c,
				classBit(baseClass), rolled), kGains[i][1]);
			TS_ASSERT_EQUALS(rolled, kGains[i][1]);
		}
	}

private:
	static uint8 classBit(uint8 baseClass) {
		return TrainingRules::classMask(baseClass);
	}

	/** A member with exactly the experience for its next level. */
	static void make(ADnDCharacter &c, uint8 race, uint8 baseClass, uint8 level) {
		c.healthStatus = S_OKAY;
		c.race = race;
		c.classType = baseClass;
		c.abilities.strength.current = 10;
		c.abilities.constitution.current = 10;
		c.abilities.dexterity.current = 10;
		c.abilities.wisdom.current = 10;
		for (uint k = 0; k < c.levels.levels.size(); ++k)
			c.levels.levels[k] = 0;
		c.levels.levels[baseClass] = level;
		const int32 need = Rules::xpForClassAtLevel(baseClass, level);
		c.experiencePoints = need > 0 ? need : 9999999;
	}

	static void train(ADnDCharacter &c) {
		TrainingRules rules;
		TS_ASSERT_EQUALS(rules.begin(&c, TrainingRules::kAllClasses, true),
			TrainingRules::RESULT_OK);
		FixedDice dice(true);
		rules.confirm(dice);
	}

	/** A cleric's fifth level brings a third level spell and better saves. */
	static void checkClassStats(ADnDCharacter &c) {
		make(c, R_HUMAN, C_CLERIC, 4);
		c.recalcClassStats();
		TS_ASSERT_EQUALS(c.spellSlots.cleric.levels[2], 0);
		train(c);
		TS_ASSERT_EQUALS(c.levels.levels[C_CLERIC], 5);
		TS_ASSERT_EQUALS(c.spellSlots.cleric.levels[2], 1);
		TS_ASSERT_EQUALS(c.thac0.base, Rules::thac0AtLevel(C_CLERIC, 5));
		TS_ASSERT_EQUALS(c.savingThrows.vsSpell,
			Rules::savingThrowsAt(C_CLERIC, 5).vsSpell);
	}

	/** Hit points gained; the dice share must be rolledShare. */
	static uint8 gain(uint8 classType, uint8 classes, uint8 con, bool high,
			uint8 rolledShare, uint8 trained = 0) {
		PoolradCharacter c;
		make(c, R_HUMAN, C_FIGHTER, 2);
		c.classType = classType;
		c.abilities.constitution.current = con;
		for (uint8 k = 0; k < BASE_CLASS_NUM; ++k)
			c.levels.levels[k] = (classes & classBit(k)) ? 2 : 0;
		FixedDice dice(high);
		uint8 rolled = 0;
		const uint8 result = TrainingRules::computeHpGain(dice, &c,
			trained ? trained : classes, rolled);
		TS_ASSERT_EQUALS(rolled, rolledShare);
		return result;
	}
};
