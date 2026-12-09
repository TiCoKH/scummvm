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

#ifndef WIZARDRY_DATA_FORMAT_SAGA_FORMAT_H
#define WIZARDRY_DATA_FORMAT_SAGA_FORMAT_H

#include "wizardry/data/format/scenario_format.h"

namespace Wizardry {

/**
 * WIZ.DAT of the Llylgamyn Saga (PlayStation): Wizardry I to III in records
 * of their own, mostly bytes where the original has words. The fields were
 * matched against the IBM-PC originals.
 */
class SagaFormat : public ScenarioFormat {
private:
	bool _keptExperience;

	static void loadLevels(const ScenarioFile &file, ScenarioData &data);
	static void loadMonsters(const ScenarioFile &file, ScenarioData &data, bool keptExperience);
	static void loadRewards(const ScenarioFile &file, ScenarioData &data);
	static void loadItems(const ScenarioFile &file, ScenarioData &data);
	static void loadCharacters(const ScenarioFile &file, ScenarioData &data);

public:
	/**
	 * @param keptExperience  The monster records give what each is worth,
	 *                        as in Wizardry II and III
	 */
	explicit SagaFormat(bool keptExperience) : _keptExperience(keptExperience) {}

	void load(const ScenarioFile &file, ScenarioData &data) const override;
};

} // End of namespace Wizardry

#endif
