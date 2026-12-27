#include <cxxtest/TestSuite.h>
#include "common/endian.h"
#include "common/memstream.h"
#include "common/serializer.h"
#include "wizardry/data/format/dragon_format.h"
#include "wizardry/data/format/message_format.h"
#include "wizardry/data/format/pascal_format.h"
#include "wizardry/data/message_data.h"
#include "wizardry/game/block_maze.h"
#include "wizardry/game/character.h"
#include "wizardry/game/maze.h"
#include "wizardry/game/werdna.h"
#include "wizardry/game/werdna_save.h"

/**
 * Reading and writing the originals' records, on records made here
 */
class WizardryDataTestSuite : public CxxTest::TestSuite {
private:
	class TestMessageFormat : public Wizardry::PascalMessageFormat {
	public:
		using Wizardry::PascalMessageFormat::load;
	};

public:
	void test_level_fields_are_where_the_original_has_them() {
		byte record[Wizardry::MazeLevel::kRecordSize] = {};
		// Square (3, 9): a door north and a wall west; its index is 2
		record[360 + 3 * 6 + 2] = 2 << 2;
		record[0 + 3 * 6 + 2] = 1 << 2;
		record[560 + 3 * 10 + 4] = 2 << 4;
		// Index 2: stairs to level 2, y 7, x 12
		record[760] = 0;
		record[761] = 1;
		WRITE_LE_UINT16(record + 768 + 4, 2);
		WRITE_LE_UINT16(record + 800 + 4, 7);
		WRITE_LE_UINT16(record + 832 + 4, 12);

		Wizardry::MazeLevel level;
		Wizardry::PascalFormat::readLevel(record, level);
		TS_ASSERT_EQUALS(level.wall(3, 9, Wizardry::kNorth), (uint)Wizardry::kDoor);
		TS_ASSERT_EQUALS(level.wall(3, 9, Wizardry::kWest), (uint)Wizardry::kWall);
		TS_ASSERT_EQUALS(level.wall(3, 9, Wizardry::kEast), (uint)Wizardry::kOpen);
		TS_ASSERT_EQUALS(level.squareIndex(3, 9), 2u);
		TS_ASSERT_EQUALS(level.squareTypeAt(3, 9), (uint)Wizardry::kSquareStairs);
		TS_ASSERT_EQUALS(level.aux(0, 2), 2);
		TS_ASSERT_EQUALS(level.aux(1, 2), 7);
		TS_ASSERT_EQUALS(level.aux(2, 2), 12);
	}

	void test_level_round_trip() {
		using Wizardry::MazeLevel;
		MazeLevel level;
		for (int x = 0; x < MazeLevel::kSize; ++x) {
			for (int y = 0; y < MazeLevel::kSize; ++y) {
				for (int side = 0; side < 4; ++side)
					level.setWall(x, y, side, (x * 3 + y * 5 + side) & 3);
				level.setFightSquare(x, y, (x * y) % 3 == 0);
				level.setSquareIndex(x, y, (x + y * 7) & 15);
			}
		}
		for (int i = 0; i < MazeLevel::kKinds; ++i) {
			level.setSquareType(i, (i * 5) % 13);
			for (int a = 0; a < MazeLevel::kAuxCount; ++a)
				level.setAux(a, i, i * 100 - a * 777);
		}
		for (int t = 0; t < MazeLevel::kEncounterTables; ++t)
			for (int f = 0; f < MazeLevel::kEncounterFields; ++f)
				level.setEncounterTable(t, f, t * 10 + f);

		byte record[MazeLevel::kRecordSize] = {};
		Wizardry::PascalFormat::writeLevel(level, record);
		MazeLevel copy;
		Wizardry::PascalFormat::readLevel(record, copy);

		for (int x = 0; x < MazeLevel::kSize; ++x) {
			for (int y = 0; y < MazeLevel::kSize; ++y) {
				for (int side = 0; side < 4; ++side)
					TS_ASSERT_EQUALS(copy.wall(x, y, side), level.wall(x, y, side));
				TS_ASSERT_EQUALS(copy.isFightSquare(x, y), level.isFightSquare(x, y));
				TS_ASSERT_EQUALS(copy.squareIndex(x, y), level.squareIndex(x, y));
			}
		}
		for (int i = 0; i < MazeLevel::kKinds; ++i) {
			TS_ASSERT_EQUALS(copy.squareType(i), level.squareType(i));
			for (int a = 0; a < MazeLevel::kAuxCount; ++a)
				TS_ASSERT_EQUALS(copy.aux(a, i), level.aux(a, i));
		}
		for (int t = 0; t < MazeLevel::kEncounterTables; ++t)
			for (int f = 0; f < MazeLevel::kEncounterFields; ++f)
				TS_ASSERT_EQUALS(copy.encounterTable(t, f), level.encounterTable(t, f));
	}

