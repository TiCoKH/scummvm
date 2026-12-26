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

static const uint16 CLUE_COLOR = 11;

static const int DRINK_PRICE = 7;
static const int HINT_COUNT = 10;
static const int ORACLE_UNIT = 100;
static const int LAST_PROPHECY = 10;
static const int HORSE_PRICE = 800;

static const int LIST_COLUMNS = 38;
static const int LIST_ROWS = 18;
static const int LIST_COLUMN = 4;
static const int FIRST_LIST_ROW = 4;

// What is sold in most towns, and in Dawn
static const int WEAPONS_SOLD = 7;
static const int WEAPONS_SOLD_IN_DAWN = 14;
static const int ARMOUR_SOLD = 4;
static const int ARMOUR_SOLD_IN_DAWN = 6;

enum HealingKind {
	kHealingCure,
	kHealingHeal,
	kHealingResurrect,
	kHealingRecall,
	kHealingCount
};

struct HealingInfo {
	const char *_nameKey;
	const char *_priceKey;
	const char *_whomKey;
	const char *_notNeededKey;
	int _price;
};

static const HealingInfo HEALINGS[kHealingCount] = {
	{ "healer.cure", "healer.cure_price", "healer.cure_whom", "healer.not_poisoned", 100 },
	{ "healer.heal", "healer.heal_price", "healer.heal_whom", "healer.not_injured", 200 },
	{ "healer.resurrect", "healer.resurrect_price", "healer.resurrect_whom",
		"healer.not_dead", 500 },
	{ "healer.recall", "healer.recall_price", "healer.recall_whom", "healer.not_ashes", 900 }
};

struct ToolInfo {
	const char *_nameKey;
	int Data::TownsCharacter::*_owned;
	int _price;
};

static const ToolInfo TOOLS[] = {
	{ "guild.keys", &Data::TownsCharacter::_keys, 50 },
	{ "guild.gems", &Data::TownsCharacter::_gems, 75 },
	{ "guild.powders", &Data::TownsCharacter::_powders, 90 },
	{ "guild.torches", &Data::TownsCharacter::_torches, 6 }
};

void TownsOverworld::enterShop(int shop) {
	switch (shop) {
	case Data::TSHOP_PUB:
		message("pub.header");
		message("pub.welcome");
		printText("pub.how_much");
		askNumber(&TownsOverworld::buyDrink, 2);
		break;
	case Data::TSHOP_GROCER:
		message("grocer.header");
		message("grocer.price");
		printText("grocer.welcome");
		askNumber(&TownsOverworld::buyFood, 4);
		break;
	case Data::TSHOP_HEALER:
		message("healer.header");
		message("healer.welcome");
		waitForKey(&TownsOverworld::showHealings);
		break;
	case Data::TSHOP_WEAPONS:
	case Data::TSHOP_ARMOUR:
		_isArmour = shop == Data::TSHOP_ARMOUR;
		message(getArmsKey("header").c_str());
		message(getArmsKey("welcome").c_str());
		showArmsMenu();
		break;
	case Data::TSHOP_GUILD:
		message("guild.header");
		message("guild.welcome");
		waitForKey(&TownsOverworld::showTools);
		break;
	case Data::TSHOP_ORACLE:
		message("oracle.header");
		message("oracle.welcome");
		printText("oracle.how_much");
		askNumber(&TownsOverworld::makeOffer, 4);
		break;
	default:
		message("stable.header");
		message("stable.price");
		printText(party()._vehicle == Data::TMONSTER_HORSE ? "stable.question_new" :
			"stable.question");
		askYesNo(&TownsOverworld::buyHorse);
		break;
	}
}

void TownsOverworld::printClue(const Common::String &key, uint16 color) {
	const uint16 oldColor = _messageBox->state().fontColor;
	_messageBox->setFontColor(color);
	message(key.c_str());
	_messageBox->setFontColor(oldColor);
}

void TownsOverworld::offerDrink(int) {
	message("pub.another");
	printText("pub.how_much");
	askNumber(&TownsOverworld::buyDrink, 2);
}

