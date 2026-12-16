#include <cxxtest/TestSuite.h>
#include "wizardry/data/scenario_data.h"
#include "wizardry/game/battle.h"
#include "wizardry/game/block_spells.h"
#include "wizardry/game/inn.h"
#include "wizardry/game/maze.h"
#include "wizardry/game/party.h"
#include "wizardry/game/random.h"
#include "wizardry/game/rules.h"
#include "wizardry/game/treasure.h"

/**
 * Game rules with dice that fall as the test says
 */
class WizardryRulesTestSuite : public CxxTest::TestSuite {
private:
	class FixedDice : public Wizardry::Dice {
	private:
		const uint *_rolls;
		uint _count;
		uint _next = 0;

	public:
		template<uint N>
		FixedDice(const uint (&rolls)[N]) : _rolls(rolls), _count(N) {}

		uint roll(uint count) override {
			if (_next >= _count) {
				TS_FAIL("more rolls than expected");
				return 0;
			}
			const uint result = _rolls[_next++];
			TS_ASSERT_LESS_THAN(result, count);
			return result;
		}

		bool allUsed() const { return _next == _count; }
	};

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
	void test_dice() {
		const uint rolls[] = { 0, 5, 3 };
		FixedDice dice(rolls);
		const Wizardry::Dice3 d = { 3, 6, 2 };
		TS_ASSERT_EQUALS(d.roll(dice), 1 + 6 + 4 + 2);
		TS_ASSERT(dice.allUsed());

		const Wizardry::Dice3 noSides = { 4, 0, 5 };
		TS_ASSERT_EQUALS(noSides.roll(dice), 5);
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

	void test_monster_from_the_tables() {
		Wizardry::MazeLevel level;
		// The second table: from 10 on by 5, twice at most, one of 3
		const int fields[] = { 10, 5, 2, 3, 40 };
		for (int i = 0; i < 5; ++i)
			level.setEncounterTable(1, i, fields[i]);

		const uint rolls[] = { 2, 0, 39, 40, 2 };
		FixedDice dice(rolls);
		TS_ASSERT_EQUALS(Wizardry::Maze::pickMonster(level, dice), 10 + 5 + 2);
		TS_ASSERT(dice.allUsed());
	}

	void test_encounters() {
		Wizardry::MazeLevel level;
		Wizardry::MazeState state;
		Wizardry::RoomFights rooms;

		const uint quiet[] = { 34 };
		FixedDice quietDice(quiet);
		TS_ASSERT_EQUALS(Wizardry::Maze::encounter(level, state, rooms, quietDice), Wizardry::kEncounterNone);

		const uint wandering[] = { 35 };
		FixedDice wanderingDice(wandering);
		TS_ASSERT_EQUALS(Wizardry::Maze::encounter(level, state, rooms, wanderingDice), Wizardry::kEncounterCorridor);

		level.setFightSquare(0, 0, true);
		const uint room[] = { 0, 3 };
		FixedDice roomDice(room);
		TS_ASSERT_EQUALS(Wizardry::Maze::encounter(level, state, rooms, roomDice), Wizardry::kEncounterRoom);
	}

	void test_poison_and_healing() {
		Wizardry::Party party;
		Wizardry::Character c = healthy(10);
		c.poison = 3;
		c.healPoints = 1;
		makeParty(party, c);

		const uint rolls[] = { 1, 0 };
		FixedDice dice(rolls);
		Wizardry::Maze::poisonAndRegen(party, false, dice);
		TS_ASSERT_EQUALS(party.member(0).hp, 10);
		Wizardry::Maze::poisonAndRegen(party, false, dice);
		TS_ASSERT_EQUALS(party.member(0).hp, 8);

		party.member(0).hp = 2;
		const uint last[] = { 0 };
		FixedDice lastDice(last);
		Common::Array<uint> died;
		Wizardry::Maze::poisonAndRegen(party, false, lastDice, &died);
		TS_ASSERT_EQUALS(died.size(), 1u);
		TS_ASSERT_EQUALS(party.member(0).status, (int16)Wizardry::kStatusDead);
		TS_ASSERT_EQUALS(party.member(0).poison, 0);
	}

	void test_poison_every_step() {
		Wizardry::Party party;
		Wizardry::Character c = healthy(60);
		c.poison = 1;
		makeParty(party, c);

		// No roll at all; a tenth above 50 points
		const uint rolls[] = { 0 };
		FixedDice dice(rolls);
		Wizardry::Maze::poisonAndRegen(party, true, dice);
		TS_ASSERT_EQUALS(party.member(0).hp, 54);
		party.member(0).hp = 50;
		Wizardry::Maze::poisonAndRegen(party, true, dice);
		TS_ASSERT_EQUALS(party.member(0).hp, 49);
		TS_ASSERT(!dice.allUsed());
	}

	void test_pit_leaves_a_member_alive_at_zero() {
		Wizardry::Party party;
		makeParty(party, healthy(6));
		Wizardry::MazeLevel level;
		// 1 and one die of 8
		level.setAux(0, 2, 1);
		level.setAux(1, 2, 8);
		level.setAux(2, 2, 1);

		const uint rolls[] = { 24, 4, 24, 0 };
		FixedDice dice(rolls);
		Wizardry::Maze::squareDamage(party, level, 2, 1, dice);
		TS_ASSERT_EQUALS(party.member(0).hp, 0);
		TS_ASSERT_EQUALS(party.member(0).status, (int16)Wizardry::kStatusOk);
		Wizardry::Maze::squareDamage(party, level, 2, 1, dice);
		TS_ASSERT_EQUALS(party.member(0).status, (int16)Wizardry::kStatusDead);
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

	void test_chest_traps() {
		Wizardry::Chest chest;
		Wizardry::Reward reward;
		const uint variantOnly[] = { 1 };
		FixedDice noTraps(variantOnly);
		chest.pickTrap(reward, 1, noTraps);
		TS_ASSERT_EQUALS(chest.trap(), (int)Wizardry::Chest::kNoTrap);

		// Above level 3 a high roll leaves the chest without a trap
		reward.traps = 1 << Wizardry::Chest::kGasBomb;
		const uint lucky[] = { 1, 13 };
		FixedDice luckyDice(lucky);
		chest.pickTrap(reward, 1, luckyDice);
		TS_ASSERT_EQUALS(chest.trap(), (int)Wizardry::Chest::kNoTrap);

		const uint trapped[] = { 1, 12, 50 };
		FixedDice trappedDice(trapped);
		chest.pickTrap(reward, 1, trappedDice);
		TS_ASSERT_EQUALS(chest.trap(), (int)Wizardry::Chest::kGasBomb);
	}

	void test_spell_name_hash() {
		TS_ASSERT_EQUALS(Wizardry::BlockSpells::hash("HALITO"), 4178u);
		TS_ASSERT_EQUALS(Wizardry::BlockSpells::hash("KATINO"), 3983u);
	}

	void test_order_texts() {
		using namespace Wizardry;
		Party party;
		makeParty(party, healthy(8));
		MonsterList monsters;
		MessageData messages;
		messages.add(1031, "FIGHT ");
		messages.add(1032, "PARRY ");
		messages.add(5001, "*HALITO");
		messages.sort();
		MazeState maze;
		const uint rolls[] = { 4, 4, 99 };
		FixedDice dice(rolls);
		Battle battle(party, monsters, messages, maze, dice);

		TS_ASSERT(battle.orderText(0).empty());
		battle.startOrders();
		TS_ASSERT_EQUALS(battle.orderText(0), kNoOrderYet);
		battle.orderFight(0, 1);
		TS_ASSERT_EQUALS(battle.orderText(0), "FIGHT ");
		battle.orderCast(0, 1, 1);
		TS_ASSERT_EQUALS(battle.orderText(0), "HALITO");

		// Orders taken back, and an escape that fails
		battle.startOrders();
		TS_ASSERT_EQUALS(battle.orderText(0), kNoOrderYet);
		battle.orderParry(0);
		TS_ASSERT_EQUALS(battle.orderText(0), "PARRY ");
		TS_ASSERT(!battle.tryRun());
		TS_ASSERT_EQUALS(battle.orderText(0), kNoOrderYet);
	}

	void test_rules_of_releases() {
		using namespace Wizardry;
		const Rules dos1 = makeRules(*findProfile(kWizardry1, Common::kPlatformDOS));
		TS_ASSERT_EQUALS(dos1.goal, kGoalAmulet);
		TS_ASSERT(dos1.town && dos1.createsCharacters && !dos1.japaneseScreens);

		const Rules japanese1 = makeRules(*findProfile(kWizardry1, Common::kPlatformPC98));
		TS_ASSERT_EQUALS(japanese1.goal, kGoalAmulet);
		TS_ASSERT(japanese1.japaneseScreens && !japanese1.restAges);
		TS_ASSERT(japanese1.poisonEveryStep && !dos1.poisonEveryStep);

		const Rules dos2 = makeRules(*findProfile(kWizardry2, Common::kPlatformDOS));
		TS_ASSERT_EQUALS(dos2.goal, kGoalStaff);
		TS_ASSERT(dos2.spellsSkipDead && !dos2.createsCharacters);

		const Rules japanese3 = makeRules(*findProfile(kWizardry3, Common::kPlatformPC98));
		TS_ASSERT_EQUALS(japanese3.goal, kGoalOrb);
		TS_ASSERT(japanese3.legacies && japanese3.asleepStillStand);

		const Rules dos5 = makeRules(*findProfile(kWizardry5, Common::kPlatformDOS));
		TS_ASSERT_EQUALS(dos5.goal, kGoalSorn);
		TS_ASSERT(dos5.isBlockMaze() && dos5.town);
	}
};
