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
 * Characters moving between scenarios, in a file all Wizardry games share.
 * "WZMV", version, count, then for each: game (byte), zero (byte) and its record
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

	static const char *const kFileName;

	Common::Array<Entry> _entries;

	/** No file is an empty one */
	bool load();

	/** Removes the file when nobody waits in it */
	bool save() const;

	bool isFull() const { return _entries.size() >= kMaxEntries; }

	/** GAMEUTIL 19 */
	static Character toWizardry5(const Character &c);

	/** GAMEUTIL 21 */
	static Character fromWizardry5(const Character &c);
};

} // End of namespace Wizardry

#endif
