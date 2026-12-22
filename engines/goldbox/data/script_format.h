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

#ifndef GOLDBOX_DATA_SCRIPT_FORMAT_H
#define GOLDBOX_DATA_SCRIPT_FORMAT_H

#include "common/scummsys.h"
#include "common/str.h"

namespace Goldbox {
namespace Data {

/**
 * How a game's scripts are laid out, enough to follow them without running.
 * Only for checking data files; the VM asks the game's GameConfig.
 */
struct ScriptFormat {
	static const uint kOpcodeCount = 0x4D;
	static const uint8 kUndefined = 0xFF;    ///< No such opcode in this game
	static const uint8 kMoreOperands = 0x80; ///< Then as many as the last one says
	static const uint8 kNoOpcode = 0xFF;

	uint16 origin;      ///< VM address of a script's first byte
	uint8 endOpcode;    ///< Ends the script besides EXIT, or kNoOpcode
	bool longOperands;  ///< Operand kinds 4 and 5 (Buck Rogers)
	uint8 operands[kOpcodeCount];
};

/** The script format of a game by its id ("curse"); false if not known. */
bool getScriptFormat(const Common::String &gameId, ScriptFormat &format);

/** What following a script found. */
struct ScriptCheck {
	uint instructions = 0;
	uint dataTables = 0;             ///< Data found behind an ON GOTO
	const char *problem = nullptr;   ///< nullptr when the script is sound
	uint16 address = 0;              ///< VM address of the problem
	uint16 from = 0;                 ///< Instruction that led there, or 0
};

/**
 * Follow a script from its five entry points and decode every instruction
 * that can be reached. code starts at the format's origin, after the two
 * bytes that precede a script in its DAX block.
 */
ScriptCheck checkScript(const ScriptFormat &format, const uint8 *code,
	uint32 size);

} // namespace Data
} // namespace Goldbox

#endif // GOLDBOX_DATA_SCRIPT_FORMAT_H
