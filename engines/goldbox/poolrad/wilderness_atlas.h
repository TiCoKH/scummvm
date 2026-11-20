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
 * Assisted-by: Claude:claude-opus-4.6
 */

#ifndef GOLDBOX_POOLRAD_WILDERNESS_ATLAS_H
#define GOLDBOX_POOLRAD_WILDERNESS_ATLAS_H

#include "common/scummsys.h"

namespace Common {
class SeekableReadStream;
}

namespace Goldbox {
namespace Poolrad {

/**
 * The Pool of Radiance overworld: one 44x36 map of one-based icon ids, of
 * which the three wilderness areas are 16-column windows starting at the
 * region columns (0/13/26), plus nine special squares that show another icon
 * while their quest condition holds.
 *
 * The tables live in the game program (START.EXE, the Amiga "program"). Their
 * offsets differ between releases, so load() finds them by their layout: the
 * map is directly followed by the three region columns, and the special
 * squares are nine (x, y, icon) words on the map that differ from the map's
 * own icon.
 */
class WildernessAtlas {
public:
	static const int kCols = 44;
	static const int kRows = 36;
	static const int kRegions = 3;
	static const int kSpecialCount = 9;

	WildernessAtlas();

	/**
	 * Read the tables from the game program. @p bigEndian selects the word
	 * order of the special squares (Amiga). Returns false, and stays empty,
	 * when the map is not found.
	 */
	bool load(Common::SeekableReadStream &program, bool bigEndian);
	void clear();

	bool isLoaded() const { return _loaded; }
	bool hasSpecials() const { return _hasSpecials; }

	/** One-based icon id at a cell, 0 when out of range or not loaded. */
	uint8 terrainIdAt(int atlasX, int atlasY) const;

	/** First map column of a wilderness region (0..2). */
	uint8 regionColumn(int region) const;

	/**
	 * Index (0..8) of the special square at a cell, or -1. @p icon receives
	 * its other one-based icon id (up to 256).
	 */
	int specialAt(int atlasX, int atlasY, uint16 &icon) const;

private:
	struct Special {
		uint8 col;
		uint8 row;
		uint16 icon;
	};

	bool findMap(const byte *data, uint32 size);
	bool findSpecials(const byte *data, uint32 size, bool bigEndian);

	bool _loaded;
	bool _hasSpecials;
	uint8 _grid[kRows * kCols];
	uint8 _columns[kRegions];
	Special _specials[kSpecialCount];
};

} // namespace Poolrad
} // namespace Goldbox

#endif // GOLDBOX_POOLRAD_WILDERNESS_ATLAS_H
