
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

#ifndef GOLDBOX_CLASSIC_CONSOLE_H
#define GOLDBOX_CLASSIC_CONSOLE_H

#include "common/platform.h"
#include "goldbox/console.h"

namespace Goldbox {
namespace Poolrad {

class Console : public Goldbox::Console {
private:
	bool cmdFont(int argc, const char **argv);
	bool cmdSymbols(int argc, const char **argv);
	bool cmdGeo(int argc, const char **argv);
	bool cmdWalldef(int argc, const char **argv);
	bool cmdFpview(int argc, const char **argv);
	bool cmdWalldefstate(int argc, const char **argv);
	bool cmdDumpPic(int argc, const char **argv);
	bool cmdDumpIconStore(int argc, const char **argv);
	bool cmdDumpBattlefield(int argc, const char **argv);
	bool cmdSaveAsAmiga(int argc, const char **argv);
	bool cmdSaveAsPC(int argc, const char **argv);
	bool cmdSaveAsPC98(int argc, const char **argv);
	bool saveAs(int argc, const char **argv, Common::Platform platform);
public:
	Console();
	~Console() override {}
};

} // namespace Poolrad
} // namespace Goldbox

#endif
