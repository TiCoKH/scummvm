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

#ifndef WIZARDRY_DATA_FORMAT_DRAGON_FORMAT_H
#define WIZARDRY_DATA_FORMAT_DRAGON_FORMAT_H

#include "wizardry/data/format/scenario_format.h"

namespace Wizardry {

/**
 * The records of Wizardry IV (SCENARIO.DATA) and V (DRAGON.DATA), which
 * the scenario file unpacks. IV changes only the monsters of I to III;
 * V changes every record, splits a level in two and keeps the
 * characters in PLAYER.DATA.
 */
class DragonFormat : public ScenarioFormat {
private:
	bool _wizardry5;

	static void loadMonstersWizardry4(const ScenarioFile &file, ScenarioData &data);
	static void loadAdventurers(const ScenarioFile &file, ScenarioData &data);

	static void loadLevelsWizardry5(const ScenarioFile &file, ScenarioData &data);
	static void loadMonstersWizardry5(const ScenarioFile &file, ScenarioData &data);
	static void loadRewardsWizardry5(const ScenarioFile &file, ScenarioData &data);
	static void loadItemsWizardry5(const ScenarioFile &file, ScenarioData &data);
	static void loadSpellTable(const ScenarioFile &file, ScenarioData &data);
	static void loadPeople(const ScenarioFile &file, ScenarioData &data);
	static void loadLevelFlags(const ScenarioFile &file, ScenarioData &data);

public:
	explicit DragonFormat(bool wizardry5) : _wizardry5(wizardry5) {}

	void load(const ScenarioFile &file, ScenarioData &data) const override;
	bool loadPlayers(const byte *src, uint size, uint count, ScenarioData &data) const override;

	/**
	 * A maze level as the original's two records, one after the other
	 * (BlockMaze::kDataSize bytes), as it writes them back (REWARDS 11,
	 * 12) and saves store them. The bits the records do not use are
	 * written as zero.
	 */
	static void readLevel(const byte *src, BlockMaze &level);
	static void writeLevel(const BlockMaze &level, byte *dst);
};

} // End of namespace Wizardry

#endif
