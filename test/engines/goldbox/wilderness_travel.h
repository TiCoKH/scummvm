#include <cxxtest/TestSuite.h>

#include "goldbox/poolrad/wilderness_travel.h"

using Goldbox::Poolrad::WildernessTravel;

namespace {

/** Records what one step does to the game. */
class FakeWilderness : public WildernessTravel::Environment {
public:
	int _x = 5;
	int _y = 5;
	uint8 _region = WildernessTravel::kRegionWest;
	bool _riverOpen = false;
	uint8 _terrain = 1;
	int _readX = -1;
	int _readY = -1;
	int _commits = 0;
	int _clock = 0;
	int _scripts = 0;

	void currentLocal(int &localX, int &localY) override {
		localX = _x;
		localY = _y;
	}

	uint8 regionOffset() override { return _region; }
	bool yarashPyramidLeft() override { return _riverOpen; }

	uint8 readAtlasTerrain(int atlasX, int atlasY) override {
		_readX = atlasX;
		_readY = atlasY;
		return _terrain;
	}

	void commitLocal(int localX, int localY) override {
		_x = localX;
		_y = localY;
		++_commits;
	}

	void advanceTwelveHours() override { ++_clock; }
	void runScriptTransitions() override { ++_scripts; }
};

} // namespace

class GoldboxWildernessTravelTestSuite : public CxxTest::TestSuite {
public:
	void test_directions() {
		static const struct {
			WildernessTravel::Compass dir;
			int x;
			int y;
		} kCases[] = {
			{ WildernessTravel::TRAVEL_NORTH, 5, 4 },
			{ WildernessTravel::TRAVEL_SOUTH, 5, 6 },
			{ WildernessTravel::TRAVEL_WEST, 4, 5 },
			{ WildernessTravel::TRAVEL_EAST, 6, 5 }
		};
		for (uint i = 0; i < ARRAYSIZE(kCases); ++i) {
			FakeWilderness env;
			const WildernessTravel::MoveResult result =
				WildernessTravel().step(env, kCases[i].dir);
			TS_ASSERT(result.permitted);
			TS_ASSERT(result.moved);
			TS_ASSERT_EQUALS(env._x, kCases[i].x);
			TS_ASSERT_EQUALS(env._y, kCases[i].y);
			TS_ASSERT_EQUALS(env._clock, 1);
			TS_ASSERT_EQUALS(env._scripts, 1);
		}
	}

	void test_region_selects_atlas_column() {
		FakeWilderness env;
		env._region = WildernessTravel::kRegionEast;
		WildernessTravel().step(env, WildernessTravel::TRAVEL_EAST);
		TS_ASSERT_EQUALS(env._readX, 32);
		TS_ASSERT_EQUALS(env._readY, 5);
	}

	void test_blocked_terrain_costs_nothing() {
		FakeWilderness env;
		env._terrain = 78;
		const WildernessTravel::MoveResult result =
			WildernessTravel().step(env, WildernessTravel::TRAVEL_NORTH);
		TS_ASSERT(!result.permitted);
		TS_ASSERT_EQUALS(env._commits, 0);
		TS_ASSERT_EQUALS(env._clock, 0);
		TS_ASSERT_EQUALS(env._scripts, 0);
	}

	void test_river_needs_the_flag() {
		FakeWilderness closed;
		closed._terrain = 104;
		TS_ASSERT(!WildernessTravel().step(closed, WildernessTravel::TRAVEL_NORTH).permitted);
		TS_ASSERT_EQUALS(closed._clock, 0);

		FakeWilderness open;
		open._terrain = 104;
		open._riverOpen = true;
		TS_ASSERT(WildernessTravel().step(open, WildernessTravel::TRAVEL_NORTH).permitted);
		TS_ASSERT_EQUALS(open._clock, 1);
	}

	void test_clamped_step_still_takes_time() {
		FakeWilderness env;
		env._x = 0;
		const WildernessTravel::MoveResult result =
			WildernessTravel().step(env, WildernessTravel::TRAVEL_WEST);
		TS_ASSERT(result.permitted);
		TS_ASSERT(result.clamped);
		TS_ASSERT(!result.moved);
		TS_ASSERT_EQUALS(env._x, 0);
		TS_ASSERT_EQUALS(env._clock, 1);
	}

	void test_atlas_cell_bounds() {
		int x = -1;
		int y = -1;
		TS_ASSERT(WildernessTravel::atlasCell(15, 35, 26, x, y));
		TS_ASSERT_EQUALS(x, 41);
		TS_ASSERT_EQUALS(y, 35);
		TS_ASSERT(!WildernessTravel::atlasCell(15, 35, 29, x, y));
		TS_ASSERT(!WildernessTravel::atlasCell(0, 36, 0, x, y));
		TS_ASSERT(!WildernessTravel::atlasCell(-1, 0, 0, x, y));
	}
};
