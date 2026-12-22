#include <cxxtest/TestSuite.h>

#include "goldbox/curse/data/curse_rules_provider.h"
#include "goldbox/data/rules/rules.h"
#include "goldbox/data/rules/rules_types.h"
#include "goldbox/secret/data/secret_rules_provider.h"

using namespace Goldbox::Data;
using Goldbox::Curse::CurseRulesProvider;
using Goldbox::Secret::SecretRulesProvider;

class GoldboxSecretRulesTestSuite : public CxxTest::TestSuite {
public:
	void test_spell_table() {
		const Common::Array<Spells::SpellEntry> &spells = rules().getSpellEntries();
		TS_ASSERT_EQUALS(spells.size(), (uint)SecretRulesProvider::kSpellCount + 1);
		TS_ASSERT_EQUALS(spells[117].spellClass, Spells::SC_MAGICUSER);
		TS_ASSERT_EQUALS(spells[117].spellLevel, 7);
	}

	void test_spell_level_limit() {
		TS_ASSERT_EQUALS(rules().maxSpellLevel(), 7);
		TS_ASSERT_EQUALS(CurseRulesProvider::instance().maxSpellLevel(), 5);
	}

	void test_last_levels() {
		TS_ASSERT_EQUALS(rules().thac0AtLevel(C_FIGHTER, 18), 57);
		TS_ASSERT_EQUALS(rules().xpForClassAtLevel(C_FIGHTER, 14), 1750001);
		TS_ASSERT_EQUALS(rules().xpForClassAtLevel(C_FIGHTER, 15), -1);
		TS_ASSERT_EQUALS(rules().xpForClassAtLevel(C_THIEF, 17), 1760001);
		TS_ASSERT_EQUALS(rules().xpForClassAtLevel(C_THIEF, 18), -1);
		TS_ASSERT_EQUALS(rules().xpForClassAtLevel(C_MONK, 1), -1);
	}

	// Characters of the original's save slots: a level 8 cleric before his
	// Wisdom bonus, a level 9 magic-user and a level 8 dwarf thief.
	void test_saved_characters() {
		static const uint8 kCleric[] = { 2, 3, 3, 2, 0, 0, 0 };
		static const uint8 kMage[] = { 3, 3, 3, 2, 1, 0, 0 };
		static const uint8 kThief[] = { 70, 77, 70, 67, 54, 25, 86, 35 };
		for (uint8 level = 1; level <= kMaxSpellLevel; ++level) {
			TS_ASSERT_EQUALS(slotGains(C_CLERIC, 8, level), kCleric[level - 1]);
			TS_ASSERT_EQUALS(slotGains(C_MAGICUSER, 9, level), kMage[level - 1]);
		}
		const ThiefSkills thief = rules().computeThiefSkills(R_DWARF, 17, 8);
		for (int s = 0; s < THIEF_SKILL_COUNT; ++s)
			TS_ASSERT_EQUALS(thief.get((ThiefSkill)s), kThief[s]);
	}

	void test_races() {
		TS_ASSERT(!rules().isClassAllowed(R_HALF_ORC, C_FIGHTER));
		TS_ASSERT(rules().isClassAllowed(R_HUMAN, C_PALADIN));
		TS_ASSERT(!rules().isClassAllowed(R_DWARF, C_CLERIC));
		TS_ASSERT_EQUALS(rules().getAgeCategoriesForRace(R_ELF).young, 175);
	}

private:
	static const SecretRulesProvider &rules() {
		return SecretRulesProvider::instance();
	}

	/** What the levels from 2 up to classLevel add to a spell level. */
	static uint8 slotGains(ClassADnD c, uint8 classLevel, uint8 spellLevel) {
		uint8 sum = 0;
		for (uint8 row = 0; row + 2 <= classLevel; ++row)
			sum += rules().getSpellSlotsForClassAtRow(c, row).at(spellLevel);
		return sum;
	}
};
