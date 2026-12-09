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

#ifndef WIZARDRY_DATA_FORMAT_SCENARIO_FORMAT_H
#define WIZARDRY_DATA_FORMAT_SCENARIO_FORMAT_H

#include "wizardry/data/scenario_data.h"
#include "wizardry/detection.h"

namespace Wizardry {

/**
 * The layout of a game's records. A format reads the records a release
 * reader found and fills a ScenarioData, so code outside data/format does
 * not depend on how a release stores them.
 */
class ScenarioFormat {
public:
	virtual ~ScenarioFormat() {}

	/** The format of a game's records. The caller deletes it. */
	static ScenarioFormat *create(GameType game);

	/** What a game adds to the numbers of the items characters carry */
	static int16 itemBase(GameType game);

	/**
	 * Fills @p data from the records. Records of a layout the format does
	 * not know are left out and marked in ScenarioData::unknownLayouts.
	 */
	virtual void load(const ScenarioFile &file, ScenarioData &data) const = 0;

	/**
	 * Wizardry V: the characters, one record after another, which the
	 * original keeps in PLAYER.DATA
	 * @returns false if there are fewer than @p count
	 */
	virtual bool loadPlayers(const byte *src, uint size, uint count, ScenarioData &data) const { return false; }

protected:
	/** Three words: count, sides and bonus */
	static Dice3 readDice(const byte *src);
	/** Three words of four decimal digits, lowest first */
	static int64 readLong(const byte *src);
	/** The same, the words signed */
	static int64 readSignedLong(const byte *src);

	/** The levels of 20 x 20 squares of Wizardry I to IV */
	static void loadLevels(const ScenarioFile &file, ScenarioData &data);
	/** The monsters of Wizardry I to III */
	static void loadMonsters(const ScenarioFile &file, ScenarioData &data, bool keptExperience);
	/** The rewards of Wizardry I to IV, with nine entries */
	static void loadRewards(const ScenarioFile &file, ScenarioData &data);
	/** The items of Wizardry I to IV */
	static void loadItems(const ScenarioFile &file, ScenarioData &data);
	/**
	 * The characters of Wizardry I to IV
	 * @param itemBase  What the records add to the id of each item carried
	 */
	static void loadCharacters(const ScenarioFile &file, ScenarioData &data, int16 itemBase);
	static void loadExperience(const ScenarioFile &file, ScenarioData &data);

	static void readReward(const byte *src, uint entries, Reward &r);

	/** Wizardry V: the characters of PLAYER.DATA, which saves store */
	static bool readPlayersWizardry5(const byte *src, uint size, uint count, ScenarioData &data);
};

} // End of namespace Wizardry

#endif
