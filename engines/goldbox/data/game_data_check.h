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

#ifndef GOLDBOX_DATA_GAME_DATA_CHECK_H
#define GOLDBOX_DATA_GAME_DATA_CHECK_H

#include "common/fs.h"
#include "common/str-array.h"
#include "common/str.h"

namespace Goldbox {
namespace Data {

/**
 * Unpack every block of every DAX file in a DOS game's folder, identify the
 * pictures and follow the scripts. Works for games the engine can't run yet.
 * @param gameId "curse", for the script format
 * @param report The lines to show: a summary, then the problems
 * @return true if there were files and no problems
 */
bool checkGameData(const Common::FSNode &folder, const Common::String &gameId,
	Common::StringArray &report);

} // namespace Data
} // namespace Goldbox

#endif // GOLDBOX_DATA_GAME_DATA_CHECK_H
