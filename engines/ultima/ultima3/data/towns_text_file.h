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

#ifndef ULTIMA_ULTIMA3_DATA_TOWNS_TEXT_FILE_H
#define ULTIMA_ULTIMA3_DATA_TOWNS_TEXT_FILE_H

#include "common/ptr.h"
#include "common/str.h"
#include "common/stream.h"

namespace Ultima {
namespace Ultima3 {
namespace Data {

enum TownsLoadResult {
	TLOAD_OK,
	TLOAD_MISSING,
	TLOAD_DAMAGED
};

/**
 * One of the text files that the FM Towns version keeps on its user disk,
 * with a value in each line. They are saved as ScummVM savegame files in the
 * same format, which are used from then on instead of the ones in the game
 * folder. Like the original, reading goes by the order of the lines.
 */
class TownsTextFile {
public:
	static bool exists(const char *fileName);

	/** Read a file. The first line has to begin like the title. */
	TownsLoadResult load(const char *fileName, const char *title);
	/** Start a new file */
	void create(const char *title);
	/** Write the new file */
	bool save(const char *fileName) const;
	/** Copy a savegame file that has more than could be loaded */
	static void backUp(const char *fileName);

	/** True if there were not enough lines */
	bool isDamaged() const { return _isDamaged; }

	/** These read or write the next line */
	void syncText(const Common::String &name, Common::String &value);
	void syncNumber(const Common::String &name, int &value, int digits = 1);
	void syncLetter(const Common::String &name, int &value);
	/** Letter for a number, starting with A */
	void syncIndex(const Common::String &name, int &value);
	/** YES for 1 and NO for 0 */
	void syncFlag(const Common::String &name, int &value);

private:
	Common::ScopedPtr<Common::SeekableReadStream> _input;
	Common::String _output;
	bool _isDamaged = false;

	bool isSaving() const { return !_input; }
	void writeLine(const Common::String &name, const Common::String &value);
	Common::String readValue();
	static Common::String getSaveName(const char *fileName);
};

} // namespace Data
} // namespace Ultima3
} // namespace Ultima

#endif
