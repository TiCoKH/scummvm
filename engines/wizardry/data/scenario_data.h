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

#ifndef WIZARDRY_DATA_SCENARIO_DATA_H
#define WIZARDRY_DATA_SCENARIO_DATA_H

#include "common/array.h"
#include "common/str.h"
#include "wizardry/game/block_maze.h"
#include "wizardry/game/character.h"
#include "wizardry/game/items.h"
#include "wizardry/game/maze.h"
#include "wizardry/game/monsters.h"
#include "wizardry/game/treasure.h"
#include "wizardry/resources/scenario_file.h"

namespace Wizardry {

/**
 * Everything a scenario holds, whatever the release stores it in. A
 * ScenarioFormat fills it from the files; the game reads only this.
 */
struct ScenarioData {
	enum {
		kClasses = 8,
		kExperienceLevels = 13,   ///< what each further level costs, then levels 2 to 13
		kSpells = 64,
		kFlagLevels = 8,
		kFlagWords = 4
	};

	/** Wizardry IV: what an adventurer's record adds to the character */
	struct Adventurer {
		int16 picture = 0;
		int16 next = 0;   ///< the adventurer who comes along, or -1
	};

	/** Wizardry V: the spell table of the first record (globals 1852 to 1937) */
	struct SpellTable {
		uint16 hashes[kSpells] = {};
		byte levels[kSpells] = {};
		byte targets[kSpells] = {};
	};

	Common::String title;

	Common::Array<MazeLevel> levels;        ///< Wizardry I to IV
	Common::Array<BlockMaze> blockLevels;   ///< Wizardry V
	/** Wizardry IV: the record of the level whose state a save game keeps, for its padding */
	Common::Array<byte> stateLevelRecord;
	Common::Array<Monster> monsters;
	Common::Array<Reward> rewards;
	Common::Array<Item> items;

	/** The roster a game starts with; Wizardry IV: the adventurers */
	Common::Array<Character> characters;
	Common::Array<Adventurer> adventurers;   ///< Wizardry IV, one for each character

	bool hasExperience = false;
	int64 experience[kClasses][kExperienceLevels] = {};

	// Wizardry V only
	bool hasSpellTable = false;
	SpellTable spellTable;
	/** The people met: their records as the meetings read and change them */
	Common::Array<Common::Array<byte> > people;
	uint16 levelFlags[kFlagLevels][kFlagWords] = {};   ///< globals 1816
	uint64 killedPeople = 0;                         ///< globals 1848

	/** A bit for each RecordType whose records are of no layout the format knows */
	uint32 unknownLayouts = 0;

	void clear() { *this = ScenarioData(); }

	bool knowsLayout(RecordType type) const { return !(unknownLayouts & (1 << type)); }

	/** The number of maze levels */
	uint levelCount() const { return levels.empty() ? blockLevels.size() : levels.size(); }
};

} // End of namespace Wizardry

#endif
