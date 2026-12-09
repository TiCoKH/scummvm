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

#ifndef WIZARDRY_RESOURCES_MTM_FILE_H
#define WIZARDRY_RESOURCES_MTM_FILE_H

#include "common/array.h"
#include "common/scummsys.h"

namespace Wizardry {

/**
 * A picture pack of the PlayStation Llylgamyn Saga (.MTM): entries one
 * after another on four-byte boundaries, each a PlayStation TIM image,
 * stored as it is or packed by one of three run-length methods.
 */
class MtmFile {
private:
	struct Entry {
		uint32 offset;   ///< of the entry's packed bytes
		uint32 size;     ///< unpacked
		uint32 packed;
		byte method;
	};

	Common::Array<byte> _data;
	Common::Array<Entry> _entries;

public:
	bool open(const char *name);

	uint size() const { return _entries.size(); }

	/**
	 * Unpacks an entry
	 * @returns false for a damaged entry or an unknown method
	 */
	bool entry(uint index, Common::Array<byte> &out) const;
};

} // End of namespace Wizardry

#endif
