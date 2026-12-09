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

#include "wizardry/console.h"
#include "common/file.h"
#include "common/memstream.h"
#include "common/serializer.h"
#include "wizardry/data/globals.h"
#include "wizardry/data/format/dragon_format.h"
#include "wizardry/data/format/pascal_format.h"
#include "wizardry/game/werdna_save.h"
#include "wizardry/resources/dump.h"
#include "wizardry/views/werdna_start.h"
#include "wizardry/wizardry.h"

namespace Wizardry {

Console::Console() : GUI::Debugger() {
	registerCmd("profile", WRAP_METHOD(Console, Cmd_profile));
	registerCmd("dump",   WRAP_METHOD(Console, Cmd_dump));
	registerCmd("roster", WRAP_METHOD(Console, Cmd_roster));
	registerCmd("experience", WRAP_METHOD(Console, Cmd_experience));
	registerCmd("roundtrip", WRAP_METHOD(Console, Cmd_roundtrip));
}

Console::~Console() {
}

bool Console::Cmd_profile(int argc, const char **argv) {
	const Profile *p = g_engine->getProfile();

	const GfxSet &gfx = g_engine->getGfxSet();
	const char *const files[] = {
		p->codeFile, p->interpreter, p->scenario, p->asciiText, p->kanaText,
		p->kanjiText, p->huffman, gfx.charset, gfx.pictures, gfx.title
	};
	const char *const labels[] = {
		"code", "interpreter", "scenario", "ascii text", "kana text",
		"kanji text", "huffman table", "character set", "pictures", "title"
	};

	debugPrintf("%s, %s\n", g_engine->getGameId().c_str(),
		Common::getPlatformDescription(p->platform));
	debugPrintf("screen %dx%d, tiles %dx%d, pictures %dx%d tiles\n",
		gfx.screenW, gfx.screenH, gfx.tileW, gfx.tileH, p->pictureCols, p->pictureRows);

	for (uint i = 0; i < ARRAYSIZE(files); ++i) {
		if (!files[i])
			debugPrintf("%-14s -\n", labels[i]);
		else
			debugPrintf("%-14s %-14s %s\n", labels[i], files[i],
				Common::File::exists(files[i]) ? "found" : "MISSING");
	}

	return true;
}

namespace {

class DumpFolder : public DumpTarget {
public:
	Common::WriteStream *create(const char *name) override {
		Common::DumpFile *f = new Common::DumpFile();
		if (!f->open(Common::Path("dumps").appendComponent(name), true))
			error("Could not create dumps/%s", name);
		return f;
	}
};

} // End of anonymous namespace

bool Console::Cmd_roster(int argc, const char **argv) {
	Party &party = _G(party);

	if (argc == 2 && !strcmp(argv[1], "sample")) {
		// A new scenario file has no characters and there is no training
		// ground yet, so make some up
		static const struct {
			const char *name;
			int16 classType, alignment, hp, armorClass;
		} SAMPLES[] = {
			{ "HAWKWIND", kClassFighter, kAlignGood, 12, 4 },
			{ "SEZMAR", kClassSamurai, kAlignGood, 14, 5 },
			{ "MORADIN", kClassThief, kAlignNeutral, 6, 8 },
			{ "PRESTO", kClassMage, kAlignNeutral, 4, 10 },
			{ "TUCK", kClassPriest, kAlignGood, 8, 6 },
			{ "SARAH", kClassBishop, kAlignEvil, 5, 9 }
		};

		uint next = 0;
		for (uint i = 0; i < party.rosterSize() && next < ARRAYSIZE(SAMPLES); ++i) {
			Character &c = party.rosterEntry(i);
			if (!c.isFree())
				continue;

			c.name = SAMPLES[next].name;
			c.classType = SAMPLES[next].classType;
			c.alignment = SAMPLES[next].alignment;
			c.hp = c.hpMax = SAMPLES[next].hp;
			c.armorClass = SAMPLES[next].armorClass;
			c.status = kStatusOk;
			c.level = 1;
			c.gold = 100 + 37 * next;
			++next;
		}

		debugPrintf("%u sample characters added to the roster\n", next);
		return true;
	}

	for (uint i = 0; i < party.rosterSize(); ++i) {
		const Character &c = party.rosterEntry(i);
		if (!c.isFree())
			debugPrintf("%2u %-15s class %d alignment %d level %d hp %d/%d gold %d%s\n", i,
				c.name.c_str(), c.classType, c.alignment, c.level, c.hp, c.hpMax, (int)c.gold,
				c.inMaze ? " (in the party)" : "");
	}
	debugPrintf("Use \"roster sample\" to add sample characters\n");
	return true;
}

bool Console::Cmd_dump(int argc, const char **argv) {
	const Profile *p = g_engine->getProfile();

	DumpFolder folder;
	dumpResources(*p, folder);
	debugPrintf("Resources written to the folder dumps; see summary.txt there\n");
	return true;
}

static Common::String decimal(int64 value) {
	Common::String digits;
	do {
		digits.insertChar('0' + (char)(value % 10), 0);
		value /= 10;
	} while (value > 0);
	return digits;
}

bool Console::Cmd_experience(int argc, const char **argv) {
	if (!g_engine->hasWerdna() || _G(party).size() == 0) {
		debugPrintf("Only for Wizardry IV, with Werdna in play\n");
		return true;
	}
	Character &werdna = _G(party).member(0);

	if (argc == 2 && !strcmp(argv[1], "refill")) {
		// What the keys took is given back
		werdna.experience += g_engine->keyExperience();
		g_engine->clearKeyExperience();
	} else if (argc == 2) {
		int64 value = 0;
		for (const char *c = argv[1]; *c; ++c) {
			if (!Common::isDigit(*c) || value > 99999999999LL) {
				debugPrintf("Usage: %s [refill | <points>]\n", argv[0]);
				return true;
			}
			value = value * 10 + (*c - '0');
		}
		werdna.experience = value;
	} else if (argc != 1) {
		debugPrintf("Usage: %s [refill | <points>]\n", argv[0]);
		return true;
	}

	debugPrintf("Experience %s; keys took %s since the start\n",
		decimal(werdna.experience).c_str(), decimal(g_engine->keyExperience()).c_str());
	return true;
}

namespace {

/** The byte ranges where two records differ, as "0x10-0x13 0x40"; empty if none */
Common::String differences(const byte *a, const byte *b, uint size) {
	Common::String ranges;
	for (uint i = 0; i < size; ++i) {
		if (a[i] == b[i])
			continue;
		uint end = i;
		while (end + 1 < size && a[end + 1] != b[end + 1])
			++end;
		if (!ranges.empty())
			ranges += ' ';
		ranges += (end == i) ? Common::String::format("0x%x", i) : Common::String::format("0x%x-0x%x", i, end);
		i = end;
	}
	return ranges;
}

/**
 * Writes a value, reads that into a copy and writes the copy
 * @returns where the two writes differ; empty if they are the same
 */
template<class T, class Sync>
Common::String syncsBack(const T &value, Sync sync) {
	T original = value, copy = value;
	Common::MemoryWriteStreamDynamic first(DisposeAfterUse::YES), second(DisposeAfterUse::YES);
	Common::Serializer save1(nullptr, &first);
	sync(original, save1);
	Common::MemoryReadStream in(first.getData(), first.size());
	Common::Serializer load(&in, nullptr);
	sync(copy, load);
	Common::Serializer save2(nullptr, &second);
	sync(copy, save2);

	if (first.size() != second.size())
		return Common::String::format("size %u, then %u", first.size(), second.size());
	return differences(first.getData(), second.getData(), first.size());
}

/**
 * A Wizardry IV save game with each part read and written back, and its
 * level-5 state read into a level and made again
 * @returns where they differ from the game; empty if nowhere
 */
Common::String werdnaChanges(const WerdnaSaveGame &game) {
	WerdnaSaveGame copy;
	copy.setBlock(game.block());
	copy.setWerdna(copy.werdna());
	copy.setPlace(copy.place());
	copy.setGroups(copy.groups());
	copy.setWindows(copy.windowsShown(), copy.partyShown());
	Common::String ranges = differences(game.block(), copy.block(), WerdnaSaveGame::kBlockSize);

	const Common::Array<byte> &state = game.levelState();
	MazeLevel level;
	if (game.readLevelState(level)) {
		const Common::Array<byte> made = WerdnaSaveGame::makeLevelState(&level, state.data(), state.size());
		const Common::String stateRanges = differences(state.data(), made.data(), MIN(state.size(), made.size()));
		if (!stateRanges.empty()) {
			if (!ranges.empty())
				ranges += "; ";
			ranges += "level 5 state: " + stateRanges;
		}
	}
	return ranges;
}

} // End of anonymous namespace

bool Console::Cmd_roundtrip(int argc, const char **argv) {
	const ScenarioFile &file = _G(scenarioFile);
	const bool wizardry5 = _G(rules).isBlockMaze();
	Common::Array<Common::String> changed;

	// The records of the release, read and written back as a save stores them
	debugPrintf("From %s:\n", g_engine->getProfile()->scenario);
	const ScenarioFile::Type &levels = file.type(kRecordMaze);
	if (wizardry5) {
		byte level[BlockMaze::kDataSize], written[BlockMaze::kDataSize];
		uint count = 0;
		for (uint i = 0; i < levels.count; ++i) {
			const byte *first = file.record(kRecordMaze, i);
			const byte *second = file.record(kRecordMazeExtra, i);
			if (!first || !second)
				break;
			memcpy(level, first, BlockMaze::kRecordSize);
			memcpy(level + BlockMaze::kRecordSize, second, BlockMaze::kExtraSize);
			BlockMaze maze;
			DragonFormat::readLevel(level, maze);
			DragonFormat::writeLevel(maze, written);
			const Common::String ranges = differences(level, written, sizeof(level));
			if (!ranges.empty())
				changed.push_back(Common::String::format("%u: %s", i + 1, ranges.c_str()));
			++count;
		}
		reportRecords("levels", count, changed);
	} else if (levels.recordSize >= MazeLevel::kRecordSize) {
		byte written[MazeLevel::kRecordSize];
		uint count = 0;
		for (uint i = 0; i < levels.count; ++i) {
			const byte *src = file.record(kRecordMaze, i);
			if (!src)
				break;
			MazeLevel level;
			PascalFormat::readLevel(src, level);
			PascalFormat::writeLevel(level, written);
			const Common::String ranges = differences(src, written, sizeof(written));
			if (!ranges.empty())
				changed.push_back(Common::String::format("%u: %s", i + 1, ranges.c_str()));
			++count;
		}
		reportRecords("levels", count, changed);
	}

	changed.clear();
	if (wizardry5) {
		Common::File players;
		Common::Array<byte> data;
		if (players.open(Common::Path(kPlayerFileWizardry5)) && players.size() > 0) {
			data.resize(players.size());
			if (players.read(data.data(), data.size()) != data.size())
				data.clear();
		}
		const uint count = data.size() / Character::kRecordSizeWizardry5;
		byte written[Character::kRecordSizeWizardry5];
		for (uint i = 0; i < count; ++i) {
			const byte *src = data.data() + i * Character::kRecordSizeWizardry5;
			Character c;
			c.loadWizardry5(src);
			c.saveWizardry5(written);
			const Common::String ranges = differences(src, written, sizeof(written));
			if (!ranges.empty())
				changed.push_back(Common::String::format("%u: %s", i, ranges.c_str()));
		}
		reportRecords("characters", count, changed);
	} else if (file.type(kRecordCharacter).recordSize == Character::kRecordSize) {
		// Saves keep the item numbers without the release's base
		const int16 itemBase = ScenarioFormat::itemBase(g_engine->getGameType());
		if (itemBase)
			debugPrintf("  (items are stored + %d in the file, as they are in a save)\n", itemBase);
		byte written[Character::kRecordSize];
		uint count = 0;
		for (uint i = 0; i < file.type(kRecordCharacter).count; ++i) {
			const byte *src = file.record(kRecordCharacter, i);
			if (!src)
				break;
			Character c;
			c.load(src, itemBase);
			c.save(written);
			const Common::String ranges = differences(src, written, sizeof(written));
			if (!ranges.empty())
				changed.push_back(Common::String::format("%u: %s", i, ranges.c_str()));
			++count;
		}
		reportRecords("characters", count, changed);
	}

	if (g_engine->hasWerdna()) {
		// Its game is a block of its own, kept in WERDNA.DATA or a save
		WerdnaSaveFile saves;
		if (saves.open()) {
			debugPrintf("From WERDNA.DATA:\n");
			changed.clear();
			uint count = 0;
			for (int slot = 1; slot <= WerdnaSaveFile::kSlots; ++slot) {
				WerdnaSaveGame game;
				if (!saves.read(slot, game) || game.isNewGame())
					continue;
				++count;
				const Common::String ranges = werdnaChanges(game);
				if (!ranges.empty())
					changed.push_back(Common::String::format("%d: %s", slot, ranges.c_str()));
			}
			reportRecords("save games", count, changed);
		}

		debugPrintf("The game now:\n");
		if (_G(party).size() == 0)
			debugPrintf("  no game in play\n");
		else
			reportPart("save game", werdnaChanges(WerdnaStart::currentGame()));
		return true;
	}

	// The game as it is now: written, read back and written again
	debugPrintf("The game now:\n");
	const Party &party = _G(party);
	changed.clear();
	for (uint i = 0; i < party.rosterSize(); ++i) {
		byte first[Character::kRecordSizeWizardry5], second[Character::kRecordSizeWizardry5];
		const uint size = wizardry5 ? Character::kRecordSizeWizardry5 : Character::kRecordSize;
		Character c = party.rosterEntry(i), copy;
		if (wizardry5) {
			c.saveWizardry5(first);
			copy.loadWizardry5(first);
			copy.saveWizardry5(second);
		} else {
			c.save(first);
			copy.load(first);
			copy.save(second);
		}
		const Common::String ranges = differences(first, second, size);
		if (!ranges.empty())
			changed.push_back(Common::String::format("%u %s: %s", i, c.name.c_str(), ranges.c_str()));
	}
	reportRecords("characters", party.rosterSize(), changed);

	changed.clear();
	const Common::Array<MazeLevel> &mazeLevels = _G(mazeLevels);
	for (uint i = 0; i < mazeLevels.size(); ++i) {
		const Common::String ranges = syncsBack(mazeLevels[i], [](MazeLevel &l, Common::Serializer &s) {
			l.synchronize(s);
		});
		if (!ranges.empty())
			changed.push_back(Common::String::format("%u: %s", i + 1, ranges.c_str()));
	}
	reportRecords("levels", mazeLevels.size(), changed);

	reportPart("party", syncsBack(party, [=](Party &p, Common::Serializer &s) { p.synchronize(s, wizardry5); }));
	reportPart("item stock", syncsBack(_G(items), [](ItemList &l, Common::Serializer &s) { l.synchronize(s); }));
	if (wizardry5) {
		reportPart("changed levels", syncsBack(_G(blockLevels),
			[](BlockLevels &l, Common::Serializer &s) { l.synchronize(s); }));
	}
	return true;
}

void Console::reportRecords(const char *what, uint count, const Common::Array<Common::String> &changed) {
	debugPrintf("  %-20s %u, %u the same\n", what, count, count - changed.size());
	for (uint i = 0; i < changed.size(); ++i)
		debugPrintf("    %s\n", changed[i].c_str());
}

void Console::reportPart(const char *what, const Common::String &ranges) {
	debugPrintf("  %-20s %s\n", what, ranges.empty() ? "the same" : ranges.c_str());
}

} // End of namespace Wizardry
