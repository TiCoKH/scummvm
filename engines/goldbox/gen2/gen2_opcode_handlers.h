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

#ifndef GOLDBOX_GEN2_GEN2_OPCODE_HANDLERS_H
#define GOLDBOX_GEN2_GEN2_OPCODE_HANDLERS_H

#include "common/scummsys.h"

namespace Goldbox {
namespace Gen2 {

/** CALL's machine code addresses that moved between the games. */
struct CallAddresses {
	uint16 redrawView;
	uint16 sound;
};

/**
 * Override the baseline opcodes these games' EclVm runs differently. Call
 * after the baseline table and handlers are registered.
 */
void registerGen2Opcodes(const CallAddresses &calls);

} // namespace Gen2
} // namespace Goldbox

#endif // GOLDBOX_GEN2_GEN2_OPCODE_HANDLERS_H
