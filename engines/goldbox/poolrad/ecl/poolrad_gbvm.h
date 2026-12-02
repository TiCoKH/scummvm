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

#ifndef GOLDBOX_POOLRAD_ECL_POOLRAD_GBVM_H
#define GOLDBOX_POOLRAD_ECL_POOLRAD_GBVM_H

#include "common/scummsys.h"

namespace Goldbox {
namespace Poolrad {

/** First VM address of the DAT bank (GBVM zone 1). */
static const uint16 kDatBankFirst = 0x6B00;
static const uint16 kDatBankLast = 0x6EFF;

/**
 * SpecialReadZ1: DAT bank cells that read the selected character or game
 * state instead of memory. @p offset is relative to $6B00.
 * @return false for a plain memory cell
 */
bool readSpecialDatCell(uint16 offset, uint16 &value);

/**
 * The SpecialWriteZ1 effects the shared VM doesn't apply: memorized spell
 * slots, the XP fields and the resource disk. Memory is written as usual.
 */
void writeSpecialDatCell(uint16 offset, uint16 value);

} // namespace Poolrad
} // namespace Goldbox

#endif