void TownsOverworld::buyDrink(int amount) {
	if (amount <= 0) {
		message("pub.come_again");
		return;
	}
	if (!pay(amount)) {
		sound().playEffect(Shared::kEffectFuzz);
		message("pub.cant_pay");
		printText("pub.how_much");
		askNumber(&TownsOverworld::buyDrink, 2);
		return;
	}
	if (amount < DRINK_PRICE) {
		message("pub.too_little");
		return;
	}

	message("pub.thanks");
	message(party().member(_actor)._sex == Data::TSEX_FEMALE ? "pub.by_the_way_woman" :
		"pub.by_the_way");
	printClue(Common::String::format("hint.hint%d",
		MIN(amount / DRINK_PRICE, HINT_COUNT) - 1), CLUE_COLOR);
	waitForKey(&TownsOverworld::offerDrink);
}

void TownsOverworld::askForOffer(int) {
	message("oracle.more");
	printText("oracle.how_much");
	askNumber(&TownsOverworld::makeOffer, 4);
}

void TownsOverworld::makeOffer(int amount) {
	if (amount <= 0) {
		message("oracle.come_again");
		return;
	}
	if (!pay(amount)) {
		sound().playEffect(Shared::kEffectFuzz);
		message("oracle.cant_pay");
		message("oracle.come_back_again");
		return;
	}

	_item = MIN(amount / ORACLE_UNIT, LAST_PROPHECY);
	if (_item == 0) {
		message("oracle.too_little");
		message("oracle.accept");
		waitForKey(&TownsOverworld::askSage);
	} else {
		askSage(0);
	}
}

void TownsOverworld::askSage(int) {
	message("oracle.sage_said");
	waitForKey(&TownsOverworld::hearSage);
}

void TownsOverworld::hearSage(int) {
	printClue(Common::String::format("oracle_text.text%d", _item), CLUE_COLOR);
	waitForKey(&TownsOverworld::askForOffer);
}

void TownsOverworld::buyHorse(int isWanted) {
	if (isWanted != 1) {
		message("stable.refused");
		message("stable.come_again");
	} else if (!pay(HORSE_PRICE)) {
		sound().playEffect(Shared::kEffectFuzz);
		message("stable.cant_pay");
		message("stable.come_again");
	} else {
		message("stable.sold");
		party()._vehicle = Data::TMONSTER_HORSE;
		updateSprite();
	}
}

void TownsOverworld::buyFood(int amount) {
	Data::TownsCharacter &c = party().member(_actor);

	if (amount <= 0) {
		message("grocer.come_again");
		return;
	}
	if (c._food + amount * Data::TOWNS_FOOD_UNIT > Data::TOWNS_MAX_FOOD) {
		sound().playEffect(Shared::kEffectBump);
		message("grocer.too_many");
		printText("grocer.how_many");
	} else if (!pay(amount)) {
		sound().playEffect(Shared::kEffectFuzz);
		message("grocer.cant_pay");
		message("grocer.come_again");
		return;
	} else {
		c._food += amount * Data::TOWNS_FOOD_UNIT;
		drawPlayer(_actor);
		printText("grocer.more");
	}
	askNumber(&TownsOverworld::buyFood, 4);
}

void TownsOverworld::showHealings(int) {
	message("healer.menu_cure");
	message("healer.menu_heal");
	message("healer.menu_resurrect");
	message("healer.menu_recall");
	message("common.menu_exit");
	printText("common.you_need");
	_nextItem = 0;
	askLetter(&TownsOverworld::chooseHealing, "ABCDQ", Shared::kEffectWhat);
}

void TownsOverworld::chooseHealing(int healing) {
	if (healing == kNoAnswer || healing >= kHealingCount) {
		message("common.exit");
		message("healer.come_again");
		return;
	}

	_item = healing;
	message(HEALINGS[healing]._nameKey);
	printText(HEALINGS[healing]._priceKey);
	askPlayer(&TownsOverworld::payHealing, false);
}

void TownsOverworld::payHealing(int index) {
	if (index == kNoAnswer) {
		message("healer.refused");
		message("healer.come_again");
		return;
	}

	_actor = index;
	if (pay(HEALINGS[_item]._price)) {
		printText(HEALINGS[_item]._whomKey);
		askPlayer(&TownsOverworld::healPatient,
			_item == kHealingResurrect || _item == kHealingRecall);
	} else {
		sound().playEffect(Shared::kEffectFuzz);
		message("healer.cant_pay");
		message("healer.take_care");
		waitForKey(&TownsOverworld::showHealings);
	}
}

