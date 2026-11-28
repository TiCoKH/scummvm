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

#ifndef GOLDBOX_CURSE_CURSE_CONSOLE_H
#define GOLDBOX_CURSE_CURSE_CONSOLE_H

#include "goldbox/console.h"

namespace Goldbox {
namespace Curse {

class CurseRulesProvider;

class Console : public Goldbox::Console {
public:
	Console();

private:
	/** tables [spells|thac0|xp|slots|saves|thief|races|ages|classes]. */
	bool cmdTables(int argc, const char **argv);
	/** checkchar <file>: load a character record, write it back, list changes. */
	bool cmdCheckChar(int argc, const char **argv);
	/**
	 * checksave <slot>: load SAVGAM<slot>.DAT into the game, build the file
	 * again and list what differs.
	 */
	bool cmdCheckSave(int argc, const char **argv);

	void printSpells(const CurseRulesProvider &rules);
	void printClasses(const CurseRulesProvider &rules, const Common::String &what);
	void printRaces(const CurseRulesProvider &rules, const Common::String &what);
};

} // namespace Curse
} // namespace Goldbox

#endif // GOLDBOX_CURSE_CURSE_CONSOLE_H
