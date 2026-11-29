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

#ifndef GOLDBOX_CURSE_COPY_PROTECTION_H
#define GOLDBOX_CURSE_COPY_PROTECTION_H

#include "common/scummsys.h"

namespace Goldbox {
namespace Curse {

/** One translation wheel question of CopyProtection. */
struct WheelQuestion {
	uint8 espruar = 0;   ///< Espruar rune tile, of 26
	uint8 dethek = 0;    ///< Dethek rune tile, of 22
	uint8 pathStyle = 0; ///< Path pattern, of 3
	uint8 box = 1;       ///< Box number asked for, 1-6
	char answer = 0;     ///< The character the wheel shows there
};

static const uint8 kEspruarRunes = 26;
static const uint8 kDethekRunes = 22;
/** Wrong answers before the game ends. */
static const uint8 kWheelAttempts = 3;

/** A random question, with its answer from the wheel. */
WheelQuestion rollWheelQuestion();

/** The path pattern shown for a path style. */
const char *wheelPath(uint8 pathStyle);

} // namespace Curse
} // namespace Goldbox

#endif // GOLDBOX_CURSE_COPY_PROTECTION_H