void TownsOverworld::healPatient(int index) {
	if (index == kNoAnswer) {
		message("common.pass");
		message("healer.accepted");
		message("healer.come_again");
		return;
	}

	Data::TownsCharacter &c = party().member(index);
	bool isNeeded;
	switch (_item) {
	case kHealingCure:
		isNeeded = c._status == Data::TSTATUS_POISONED;
		break;
	case kHealingHeal:
		isNeeded = c._hits != c._maxHits;
		break;
	case kHealingResurrect:
		isNeeded = c._status == Data::TSTATUS_DEAD;
		break;
	default:
		isNeeded = c._status == Data::TSTATUS_ASHES;
		break;
	}

	if (isNeeded) {
		if (_item == kHealingHeal) {
			c._hits = c._maxHits;
		} else {
			c._status = Data::TSTATUS_GOOD;
			if (_item != kHealingCure)
				c._hits = c._maxHits / 2;
		}
		sound().playEffect(Shared::kEffectSwell);
		startFlash(kFlashHit);
		drawPlayer(index);
		flashPlayer(index);
		updateSprite();
	} else {
		sound().playEffect(Shared::kEffectFuzz);
		message(HEALINGS[_item]._notNeededKey);
		message("healer.accepted");
	}
	message("healer.take_care");
	waitForKey(&TownsOverworld::showHealings);
}

void TownsOverworld::showArmsMenu() {
	message(getArmsKey("menu_buy").c_str());
	message(getArmsKey("menu_sell").c_str());
	message("common.menu_exit");
	printText("common.you_need");
	_nextItem = 0;
	askLetter(&TownsOverworld::chooseTrade, "ABQ", Shared::kEffectWhat);
}

void TownsOverworld::chooseTrade(int trade) {
	if (trade != 0 && trade != 1) {
		leaveArmsShop();
		return;
	}

	_isSelling = trade == 1;
	message(getArmsKey(_isSelling ? "sell" : "buy").c_str());
	openPriceList();
	_messageBox->advanceLine();
	message(getArmsKey(_isSelling ? "sell_question" : "buy_question").c_str());
	askForArms();
}

void TownsOverworld::openPriceList() {
	int row = FIRST_LIST_ROW;

	// They can also be readied after that
	if (_map.place() == Data::TPLACE_DAWN)
		party()._canUseExotics = 1;

	closeStatusBox();
	_statusBox = createBox(26, 63, 320, 320, LIST_COLUMNS, LIST_ROWS, 11, 15, 10);
	printAt(*_statusBox, 2, 0,
		getArmsKey(_isSelling ? "list_header_sell" : "list_header").c_str());
	if (_isSelling)
		printAt(*_statusBox, 2, 2, getArmsKey("buying_list").c_str());
	else
		printAt(*_statusBox, LIST_COLUMN, 2, getArmsKey("price_list").c_str());
	for (int i = 1; i <= getArmsCount(); ++i) {
		const Common::String name = Common::String::format(_isSelling ? "sell%d" : "buy%d", i);
		printAt(*_statusBox, LIST_COLUMN, row++, getArmsKey(name.c_str()).c_str());
	}
	printAt(*_statusBox, LIST_COLUMN, row, getArmsKey("list_exit").c_str());
}

void TownsOverworld::askForArms() {
	Common::String letters;
	for (int i = 1; i <= getArmsCount(); ++i)
		letters += (char)('A' + i);
	letters += 'Q';

	_messageBox->applyFont();
	_messageBox->printSjis("\x81\x7c");
	_nextItem = 0;
	askLetter(&TownsOverworld::chooseArms, letters, Shared::kEffectWhat);
}

void TownsOverworld::chooseArms(int position) {
	if (position == kNoAnswer || position >= getArmsCount()) {
		leaveArmsShop();
		return;
	}

	const Data::TownsCharacter &c = party().member(_actor);
	_item = position + 1;
	message(_isArmour ? TownsItems::getArmourKey(_item) : TownsItems::getWeaponKey(_item));

	const int owned = getArms(party().member(_actor));
	const char *refusal = nullptr;
	if (!_isSelling) {
		if (owned >= TownsItems::kMaxOwned)
			refusal = "no_room";
	} else if (owned <= 0) {
		refusal = "none_owned";
	} else if (owned == 1 && _item == (_isArmour ? c._readyArmour : c._readyWeapon)) {
		refusal = "is_readied";
	}
	if (refusal) {
		const bool isReadied = _isSelling && owned > 0;
		sound().playEffect(isReadied ? Shared::kEffectWhat : Shared::kEffectBump);
		message(getArmsKey(refusal).c_str());
		askForArms();
		return;
	}

	int price;
	if (_isSelling)
		price = _isArmour ? TownsItems::getArmourValue(_item) : TownsItems::getWeaponValue(_item);
	else
		price = _isArmour ? TownsItems::getArmourPrice(_item) : TownsItems::getWeaponPrice(_item);
	_messageBox->applyFont();
	printNumber(*_messageBox, price, 4);
	printText(getArmsKey(_isSelling ? "sell_price" : "take_question").c_str());
	askYesNo(&TownsOverworld::trade);
}

