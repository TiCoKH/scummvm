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

#ifndef WIZARDRY_DATA_FORMAT_NEW_AGE_FORMAT_H
#define WIZARDRY_DATA_FORMAT_NEW_AGE_FORMAT_H

#include "wizardry/data/format/scenario_format.h"

namespace Wizardry {

/**
 * WIZ.DAT of New Age of Llylgamyn (Windows): Wizardry IV and V, and the
 * arranged IV, in records of their own. The fields were matched against
 * the IBM-PC originals.
 */
class NewAgeFormat : public ScenarioFormat {
private:
	bool _wizardry5;

	static void loadLevels(const ScenarioFile &file, ScenarioData &data);
	static void loadMonsters(const ScenarioFile &file, ScenarioData &data);
	static void loadItems(const ScenarioFile &file, ScenarioData &data);
	static void loadAdventurers(const ScenarioFile &file, ScenarioData &data);
	static void loadExperience(const ScenarioFile &file, ScenarioData &data, bool wizardry5);

	static void loadLevelsWizardry5(const ScenarioFile &file, ScenarioData &data);
	static void loadMonstersWizardry5(const ScenarioFile &file, ScenarioData &data);
	static void loadRewardsWizardry5(const ScenarioFile &file, ScenarioData &data);
	static void loadItemsWizardry5(const ScenarioFile &file, ScenarioData &data);
	static void loadSpellTable(const ScenarioFile &file, ScenarioData &data);
	static void loadPeople(const ScenarioFile &file, ScenarioData &data);
	static void loadLevelFlags(const ScenarioFile &file, ScenarioData &data);

public:
	explicit NewAgeFormat(bool wizardry5) : _wizardry5(wizardry5) {}

	void load(const ScenarioFile &file, ScenarioData &data) const override;
	bool loadPlayers(const byte *src, uint size, uint count, ScenarioData &data) const override;

	/**
	 * Wizardry V: a character as the original keeps it in PLAYER.DATA,
	 * which saves store. A free place is left "UNSET".
	 */
	static void makePlayerRecord(const byte *src, byte *dst);
};

} // End of namespace Wizardry

#endif
