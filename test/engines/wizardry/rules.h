#include <cxxtest/TestSuite.h>
#include "wizardry/data/scenario_data.h"
#include "wizardry/game/block_spells.h"
#include "wizardry/game/inn.h"
#include "wizardry/game/maze.h"
#include "wizardry/game/party.h"
#include "wizardry/game/rules.h"

// The tests run without the engine, so nothing here may roll
namespace Wizardry {
class WizardryEngine;
WizardryEngine *g_engine = nullptr;
}

/**
 * Game rules that no roll decides
 */
class WizardryRulesTestSuite : public CxxTest::TestSuite {
private:
	static Wizardry::Character healthy(int hp) {
		Wizardry::Character c;
		c.name = "A";
		c.status = Wizardry::kStatusOk;
		c.hp = c.hpMax = hp;
		return c;
	}

	static void makeParty(Wizardry::Party &party, const Wizardry::Character &c) {
		Common::Array<Wizardry::Character> roster;
		roster.push_back(c);
		party.setRoster(roster);
		party.add(0);
	}

public:
	void test_dice_without_sides() {
		const Wizardry::Dice3 noSides = { 4, 0, 5 };
		TS_ASSERT_EQUALS(noSides.roll(), 5);
	}

	void test_only_a_wall_stops_a_step() {
		Wizardry::MazeLevel level;
		Wizardry::MazeState state;
		state.x = 19;
		state.y = 19;
		state.facing = Wizardry::kNorth;

		level.setWall(19, 19, Wizardry::kNorth, Wizardry::kWall);
		TS_ASSERT(!Wizardry::Maze::forward(state, level));
		TS_ASSERT_EQUALS(state.y, 19);

		// Through a hidden door, round the edge of the level
		level.setWall(19, 19, Wizardry::kNorth, Wizardry::kHiddenDoor);
		TS_ASSERT(Wizardry::Maze::forward(state, level));
		TS_ASSERT_EQUALS(state.x, 19);
		TS_ASSERT_EQUALS(state.y, 0);

		Wizardry::Maze::turn(state, 1);
		TS_ASSERT_EQUALS(state.facing, (int16)Wizardry::kEast);
		Wizardry::Maze::turn(state, 3);
		TS_ASSERT_EQUALS(state.facing, (int16)Wizardry::kNorth);
	}

	void test_poison_every_step() {
		Wizardry::Party party;
		Wizardry::Character c = healthy(60);
		c.poison = 3;
		c.healPoints = 1;
		makeParty(party, c);

		// A tenth above 50 points, else the poison itself
		Wizardry::Maze::poisonAndRegen(party, true);
		TS_ASSERT_EQUALS(party.member(0).hp, 55);
		party.member(0).hp = 10;
		Wizardry::Maze::poisonAndRegen(party, true);
		TS_ASSERT_EQUALS(party.member(0).hp, 8);

		party.member(0).hp = 2;
		Common::Array<uint> died;
		Wizardry::Maze::poisonAndRegen(party, true, &died);
		TS_ASSERT_EQUALS(died.size(), 1u);
		TS_ASSERT_EQUALS(party.member(0).status, (int16)Wizardry::kStatusDead);
		TS_ASSERT_EQUALS(party.member(0).poison, 0);
	}

	void test_experience_for_a_level() {
		Wizardry::ScenarioData scenario;
		scenario.hasExperience = true;
		scenario.experience[Wizardry::kClassMage][0] = 1000;
		scenario.experience[Wizardry::kClassMage][1] = 10;
		scenario.experience[Wizardry::kClassMage][12] = 500;

		TS_ASSERT_EQUALS(Wizardry::Inn::experienceForLevel(scenario, Wizardry::kClassMage, 1), (int64)0);
		TS_ASSERT_EQUALS(Wizardry::Inn::experienceForLevel(scenario, Wizardry::kClassMage, 2), (int64)10);
		TS_ASSERT_EQUALS(Wizardry::Inn::experienceForLevel(scenario, Wizardry::kClassMage, 13), (int64)500);
		TS_ASSERT_EQUALS(Wizardry::Inn::experienceForLevel(scenario, Wizardry::kClassMage, 15), (int64)2500);

		Wizardry::Character c = healthy(1);
		c.classType = Wizardry::kClassMage;
		c.level = 1;
		c.experience = 9;
		TS_ASSERT(!Wizardry::Inn::canGainLevel(scenario, c));
		c.experience = 10;
		TS_ASSERT(Wizardry::Inn::canGainLevel(scenario, c));
	}

	void test_spell_name_hash() {
		TS_ASSERT_EQUALS(Wizardry::BlockSpells::hash("HALITO"), 4178u);
		TS_ASSERT_EQUALS(Wizardry::BlockSpells::hash("KATINO"), 3983u);
	}

	void test_rules_of_releases() {
		using namespace Wizardry;
		const Rules dos1 = makeRules(*findProfile(kWizardry1, Common::kPlatformDOS, kEditionOriginal));
		TS_ASSERT_EQUALS(dos1.goal, kGoalAmulet);
		TS_ASSERT(dos1.town && dos1.createsCharacters && !dos1.japaneseScreens);

		const Rules japanese1 = makeRules(*findProfile(kWizardry1, Common::kPlatformPC98, kEditionOriginal));
		TS_ASSERT_EQUALS(japanese1.goal, kGoalAmulet);
		TS_ASSERT(japanese1.japaneseScreens && !japanese1.restAges);
		TS_ASSERT(japanese1.poisonEveryStep && !dos1.poisonEveryStep);

		const Rules dos2 = makeRules(*findProfile(kWizardry2, Common::kPlatformDOS, kEditionOriginal));
		TS_ASSERT_EQUALS(dos2.goal, kGoalStaff);
		TS_ASSERT(dos2.spellsSkipDead && !dos2.createsCharacters);

		const Rules japanese3 = makeRules(*findProfile(kWizardry3, Common::kPlatformPC98, kEditionOriginal));
		TS_ASSERT_EQUALS(japanese3.goal, kGoalOrb);
		TS_ASSERT(japanese3.legacies && japanese3.asleepStillStand);

		const Rules dos5 = makeRules(*findProfile(kWizardry5, Common::kPlatformDOS, kEditionOriginal));
		TS_ASSERT_EQUALS(dos5.goal, kGoalSorn);
		TS_ASSERT(dos5.isBlockMaze() && dos5.town);
	}
};