	void test_block_level_round_trip() {
		using Wizardry::BlockMaze;
		BlockMaze level;
		for (int b = 0; b < BlockMaze::kBlocks; ++b) {
			for (int x = 0; x < BlockMaze::kBlockSize; ++x) {
				for (int y = 0; y < BlockMaze::kBlockSize; ++y) {
					level.setBlockWall(b, x, y, false, (b + x + y * 3) & 3);
					level.setBlockWall(b, x, y, true, (b * 3 + x * 2 + y) & 3);
				}
			}
		}

		byte record[BlockMaze::kDataSize] = {};
		Wizardry::DragonFormat::writeLevel(level, record);
		BlockMaze copy;
		Wizardry::DragonFormat::readLevel(record, copy);
		for (int b = 0; b < BlockMaze::kBlocks; ++b) {
			for (int x = 0; x < BlockMaze::kBlockSize; ++x) {
				for (int y = 0; y < BlockMaze::kBlockSize; ++y) {
					TS_ASSERT_EQUALS(copy.blockWall(b, x, y, false), level.blockWall(b, x, y, false));
					TS_ASSERT_EQUALS(copy.blockWall(b, x, y, true), level.blockWall(b, x, y, true));
				}
			}
		}
	}

	void test_werdna_level_state_keeps_the_padding() {
		Common::Array<byte> record;
		record.resize(Wizardry::WerdnaSaveGame::kLevelStateSize);
		for (uint i = 0; i < record.size(); ++i)
			record[i] = i & 0xff;

		Wizardry::MazeLevel level;
		level.setAux(1, 4, 1234);
		const Common::Array<byte> state = Wizardry::WerdnaSaveGame::makeLevelState(&level, record);
		TS_ASSERT_EQUALS(state.size(), (uint)Wizardry::WerdnaSaveGame::kLevelStateSize);
		TS_ASSERT_EQUALS(READ_LE_UINT16(&state[800 + 8]), 1234);
		for (uint i = Wizardry::MazeLevel::kRecordSize; i < state.size(); ++i)
			TS_ASSERT_EQUALS(state[i], record[i]);

		const Common::Array<byte> none = Wizardry::WerdnaSaveGame::makeLevelState(nullptr, Common::Array<byte>());
		TS_ASSERT_EQUALS(none.size(), (uint)Wizardry::WerdnaSaveGame::kLevelStateSize);
		TS_ASSERT_EQUALS(none[0], 0);
	}

	void test_werdna_visit_round_trip() {
		using Wizardry::Werdna;
		Werdna::Visit visit;
		visit.ghost.x = -7;
		visit.ghost.message = 2503;
		visit.patrols.armed[3][19] = true;
		visit.fates.record(430, Wizardry::kStatusAshes, false);
		visit.fortuneX = 2;
		visit.fortuneY = 17;
		visit.levels.resize(2);
		visit.levels[1].setAux(0, 5, 3);

		Common::MemoryWriteStreamDynamic out(DisposeAfterUse::YES);
		Common::Serializer save(nullptr, &out);
		TS_ASSERT(visit.synchronize(save, 2));

		Werdna::Visit copy;
		Common::MemoryReadStream in(out.getData(), out.size());
		Common::Serializer load(&in, nullptr);
		TS_ASSERT(copy.synchronize(load, 2));
		TS_ASSERT(copy.known);
		TS_ASSERT_EQUALS(in.pos(), in.size());
		TS_ASSERT_EQUALS(copy.ghost.x, -7);
		TS_ASSERT_EQUALS(copy.ghost.reach, 16);
		TS_ASSERT_EQUALS(copy.ghost.message, 2503);
		TS_ASSERT(copy.patrols.armed[3][19]);
		TS_ASSERT(!copy.patrols.armed[19][3]);
		TS_ASSERT(copy.fates.isSlain(430));
		TS_ASSERT_EQUALS(copy.fates.status(430), Wizardry::kStatusAshes);
		TS_ASSERT_EQUALS(copy.fortuneX, 2);
		TS_ASSERT_EQUALS(copy.fortuneY, 17);
		TS_ASSERT_EQUALS(copy.levels[1].aux(0, 5), 3);

		// A save of another number of levels is refused
		in.seek(0);
		Werdna::Visit other;
		TS_ASSERT(!other.synchronize(load, 3));
		TS_ASSERT(!other.known);
	}

