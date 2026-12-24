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

#ifndef ULTIMA_ULTIMA1_DATA_TOWNS_SHOP_H
#define ULTIMA_ULTIMA1_DATA_TOWNS_SHOP_H

#include "common/array.h"
#include "ultima/ultima1/data/towns_roster.h"

namespace Ultima {
namespace Ultima1 {
namespace Data {

enum TownsShopType {
	TSHOP_NONE,
	TSHOP_ARMOUR,
	TSHOP_FOOD,
	TSHOP_WEAPONS,
	TSHOP_MAGIC,
	TSHOP_PUB,
	TSHOP_TRANSPORT
};

/**
 * Goods and prices of the shops in the FM Towns cities. Items are indexes in
 * the character's armour, weapons, spells or vehicles.
 */
class TownsShop {
public:
	static const int kFoodPerPack = 10;

	/** Shop of the counter that a tile belongs to */
	static TownsShopType getType(int tile);

	/** Items sold to the character. Not for transport, food and the pub. */
	static Common::Array<int> getGoods(TownsShopType type, int shop,
		const TownsCharacter &c, bool allSpells);
	/** Items that the character can sell */
	static Common::Array<int> getOffers(TownsShopType type, const TownsCharacter &c);

	static int getPrice(TownsShopType type, int item, const TownsCharacter &c);
	static int getOfferPrice(TownsShopType type, int item, const TownsCharacter &c);
	static int getFoodPrice(const TownsCharacter &c);

	/** Returns false if the character can't afford it */
	static bool pay(TownsCharacter &c, int price);
	static void addItem(TownsShopType type, int item, TownsCharacter &c);
	static void sellItem(TownsShopType type, int item, TownsCharacter &c);
};

} // namespace Data
} // namespace Ultima1
} // namespace Ultima

#endif
