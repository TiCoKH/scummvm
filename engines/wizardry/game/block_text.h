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

#ifndef WIZARDRY_GAME_BLOCK_TEXT_H
#define WIZARDRY_GAME_BLOCK_TEXT_H

#include "common/array.h"
#include "common/str.h"

namespace Wizardry {

class MessageData;

/**
 * Wizardry V: the texts of the special squares (SPECIAL 9, 14, 17).
 * Codes at the start of a line: % pauses, #x shows picture x, & removes it, \ clears,
 * @ waits for RETURN and clears, $ aligns left, ^ aligns with the line before
 */
class BlockText {
public:
	enum {
		kWidth = 38,          ///< inside the window of SPECIAL 2
		kMostLines = 13,
		kMostWithPicture = 6
	};

	struct Line {
		int x = 0;
		int row = 0;
		Common::String text;
	};

	/** What is on screen until a key or a pause ends it */
	struct Screen {
		Common::Array<Line> lines;
		bool waitKey = false;   ///< PRESS ~ and RETURN; else a pause a key cuts short
		int picture = -1;       ///< 0 none, -1 whatever was shown before
	};

	/** @p wait ends a full window with RETURN, else with a pause */
	static Common::Array<Screen> build(const MessageData &messages, uint first, bool wait);

	/** SPECIAL 17, 2: the lines of the window */
	static int windowLines(const MessageData &messages, uint first);

	/** True if the message after @p id is there (SPECIAL 14 stops at **ERR**) */
	static bool hasLine(const MessageData &messages, uint id);
};

} // End of namespace Wizardry

#endif
