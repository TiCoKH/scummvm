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
#include "wizardry/data/globals.h"
#include "wizardry/resources/dump.h"
#include "wizardry/wizardry.h"

namespace Wizardry {

Console::Console() : GUI::Debugger() {
	registerCmd("profile", WRAP_METHOD(Console, Cmd_profile));
	registerCmd("dump",   WRAP_METHOD(Console, Cmd_dump));
	registerCmd("roster", WRAP_METHOD(Console, Cmd_roster));
	registerCmd("experience", WRAP_METHOD(Console, Cmd_experience));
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

bool Console::Cmd_roster(int argc, const char **argv) {
	const Party &party = _G(party);

	for (uint i = 0; i < party.rosterSize(); ++i) {
		const Character &c = party.rosterEntry(i);
		if (!c.isFree())
			debugPrintf("%2u %-15s class %d alignment %d level %d hp %d/%d gold %d%s\n", i,
				c.name.c_str(), c.classType, c.alignment, c.level, c.hp, c.hpMax, (int)c.gold,
				c.inMaze ? " (in the party)" : "");
	}
	return true;
}

bool Console::Cmd_dump(int argc, const char **argv) {
	dumpResources(*g_engine->getProfile());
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

} // End of namespace Wizardry
