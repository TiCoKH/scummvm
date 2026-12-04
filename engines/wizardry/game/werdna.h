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

#ifndef WIZARDRY_GAME_WERDNA_H
#define WIZARDRY_GAME_WERDNA_H

#include "wizardry/game/character.h"
#include "wizardry/game/maze.h"

namespace Wizardry {

/**
 * Wizardry IV: a new game, as SHOPS 6 of the original sets it up. Werdna
 * goes alone for now; the monsters he summons are still to come.
 */
class Werdna {
public:
	/** Werdna as he wakes in his tomb, a mage of level 0 */
	static Character create();

	/** Where he wakes: level 11, square 10/9, facing west */
	static MazeState startPosition();
};

} // End of namespace Wizardry

#endif
