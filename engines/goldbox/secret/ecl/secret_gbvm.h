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
#ifndef GOLDBOX_SECRET_ECL_SECRET_GBVM_H
#define GOLDBOX_SECRET_ECL_SECRET_GBVM_H

#include "common/scummsys.h"

namespace Goldbox {

namespace ECL {
class AddressSpace;
class SyscallHandler;
} // namespace ECL

namespace Secret {

/**
 * SpecialReadZ1: DAT bank cells that read the selected character or game
 * state. @p offset is relative to $7C00.
 * @return false for a plain memory cell
 */
bool readSpecialCell(const ECL::AddressSpace &memory, uint16 offset, uint16 &value);

/**
 * SpecialWriteZ1, as far as the shared VM doesn't apply it.
 * @return false for a cell the shared VM handles
 */
bool writeSpecialCell(uint16 offset, uint16 value);

/** LOAD CHARACTER asked for a number past the list; the status reads 0. */
void setCharacterNotFound(bool notFound);

} // namespace Secret
} // namespace Goldbox

#endif // GOLDBOX_SECRET_ECL_SECRET_GBVM_H