	void test_character_fields_are_where_the_original_has_them() {
		byte record[Wizardry::Character::kRecordSize] = {};
		record[0] = 3;
		memcpy(record + 1, "ABC", 3);
		WRITE_LE_UINT16(record + 36, Wizardry::kClassSamurai);
		// Three words of four decimal digits, lowest first
		WRITE_LE_UINT16(record + 52, 5678);
		WRITE_LE_UINT16(record + 54, 1234);
		WRITE_LE_UINT16(record + 56, 9);
		WRITE_LE_UINT16(record + 132, 7);
		WRITE_LE_UINT16(record + 134, 20);
		WRITE_LE_UINT16(record + 136, 33);

		Wizardry::Character c;
		c.load(record);
		TS_ASSERT_EQUALS(c.name, "ABC");
		TS_ASSERT_EQUALS(c.classType, (int16)Wizardry::kClassSamurai);
		TS_ASSERT_EQUALS(c.gold, (int64)912345678);
		TS_ASSERT_EQUALS(c.level, 7);
		TS_ASSERT_EQUALS(c.hp, 20);
		TS_ASSERT_EQUALS(c.hpMax, 33);
	}

	void test_character_keeps_unknown_bytes() {
		byte record[Wizardry::Character::kRecordSize] = {};
		record[0] = 1;
		record[1] = 'X';
		record[192] = 0xa5;   // the second word of the protection, not modelled

		Wizardry::Character c;
		c.load(record);
		c.level = 3;
		c.attributes[Wizardry::kAgility] = 18;

		byte saved[Wizardry::Character::kRecordSize];
		c.save(saved);
		TS_ASSERT_EQUALS(saved[192], 0xa5);
		TS_ASSERT_EQUALS(READ_LE_UINT16(saved + 132), 3);

		Wizardry::Character copy;
		copy.load(saved);
		TS_ASSERT_EQUALS(copy.attributes[Wizardry::kAgility], 18);
	}

	void test_messages_are_unscrambled() {
		// One message, number 101, in the layout of Wizardry I to III
		static const byte kScrambled[] = { 7, 0x7d, 0x96, 0xa0, 0xc5, 0xdc, 0xc0, 0x35 };
		Common::Array<byte> file;
		file.resize(3 * 512, 0);
		memcpy(&file[16], kScrambled, sizeof(kScrambled));
		WRITE_LE_UINT16(&file[0], 1);    // the index: block and bytes
		WRITE_LE_UINT16(&file[2], 2);
		WRITE_LE_UINT16(&file[4], 2);    // the ranges: block and bytes
		WRITE_LE_UINT16(&file[6], 10);
		WRITE_LE_UINT16(&file[512], 8);  // the text, in words
		WRITE_LE_UINT16(&file[1024], 101);
		WRITE_LE_UINT16(&file[1026], 101);

		Wizardry::MessageData messages;
		TestMessageFormat().load(file, messages);
		messages.sort();
		TS_ASSERT_EQUALS(messages.size(), 1u);
		TS_ASSERT_EQUALS(messages.get(101), "PRESS ~");
		TS_ASSERT(!messages.contains(100));
	}

	void test_message_added_last_wins() {
		Wizardry::MessageData messages;
		messages.add(7, "first");
		messages.add(3, "three");
		messages.add(7, "second");
		messages.sort();
		TS_ASSERT_EQUALS(messages.size(), 2u);
		TS_ASSERT_EQUALS(messages.get(3), "three");
		TS_ASSERT_EQUALS(messages.get(7), "second");
		TS_ASSERT_EQUALS(messages.get(5), "");
	}
};
