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

// Searching, stealing and dropping things, part of the overworld view
#include "ultima/ultima1/views/fmt/towns_overworld.h"

#include "common/util.h"

namespace Ultima {
namespace Ultima1 {
namespace Views {

static const int MAX_ITEM_COUNT = 255;
static const int CLASS_THIEF = 3;

// Tiles next to the goods in the castles and the shops
static const byte ARMOUR_TILE = 0x44;
static const byte FOOD_TILE = 0x46;
static const byte WEAPON_TILE = 0x48;

// Tiles where dropped pence have an effect. The cities only have the first.
static const byte ATTRIBUTE_TILE = 0x40;
static const byte GIFT_TILE = 0x41;
static const byte HARVEST_TILE = 0x42;

void TownsOverworld::inform() {
	const int WOODS_TILE = 3;

	const Data::TownsCharacter &c = player();
	message("items.inform_and_search");
	if (_dungeon.isActive()) {
		searchDungeon();
		endTurn();
		return;
	}

	const int number = _location.isActive() ?
		Data::TownsLocation::find(_worldX, _worldY) :
		Data::TownsLocation::find(c._mapX, c._mapY);
	if (number != 0) {
		const bool isCity = !Data::TownsLocation::isDungeon(number) &&
			!Data::TownsLocation::isCastle(number) &&
			Data::TownsLocation::getLandmark(number) == Data::TLANDMARK_NONE;
		if (isCity)
			optionalMessage("world.in_the_city_of");
		_messageBox->applyFont();
		print(*_messageBox, Common::String::format("world.location%d", number).c_str());
		if (isCity)
			print(*_messageBox, "world.in_the_city_end");
		_messageBox->advanceLine();
		endTurn();
		return;
	}

	const int terrain = _world.getTerrain(c._mapX, c._mapY);
	if (Data::TownsWorld::isWater(terrain)) {
		message("world.you_are_at_sea");
	} else if (terrain == WOODS_TILE) {
		message("world.you_are_in_woods");
	} else {
		optionalMessage("world.you_are_in_lands");
		_messageBox->applyFont();
		print(*_messageBox, Common::String::format("world.land%d",
			Data::TownsWorld::getContinent(c._mapX, c._mapY)).c_str());
		message("world.land_end");
	}
	endTurn();
}

void TownsOverworld::searchDungeon() {
	_messageBox->applyFont();
	print(*_messageBox, "dungeon.search_find");
	message(_dungeon.findSecretDoor() ? "dungeon.search_secret_door" :
		"dungeon.search_nothing");
}

void TownsOverworld::get() {
	message("items.get");
	if (!_location.isActive()) {
		endTurn();
		return;
	}
	if (!_location.isInCastle()) {
		message("items.get_what");
		endTurn();
		return;
	}

	const byte tile = _location.getTile(player()._mapX, player()._mapY);
	if (tile != ARMOUR_TILE && tile != FOOD_TILE && tile != WEAPON_TILE) {
		message("items.get_nothing_here");
	} else if (!_location.takeAllowedItem()) {
		_messageBox->advanceLine();
		message("king.no_kings_permission");
		message("king.no_kings_permission2");
	} else if (tile == ARMOUR_TILE) {
		findArmour();
	} else if (tile == FOOD_TILE) {
		findFood();
	} else {
		findWeapon();
	}
	endTurn();
}

void TownsOverworld::steal() {
	message("items.steal");
	if (!_location.isActive()) {
		message("items.steal_question");
		endTurn();
		return;
	}

	const byte tile = _location.getTile(player()._mapX, player()._mapY);
	if (tile != ARMOUR_TILE && tile != FOOD_TILE && tile != WEAPON_TILE) {
		message("items.steal_nothing_here");
	} else if (isCaught()) {
		_messageBox->advanceLine();
		message("items.caught");
		_location.setHostile();
	} else if (tile == ARMOUR_TILE) {
		findArmour();
	} else if (tile == FOOD_TILE) {
		findFood();
	} else {
		findWeapon();
	}
	endTurn();
}

bool TownsOverworld::isCaught() {
	const int chance = player()._class == CLASS_THIEF ? 38 : 78;
	return _location.isHostile() || getRandomNumber(1, 255) < chance;
}

void TownsOverworld::findArmour() {
	const int REFLECT_SUIT = 5;

	Data::TownsCharacter &c = player();
	const int item = getRandomNumber(1, ARRAYSIZE(c._armour) - 1);
	_messageBox->advanceLine();
	_messageBox->applyFont();
	print(*_messageBox, "items.find_armour");
	if (item == REFLECT_SUIT)
		print(*_messageBox, "items.find_a");
	_messageBox->advanceLine();
	_messageBox->applyFont();
	print(*_messageBox, Common::String::format("armour_names.long%d", item).c_str());
	message("items.find_armour_end");

	if (c._armour[item] < MAX_ITEM_COUNT)
		++c._armour[item];
}

void TownsOverworld::findFood() {
	const int packs = getRandomNumber(2, 31);
	_messageBox->advanceLine();
	message("items.find_food");
	printNumber(*_messageBox, packs, 1);
	message("items.find_bags_of");
	optionalMessage("items.find_food_end");

	player()._food += packs;
	drawResources();
}

void TownsOverworld::findWeapon() {
	const int AXE = 3;
	const int AMULET = 8;

	Data::TownsCharacter &c = player();
	const int item = getRandomNumber(1, ARRAYSIZE(c._weapons) - 1);
	_messageBox->advanceLine();
	_messageBox->applyFont();
	print(*_messageBox, "items.find_weapon");
	if (item == AXE || item == AMULET)
		print(*_messageBox, "items.find_n");
	_messageBox->advanceLine();
	_messageBox->applyFont();
	print(*_messageBox, Common::String::format("weapon_names.long%d", item).c_str());
	message("items.find_weapon_end");

	if (c._weapons[item] < MAX_ITEM_COUNT)
		++c._weapons[item];
}

void TownsOverworld::drop() {
	if (!_location.isActive()) {
		message("items.drop_question");
		endTurn();
		return;
	}

	message("items.drop_kind");
	_state = kStateDropKind;
	present();
}

void TownsOverworld::handleDropKind(const KeypressMessage &msg) {
	if (msg.ascii == 0)
		return;

	Data::TownsCharacter &c = player();
	switch (msg.keycode) {
	case Common::KEYCODE_a:
		message("items.drop_armour");
		_readyList = { "items.drop", "armour_names.long%d",
			c._armour, ARRAYSIZE(c._armour), &c._readyArmour, 1 };
		break;
	case Common::KEYCODE_w:
		message("items.drop_weapon");
		_readyList = { "items.drop", "weapon_names.long%d",
			c._weapons, ARRAYSIZE(c._weapons), &c._readyWeapon, 1 };
		break;
	case Common::KEYCODE_p:
		_messageBox->applyFont();
		print(*_messageBox, "items.drop_pence");
		_amount.clear();
		_droppingPence = true;
		_state = kStateTradeAmount;
		present();
		return;
	default:
		message("items.drop_nothing");
		_state = kStateWalk;
		endTurn();
		return;
	}

	bool found = false;
	for (int i = _readyList._first; i < _readyList._count; ++i)
		found |= _readyList._amounts[i] != 0;
	if (!found) {
		message("items.drop_none");
		_state = kStateWalk;
		endTurn();
		return;
	}

	listReadyItems();
	_state = kStateDropItem;
	present();
}

void TownsOverworld::handleDropItem(const KeypressMessage &msg) {
	if (msg.ascii == 0)
		return;

	const int item = msg.keycode - Common::KEYCODE_a;
	if (item >= _readyList._first && item < _readyList._count &&
			_readyList._amounts[item] != 0) {
		message(Common::String::format(_readyList._nameKey, item).c_str());
		--_readyList._amounts[item];
		if (item == *_readyList._ready && _readyList._amounts[item] == 0)
			*_readyList._ready = 0;
	} else {
		message("items.drop_none");
	}
	closeReadyList();
}

void TownsOverworld::dropPence() {
	Data::TownsCharacter &c = player();
	const int pence = atoi(_amount.c_str());
	_droppingPence = false;
	skipMessageLine();

	if (pence == 0) {
		message("items.no_pence");
	} else if (pence > c._gold) {
		message("items.not_that_much");
	} else {
		c._gold -= pence;
		if (_location.isInCastle())
			offerInCastle(pence);
		else
			offerInCity(pence);
		drawResources();
		drawAttributes();
	}

	_state = kStateWalk;
	endTurn();
}

void TownsOverworld::offerInCastle(int pence) {
	static int Data::TownsCharacter::*const ATTRIBUTES[] = {
		&Data::TownsCharacter::_strength, &Data::TownsCharacter::_agility,
		&Data::TownsCharacter::_stamina, &Data::TownsCharacter::_charisma,
		&Data::TownsCharacter::_wisdom, &Data::TownsCharacter::_intelligence
	};
	const int MAX_ATTRIBUTE = 99;
	const int MIN_GIFT_PENCE = 10;

	Data::TownsCharacter &c = player();
	const byte tile = _location.getTile(c._mapX, c._mapY);
	if (tile != ATTRIBUTE_TILE && tile != GIFT_TILE && tile != HARVEST_TILE) {
		message("items.offer_ok");
		return;
	}

	message("spells.shazam");
	if (tile == ATTRIBUTE_TILE) {
		const int index = getRandomNumber(0, ARRAYSIZE(ATTRIBUTES) - 1);
		int &attribute = c.*ATTRIBUTES[index];
		attribute = MIN(attribute + pence / 10, MAX_ATTRIBUTE);

		printNumber(*_messageBox, pence / 10, 3);
		message("items.offer_points");
		_messageBox->applyFont();
		print(*_messageBox, Common::String::format("items.attribute%d", index).c_str());
		message("items.offer_points_end");
	} else if (tile == GIFT_TILE) {
		const int item = getRandomNumber(1, ARRAYSIZE(c._weapons) - 1);
		if (pence < MIN_GIFT_PENCE || c._weapons[item] >= MAX_ITEM_COUNT)
			return;

		++c._weapons[item];
		_messageBox->applyFont();
		print(*_messageBox, Common::String::format("weapon_names.weapon%d", item).c_str());
		message("items.offer_weapon_end");
	} else {
		c._food += pence * 3;
		_messageBox->applyFont();
		print(*_messageBox, "items.offer_food");
		printNumber(*_messageBox, pence * 3, 4);
		message("items.offer_food_end");
	}
}

void TownsOverworld::offerInCity(int pence) {
	const int SPELL_CHANCE = 17;
	const int STEAL_SPELL = 4;

	Data::TownsCharacter &c = player();
	if (_location.getTile(c._mapX, c._mapY) != ATTRIBUTE_TILE) {
		message("items.offer_ok");
		return;
	}

	const int hits = pence * 3 / 2;
	c._hits += hits;
	_messageBox->applyFont();
	print(*_messageBox, "items.offer_hits");
	printNumber(*_messageBox, hits, 4);
	message("items.offer_hits_end");

	if (getRandomNumber(1, 255) >= SPELL_CHANCE) {
		message("spells.shazam");
		return;
	}

	int spell = getRandomNumber(2, 8);
	if (spell == STEAL_SPELL)
		++spell;
	++c._spells[spell];
	message("spells.alakazot");
	message(Common::String::format("spells.long%d", spell).c_str());
	optionalMessage("items.offer_spell_end");
}

} // namespace Views
} // namespace Ultima1
} // namespace Ultima
