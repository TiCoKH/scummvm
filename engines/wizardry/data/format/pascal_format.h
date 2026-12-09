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

#ifndef WIZARDRY_DATA_FORMAT_PASCAL_FORMAT_H
#define WIZARDRY_DATA_FORMAT_PASCAL_FORMAT_H

#include "wizardry/data/format/scenario_format.h"

namespace Wizardry {

/**
 * SCENARIO.DATA of Wizardry I to III: the records of the IBM-PC, or those
 * of the Apple II on the Japanese machines, which carry the names of
 * monsters and items in front
 */
class PascalFormat : public ScenarioFormat {
private:
	bool _keptExperience;
	int16 _itemBase;

public:
	/**
	 * @param keptExperience  The monster records give what each is worth,
	 *                        as in Wizardry II and III
	 * @param itemBase        What the character records add to the id of
	 *                        each item carried: 1000 in Wizardry III
	 */
	PascalFormat(bool keptExperience, int16 itemBase) :
		_keptExperience(keptExperience), _itemBase(itemBase) {}

	void load(const ScenarioFile &file, ScenarioData &data) const override;

	/**
	 * A maze level as the record of the original (MazeLevel::kRecordSize
	 * bytes), which saves store. The bits the record does not use are
	 * written as zero.
	 */
	static void readLevel(const byte *src, MazeLevel &level);
	static void writeLevel(const MazeLevel &level, byte *dst);
};

} // End of namespace Wizardry

#endif
