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

#ifndef WIZARDRY_GAME_TRANSFER_H
#define WIZARDRY_GAME_TRANSFER_H

#include "common/array.h"
#include "wizardry/game/character.h"

namespace Wizardry {

/**
 * Characters on their way from one scenario to another. The original
 * wrote them straight into the roster on the other scenario disk; here
 * they wait in one file in the save folder, which all Wizardry games
 * share, until the other game takes them in.
 *
 * The file: "WZMV", a version word, a count word, and for each character
 * the game it comes from (a byte), a byte left zero, and its 208-byte
 * record as in the scenario file.
 */
class TransferFile {
public:
	enum {
		kMaxEntries = 20
	};

	struct Entry {
		uint8 game;   ///< GameType it was sent from
		Character character;
	};

	static const char *const FILE_NAME;

	Common::Array<Entry> _entries;

	/**
	 * Reads the file. No file is an empty one.
	 * @returns false if it is there but cannot be read
	 */
	bool load();

	/**
	 * Writes the file, or removes it when nobody waits in it
	 */
	bool save() const;

	bool isFull() const { return _entries.size() >= kMaxEntries; }
};

} // End of namespace Wizardry

#endif
