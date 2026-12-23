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
#ifndef GOLDBOX_CLASSIC_ECL_CHARACTER_CELLS_H
#define GOLDBOX_CLASSIC_ECL_CHARACTER_CELLS_H

#include "common/scummsys.h"

namespace Goldbox {

namespace Data {
class ADnDCharacter;
} // namespace Data

namespace Classic {

/**
 * FindCurCharIdx: the selected character's place in the creature list, the
 * list length when it isn't there.
 */
uint16 selectedCharacterIndex();

/** SpecialReadZ1 $2CF: the loyalty base of a charisma score. */
uint16 loyaltyBase(uint8 charisma);

/** SpecialReadZ1 $A5-$AC: thief skill @p index (0-7) in record order. */
uint16 thiefSkillCell(const Data::ADnDCharacter &character, uint index);

} // namespace Classic
} // namespace Goldbox

#endif // GOLDBOX_CLASSIC_ECL_CHARACTER_CELLS_H
