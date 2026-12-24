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

#include "ultima/ultima1/data/towns_shop.h"

#include "common/util.h"

namespace Ultima {
namespace Ultima1 {
namespace Data {

static const int MAX_ITEM_COUNT = 255;
static const int CLASS_WIZARD = 2;
static const int SPELL_STEAL = 4;
// As many as fit in the box
static const uint MAX_WEAPON_OFFERS = 7;

TownsShopType TownsShop::getType(int tile) {
	switch (tile) {
	case 0x43:
	case 0x44:
		return TSHOP_ARMOUR;
	case 0x45:
	case 0x46:
		return TSHOP_FOOD;
	case 0x47:
	case 0x48:
		return TSHOP_WEAPONS;
	case 0x49:
		return TSHOP_MAGIC;
	case 0x4a:
		return TSHOP_PUB;
	case 0x4b:
		return TSHOP_TRANSPORT;
	default:
		return TSHOP_NONE;
	}
}

Common::Array<int> TownsShop::getGoods(TownsShopType type, int shop,
		const TownsCharacter &c, bool allSpells) {
	int first = 1, last = 0, step = 2;

	switch (type) {
	case TSHOP_ARMOUR:
		last = c._turnCount > 3000 ? 5 : 3;
		step = 1;
		break;
	case TSHOP_WEAPONS:
		// Each city only has every other weapon
		first = shop % 2 ? 1 : 2;
		last = first + 2 + MIN(c._turnCount / 1500, 3) * 2;
		break;
	case TSHOP_MAGIC:
		first = shop % 2 ? 2 : 1;
		last = first + ((allSpells || c._class == CLASS_WIZARD) ? 8 : 4);
		break;
	default:
		break;
	}

	Common::Array<int> goods;
	for (int i = first; i <= last; i += step) {
		if (type != TSHOP_MAGIC || i != SPELL_STEAL)
			goods.push_back(i);
	}
	return goods;
}

Common::Array<int> TownsShop::getOffers(TownsShopType type, const TownsCharacter &c) {
	Common::Array<int> offers;
	if (type == TSHOP_WEAPONS) {
		for (int i = 1; i < ARRAYSIZE(c._weapons) && offers.size() < MAX_WEAPON_OFFERS; ++i) {
			if (c._weapons[i])
				offers.push_back(i);
		}
	} else if (type == TSHOP_ARMOUR) {
		for (int i = 1; i < ARRAYSIZE(c._armour); ++i) {
			if (c._armour[i])
				offers.push_back(i);
		}
	}
	return offers;
}

int TownsShop::getPrice(TownsShopType type, int item, const TownsCharacter &c) {
	switch (type) {
	case TSHOP_ARMOUR:
		return (200 - c._intelligence) / 4 * item;
	case TSHOP_WEAPONS:
		return item * item * (255 - c._intelligence) / 256 + 5;
	case TSHOP_MAGIC:
		return (200 - c._wisdom) / 32 * item;
	case TSHOP_TRANSPORT:
		return item * item * ((200 - c._intelligence) / 5);
	default:
		return 0;
	}
}

int TownsShop::getOfferPrice(TownsShopType type, int item, const TownsCharacter &c) {
	if (type == TSHOP_WEAPONS)
		return item * item * (c._charisma + 40) / 256 + 1;
	return c._charisma / 4 * item;
}

int TownsShop::getFoodPrice(const TownsCharacter &c) {
	return 5 - c._intelligence / 20;
}

bool TownsShop::pay(TownsCharacter &c, int price) {
	if (c._gold < price)
		return false;
	c._gold -= price;
	return true;
}

void TownsShop::addItem(TownsShopType type, int item, TownsCharacter &c) {
	int *items = type == TSHOP_ARMOUR ? c._armour :
		(type == TSHOP_WEAPONS ? c._weapons : c._spells);
	if (items[item] < MAX_ITEM_COUNT)
		++items[item];
}

void TownsShop::sellItem(TownsShopType type, int item, TownsCharacter &c) {
	c._gold += getOfferPrice(type, item, c);
	if (type == TSHOP_ARMOUR) {
		--c._armour[item];
		if (c._readyArmour == item)
			c._readyArmour = 0;
	} else {
		--c._weapons[item];
		if (c._readyWeapon == item)
			c._readyWeapon = 0;
	}
}

} // namespace Data
} // namespace Ultima1
} // namespace Ultima
