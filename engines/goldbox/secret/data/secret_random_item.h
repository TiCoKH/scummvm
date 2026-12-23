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
#ifndef GOLDBOX_SECRET_DATA_SECRET_RANDOM_ITEM_H
#define GOLDBOX_SECRET_DATA_SECRET_RANDOM_ITEM_H

#include "goldbox/data/items/random_item.h"

namespace Goldbox {
namespace Secret {

/** The item type TREASURE rolls for a random item. */
uint8 rollItemType(Data::Items::IItemRollSource &source);

/** GenerateRandomItem: a new item of the type. */
Data::Items::CharacterItem generateItem(uint8 typeIndex,
	Data::Items::IItemRollSource &source);

} // namespace Secret
} // namespace Goldbox

#endif // GOLDBOX_SECRET_DATA_SECRET_RANDOM_ITEM_H
