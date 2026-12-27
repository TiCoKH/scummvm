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

#ifndef WIZARDRY_GAME_BLOCK_CAMP_SPELLS_H
#define WIZARDRY_GAME_BLOCK_CAMP_SPELLS_H

#include "common/array.h"
#include "common/str.h"
#include "wizardry/game/block_spells.h"
#include "wizardry/game/camp_spells.h"
#include "wizardry/game/maze.h"
#include "wizardry/game/party.h"

namespace Wizardry {

struct BlockMazeState;

/** Wizardry V's spells in camp (CAMP 12 to 21) */
class BlockCampSpells {
public:
	/** True if the spell does something in camp (CAMP 23) */
	static bool isCampSpell(int spell);

	static bool needsTarget(int spell);

	/** CAMP 17 */
	static bool canCast(const Character &c, const BlockSpells &spells, int spell);

	/** CAMP 23; the spell of an item uses up no casting */
	static CampSpells::Result cast(Party &party, uint caster, int spell, const BlockSpells &spells, uint target,
		BlockMazeState &maze, bool fromItem = false);

	/** CAMP 52: DUMAPIC's lines */
	static Common::Array<Common::String> position(const MessageData &messages, const BlockMazeState &state);

	/** CAMP 51: KANDI's lines. The first is "^ IS...". */
	static Common::Array<Common::String> locateBody(const MessageData &messages, const Party &party,
		const ScenarioData &scenario, const BlockMazeState &state, const Common::String &name);

	/** UTILITIE 2 and 3: MALOR cast in camp */
	static Maze::MalorResult malor(const MessageData &messages, Party &party, const ScenarioData &scenario,
		BlockMazeState &state, int east, int north, int up, Common::Array<Common::String> &lines);

	/** CAMP 22: the favours IHALON may bestow on someone, 1 to 8 */
	static Common::Array<int> favours(const Character &c);

	/** CAMP 22 */
	static void bestow(Character &c, int favour);
};

} // End of namespace Wizardry

#endif
