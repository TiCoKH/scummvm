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

#ifndef GOLDBOX_POOLRAD_DATA_POOLRAD_WILDERNESS_MAP_H
#define GOLDBOX_POOLRAD_DATA_POOLRAD_WILDERNESS_MAP_H

#include "common/scummsys.h"

namespace Goldbox {
namespace Poolrad {

static const int kWildernessRows = 36;
static const int kWildernessCols = 44;
static const int kWildernessRegions = 3;
static const int kWildernessSpecialCount = 9;

/** TSpecLoc: a map cell that shows another icon while its quest holds. */
struct WildernessSpecial {
	uint8 col;
	uint8 row;
	uint16 icon;
};

/** wildMap: the overworld, one-based icon ids by [row][column]. */
extern const uint8 kWildernessMap[kWildernessRows][kWildernessCols];
/** wildColOfs: first map column of each wilderness region's window. */
extern const uint8 kWildernessRegionColumns[kWildernessRegions];
/** wildernessSpecialLocations, indexed by the WILD_* constants minus one. */
extern const WildernessSpecial kWildernessSpecials[kWildernessSpecialCount];

} // namespace Poolrad
} // namespace Goldbox

#endif
