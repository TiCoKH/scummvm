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

#include "ultima/ultima3/views/fmt/towns_overworld.h"

#include "ultima/ultima3/ultima3.h"

namespace Ultima {
namespace Ultima3 {
namespace Views {

using Data::TownsItems;

static const int BRIBE = 100;

enum HandKind {
	kHandFood,
	kHandGold,
	kHandTools,
	kHandWeapons,
	kHandArmour
};

void TownsOverworld::handFrom(int index) {
	if (index == kNoAnswer) {
		message("common.pass");
		return;
	}
	_actor = index;
	printText("hand.to_whom");
	askPlayer(&TownsOverworld::handTo, false);
}

void TownsOverworld::handTo(int index) {
	if (index == kNoAnswer) {
		message("common.pass");
		return;
	}

	_receiver = index;
	message("hand.f_food");
	message("hand.g_gold");
	message("hand.e_equipment");
	message("hand.w_weapon");
	message("hand.a_armour");
	printText("hand.select");
	askLetter(&TownsOverworld::chooseHandKind, "FGEWA", Shared::kEffectWhat);
}

void TownsOverworld::chooseHandKind(int kind) {
	static const char *const NAME_KEYS[] = {
		"hand.food", "hand.gold", "hand.equipment", "hand.weapon", "hand.armour"
	};
	if (kind == kNoAnswer) {
		message("common.pass");
		return;
	}

	_handKind = kind;
	message(NAME_KEYS[kind]);
	switch (kind) {
	case kHandFood:
		printText("hand.how_many");
		askNumber(&TownsOverworld::handFood, 4);
		break;
	case kHandGold:
		printText("hand.how_much");
		askNumber(&TownsOverworld::handGold, 4);
		break;
	case kHandTools:
		message("hand.header");
		message("hand.g_gems");
		message("hand.k_keys");
		message("hand.p_powder");
		message("hand.t_torches");
		printText("hand.select");
		askLetter(&TownsOverworld::chooseHandItem, "GKPT", Shared::kEffectWhat);
		break;
	default: {
		const bool isArmour = kind == kHandArmour;
		Common::String letters;
		for (int i = 1; i <= getLastItem(isArmour); ++i)
			letters += (char)('A' + i);
		printText(isArmour ? "hand.armour_question" : "hand.weapon_question");
		askLetter(&TownsOverworld::chooseHandItem, letters, Shared::kEffectWhat);
		break;
	}
	}
}

void TownsOverworld::handFood(int amount) {
	Data::TownsCharacter &giver = party().member(_actor);
	Data::TownsCharacter &receiver = party().member(_receiver);
	const int food = amount * Data::TOWNS_FOOD_UNIT;

	if (amount <= 0) {
		message("common.pass");
	} else if (giver._food < food) {
		sound().playEffect(Shared::kEffectFuzz);
		message("hand.not_enough");
	} else if (receiver._food + food > Data::TOWNS_MAX_FOOD) {
		sound().playEffect(Shared::kEffectFuzz);
		message("hand.too_many");
	} else {
		giver._food -= food;
		receiver._food += food;
		drawPlayer(_actor);
		drawPlayer(_receiver);
	}
}

void TownsOverworld::handGold(int amount) {
	Data::TownsCharacter &giver = party().member(_actor);
	Data::TownsCharacter &receiver = party().member(_receiver);

	if (amount <= 0) {
		message("common.pass");
	} else if (giver._gold < amount) {
		sound().playEffect(Shared::kEffectFuzz);
		message("hand.not_enough_gold");
	} else if (receiver._gold + amount > Data::TOWNS_MAX_GOLD) {
		sound().playEffect(Shared::kEffectFuzz);
		message("hand.too_much_gold");
	} else {
		giver._gold -= amount;
		receiver._gold += amount;
	}
}

void TownsOverworld::chooseHandItem(int item) {
	static const char *const TOOL_KEYS[] = {
		"hand.gems", "hand.keys", "hand.powder", "hand.torches"
	};
	if (item == kNoAnswer) {
		message("common.pass");
		return;
	}

	if (_handKind == kHandTools) {
		_item = item;
		message(TOOL_KEYS[item]);
	} else {
		_item = item + 1;
		message(_handKind == kHandArmour ? TownsItems::getArmourKey(_item) :
			TownsItems::getWeaponKey(_item));
	}
	printText("hand.how_many_max");
	printNumber(*_messageBox, getHandItem(party().member(_actor)), 2);
	printText("hand.how_many_end");
	askNumber(&TownsOverworld::handItems, 2);
}

int &TownsOverworld::getHandItem(Data::TownsCharacter &c) const {
	if (_handKind == kHandWeapons)
		return c._weapons[_item];
	if (_handKind == kHandArmour)
		return c._armours[_item];

	switch (_item) {
	case 0:
		return c._gems;
	case 1:
		return c._keys;
	case 2:
		return c._powders;
	default:
		return c._torches;
	}
}

void TownsOverworld::handItems(int amount) {
	int &given = getHandItem(party().member(_actor));
	int &received = getHandItem(party().member(_receiver));

	if (amount <= 0) {
		message("common.pass");
	} else if (given < amount) {
		sound().playEffect(Shared::kEffectFuzz);
		message("hand.not_enough_2");
	} else if (received + amount > TownsItems::kMaxOwned) {
		sound().playEffect(Shared::kEffectFuzz);
		message("hand.too_many");
	} else {
		given -= amount;
		received += amount;
	}
}

void TownsOverworld::joinGold(int index) {
	if (index == kNoAnswer) {
		message("common.pass");
		return;
	}

	int &gold = party().member(index)._gold;
	for (int i = 0; i < Data::TOWNS_PARTY_SIZE; ++i) {
		int &other = party().member(i)._gold;
		if (i == index)
			continue;
		if (gold + other > Data::TOWNS_MAX_GOLD) {
			sound().playEffect(Shared::kEffectBump);
			message("join.no_room");
			break;
		}
		gold += other;
		other = 0;
	}
	_messageBox->applyFont();
	printNumber(*_messageBox, gold, 4);
	message("join.gold_joined");
}

void TownsOverworld::modifyOrder(int index) {
	if (index == kNoAnswer) {
		message("common.pass");
		return;
	}
	_actor = index;
	printText("modify.with_whom");
	askPlayer(&TownsOverworld::exchangeWith, true);
}

void TownsOverworld::exchangeWith(int index) {
	if (index == kNoAnswer) {
		message("common.pass");
		return;
	}
	if (index == _actor) {
		sound().playEffect(Shared::kEffectFuzz);
		message("modify.already_selected");
		modifyOrder(_actor);
		return;
	}

	party().swapMembers(_actor, index);
	for (int i = 0; i < Data::TOWNS_PARTY_SIZE; ++i)
		stopPlayerFlash(i);
	closePlayerBoxes();
	openPlayerBoxes();
	updateSprite();
	message("modify.exchanged");
}

void TownsOverworld::peerAtGem(int index) {
	if (index == kNoAnswer) {
		message("common.pass");
		return;
	}

	int &gems = party().member(index)._gems;
	if (gems <= 0) {
		sound().playEffect(Shared::kEffectBump);
		message("peer.no_gems");
		return;
	}
	--gems;
	openOverview("peer.view");
}

void TownsOverworld::changeVolume() {
	sound().cycleMode();
	message("volume.command");
	message(sound().isMusicOn() ? "volume.music_on" : "volume.music_off");
	message(sound().areEffectsOn() ? "volume.sound_on" : "volume.sound_off");
}

void TownsOverworld::askOtherCommand(int index) {
	if (index == kNoAnswer) {
		message("common.pass");
		return;
	}
	_actor = index;
	printText("other.word");
	askWord(&TownsOverworld::doOtherCommand);
}

void TownsOverworld::doOtherCommand(int length) {
	if (length == kNoAnswer) {
		message("common.pass");
	} else if (_entry == "DIG") {
		dig();
	} else if (_entry == "PRAY") {
		pray();
	} else if (_entry == "BRIBE") {
		printText("other.bribe_to");
		askDirection(&TownsOverworld::bribe);
	} else if (_entry == "SEARCH") {
		searchCard();
	} else if (_entry == "INSERT") {
		askDirection(&TownsOverworld::insertCard);
	} else if (_entry == "SCORE") {
		_messageBox->applyFont();
		printNumber(*_messageBox, party()._moves, 7);
		message("status.moves");
	} else if (_entry == "HELP") {
		for (int i = 1; i <= 6; ++i)
			message(Common::String::format("other.word%d", i).c_str());
		waitForKey(&TownsOverworld::showLastHelp);
	} else {
		message("other.no_effect");
	}
}

void TownsOverworld::showLastHelp(int) {
	message("other.trust_yourself");
}

void TownsOverworld::dig() {
	Data::TownsCharacter &c = party().member(_actor);

	if (isInWorld() && _x == 33 && _y == 3) {
		party()._canUseExoticArms = 1;
		findExotics(c._weapons[Data::TWEAPON_EXOTIC]);
	} else if (isInWorld() && _x == 19 && _y == 44) {
		party()._canUseExoticArmour = 1;
		findExotics(c._armours[Data::TARMOUR_EXOTIC]);
	} else if (isInWorld() && _x == 29 && _y == 4) {
		sound().playEffect(Shared::kEffectWhirl);
		message("credits.found_plate");
		message("credits.ancient_scripts");
		_messageBox->advanceLine();
		_item = 0;
		waitForKey(&TownsOverworld::showStaff);
	} else {
		message("other.nothing_found");
	}
}

void TownsOverworld::findExotics(int &owned) {
	party()._canUseExotics = 1;
	if (owned < TownsItems::kMaxOwned)
		++owned;
	else
		sound().playEffect(Shared::kEffectFuzz);
	sound().playEffect(Shared::kEffectWhirl);
	message("other.you_found_a_exotics");
}

void TownsOverworld::showStaff(int) {
	static const int PAGE_ENDS[] = { 4, 11, 15 };

	if (_item == 0)
		message("credits.conversion_staff");
	for (int i = _item > 0 ? PAGE_ENDS[_item - 1] + 1 : 1; i <= PAGE_ENDS[_item]; ++i)
		message(Common::String::format("credits.staff%d", i).c_str());
	if (++_item < ARRAYSIZE(PAGE_ENDS))
		waitForKey(&TownsOverworld::showStaff);
}

void TownsOverworld::pray() {
	if (_map.place() == Data::TPLACE_YEW && _x == 48 && _y == 48) {
		sound().playEffect(Shared::kEffectSwell);
		message("other.a_voice_was_heard");
		message("other.yell_evocare");
	} else {
		message("other.god_loves_you");
	}
}

void TownsOverworld::bribe(int direction) {
	const int x = Data::TownsMap::wrap(_x + (direction == kEast) - (direction == kWest));
	const int y = Data::TownsMap::wrap(_y + (direction == kSouth) - (direction == kNorth));
	Data::TownsMonster *guard = _dungeon.isActive() ? nullptr : world().findMonster(x, y);

	if (!guard || guard->_type != Data::TMONSTER_GUARD) {
		message("other.no_effect");
	} else if (!party().member(_actor).pay(BRIBE)) {
		sound().playEffect(Shared::kEffectBump);
		message("other.not_enough");
	} else if (getRandomNumber(9) == 0) {
		sound().playEffect(Shared::kEffectFuzz);
		message("other.more_gold");
	} else {
		message("other.bribe_accepted");
		guard->_type = Data::TMONSTER_NONE;
	}
}

} // namespace Views
} // namespace Ultima3
} // namespace Ultima
