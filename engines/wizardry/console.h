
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

#ifndef WIZARDRY_CONSOLE_H
#define WIZARDRY_CONSOLE_H

#include "gui/debugger.h"

namespace Wizardry {

class Console : public GUI::Debugger {
private:
	bool Cmd_profile(int argc, const char **argv);
	bool Cmd_dump(int argc, const char **argv);
	bool Cmd_roster(int argc, const char **argv);
	bool Cmd_experience(int argc, const char **argv);
	bool Cmd_roundtrip(int argc, const char **argv);

	/** One line on how many records of a kind came back as they were */
	void reportRecords(const char *what, uint count, const Common::Array<Common::String> &changed);
	/** One line on whether a part of the game came back as it was */
	void reportPart(const char *what, const Common::String &ranges);
public:
	Console();
	~Console() override;
};

} // End of namespace Wizardry

#endif // WIZARDRY_CONSOLE_H