void TownsOverworld::trade(int isWanted) {
	if (isWanted != 1) {
		closeStatusBox();
		message(getArmsKey("more").c_str());
		showArmsMenu();
		return;
	}

	Data::TownsCharacter &c = party().member(_actor);
	if (_isSelling) {
		const int value = _isArmour ? TownsItems::getArmourValue(_item) :
			TownsItems::getWeaponValue(_item);
		if (c._gold + value > Data::TOWNS_MAX_GOLD) {
			sound().playEffect(Shared::kEffectFuzz);
			message(getArmsKey("too_much_gold").c_str());
			closeStatusBox();
			message(getArmsKey("come_again").c_str());
			return;
		}
		c._gold += value;
		--getArms(c);
		message(getArmsKey("bought").c_str());
	} else {
		if (!pay(_isArmour ? TownsItems::getArmourPrice(_item) :
				TownsItems::getWeaponPrice(_item))) {
			sound().playEffect(Shared::kEffectFuzz);
			message(getArmsKey("cant_pay").c_str());
			closeStatusBox();
			message(getArmsKey("come_again").c_str());
			return;
		}
		++getArms(c);
		message(getArmsKey("sold").c_str());
	}
	askForArms();
}

void TownsOverworld::leaveArmsShop() {
	message("common.exit");
	closeStatusBox();
	message(getArmsKey("come_again").c_str());
}

Common::String TownsOverworld::getArmsKey(const char *name) const {
	return Common::String(_isArmour ? "armour_shop." : "weapon_shop.") + name;
}

int TownsOverworld::getArmsCount() const {
	// The original mixes up the numbers for selling armour
	const bool isDawn = _map.place() == Data::TPLACE_DAWN;
	if (_isArmour)
		return isDawn ? ARMOUR_SOLD_IN_DAWN : ARMOUR_SOLD;
	return isDawn ? WEAPONS_SOLD_IN_DAWN : WEAPONS_SOLD;
}

int &TownsOverworld::getArms(Data::TownsCharacter &c) const {
	return _isArmour ? c._armours[_item] : c._weapons[_item];
}

void TownsOverworld::showTools(int) {
	message("guild.menu_key");
	message("guild.menu_gem");
	message("guild.menu_powder");
	message("guild.menu_torch");
	message("guild.menu_exit");
	printText("common.you_need");
	_nextItem = 0;
	askLetter(&TownsOverworld::chooseTool, "ABCDQ", Shared::kEffectWhat);
}

void TownsOverworld::askForMoreTools(int) {
	message("guild.more");
	showTools(0);
}

void TownsOverworld::chooseTool(int tool) {
	if (tool == kNoAnswer || tool >= ARRAYSIZE(TOOLS)) {
		message("common.exit");
		message("guild.come_again");
		return;
	}

	_item = tool;
	_messageBox->applyFont();
	_messageBox->printMappedAscii(Common::String((char)('A' + tool)).c_str());
	_messageBox->advanceLine();
	printText("guild.how_many");
	askNumber(&TownsOverworld::buyTools, 2);
}

void TownsOverworld::buyTools(int amount) {
	if (amount <= 0) {
		message("guild.come_again");
		return;
	}

	const ToolInfo &tool = TOOLS[_item];
	int &owned = party().member(_actor).*tool._owned;
	message(tool._nameKey);
	if (owned + amount > TownsItems::kMaxOwned) {
		sound().playEffect(Shared::kEffectFuzz);
		message("guild.too_many");
	} else if (!pay(amount * tool._price)) {
		sound().playEffect(Shared::kEffectFuzz);
		message("guild.cant_pay");
	} else {
		owned += amount;
		message("guild.here_it_is");
	}
	waitForKey(&TownsOverworld::askForMoreTools);
}

} // namespace Views
} // namespace Ultima3
} // namespace Ultima
