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

#ifndef WIZARDRY_GAME_MESSAGE_LINES_H
#define WIZARDRY_GAME_MESSAGE_LINES_H

#include "common/array.h"
#include "common/str.h"

namespace Wizardry {

/**
 * What a fight or a chest has to tell, as screens shown one after the
 * other. A screen has one or more lines.
 */
class MessageLines {
public:
	typedef Common::Array<Common::String> Screen;

private:
	Common::Array<Screen> _screens;

public:
	/** COMBAT 4: starts a new screen with this line */
	void addLine(const Common::String &line);

	/**
	 * COMBAT 3: goes below the line addLine() put there. What already
	 * stood below it is shown first, on a screen of its own.
	 */
	void addNext(const Common::String &line);

	/** One more line on the last screen, whatever is there */
	void addRow(const Common::String &line);

	void clear() { _screens.clear(); }
	bool empty() const { return _screens.empty(); }
	uint size() const { return _screens.size(); }
	const Screen &operator[](uint index) const { return _screens[index]; }
};

} // End of namespace Wizardry

#endif // WIZARDRY_GAME_MESSAGE_LINES_H
