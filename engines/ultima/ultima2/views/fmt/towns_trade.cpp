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

#include "ultima/ultima2/views/fmt/towns_overworld.h"

#include "common/util.h"

namespace Ultima {
namespace Ultima2 {
namespace Views {

static const int MAX_ITEMS = 99;
static const int MAX_FOOD = 9999 * Data::TOWNS_FOOD_UNIT;
static const int FOOD_PER_SALE = 100 * Data::TOWNS_FOOD_UNIT;

static const int GOLD_DIGITS = 4;
static const int TIP_DIGITS = 2;
static const int LAST_HINT = 10;
static const int GOLD_PER_ORACLE_TEXT = 100;
static const int LAST_ORACLE_TEXT = 9;

// Spells of the articles, the others have the number of the article
static const int WIZARD_SPELLS[] = {
	Data::TSPELL_LIGHT, Data::TSPELL_DOWN_LADDER, Data::TSPELL_UP_LADDER,
	Data::TSPELL_MAGIC_MISSILE, Data::TSPELL_BLINK, Data::TSPELL_KILL
};

/** Shop with a list of articles */
struct ArticleShop {
	Data::TownsShopType _type;
	int _count;
	const char *_menuKeys[4];
	const char *_chooseKey;
	const char *_passKeys[2];
	const char *_priceKey;		// Before the price
	const char *_offerKey;		// After the price
	const char *_askKey;		// The question if it isn't in the text before
	const char *_noDealKey;
	const char *_cantPayKey;
	const char *_soldKey;
	const char *_tooManyKey;
	const char *_thanksKey;
};

static const ArticleShop SHOPS[] = {
	{
		Data::TSHOP_WEAPONS, 8,
		{ "weapon_shop.menu1", "weapon_shop.menu2", "weapon_shop.menu3", "weapon_shop.exit" },
		"weapon_shop.your_interest",
		{ "weapon_shop.pass", "weapon_shop.thanks_for_your_comming" },
		"weapon_shop.ah_yes", "weapon_shop.gold_for_you_only", "weapon_shop.how_bout_it",
		"weapon_shop.no_deal", "weapon_shop.cant_pay", "weapon_shop.sold",
		"weapon_shop.too_many", "weapon_shop.come_next_time"
	}, {
		Data::TSHOP_ARMOUR, 6,
		{ "armour_shop.menu1", "armour_shop.menu2", "armour_shop.menu3", "armour_shop.exit" },
		"armour_shop.your_interest",
		{ "armour_shop.pass", "armour_shop.thanks_for_your_comming" },
		"armour_shop.ah_yes", "armour_shop.gold_for_you_only", "armour_shop.how_bout_it",
		"armour_shop.no_deal", "armour_shop.cant_pay", "armour_shop.sold",
		"armour_shop.too_many", "armour_shop.come_next_time"
	}, {
		Data::TSHOP_CLERIC, 6,
		{ "cleric.menu1", "cleric.menu2", "cleric.menu3", "cleric.exit" },
		"cleric.you_need",
		{ "cleric.pass", "cleric.follow_the_light_friend" },
		"cleric.five_for", "cleric.yes_freind", nullptr,
		"cleric.no_deal", "cleric.cant_pay", nullptr,
		"cleric.too_many", "cleric.thank_you_have_a_nice"
	}, {
		Data::TSHOP_WIZARD, 6,
		{ "wizard.menu1", "wizard.menu2", "wizard.menu3", "wizard.exit" },
		"wizard.bir_iki_uc",
		{ "wizard.pass", "wizard.ugurla_olsun" },
		"wizard.five_for", "wizard.lutfen_evet", nullptr,
		"wizard.no_deal", "wizard.cant_pay", nullptr,
		"wizard.too_many", "wizard.gule_gule"
	}
};

static const ArticleShop &getArticleShop(Data::TownsShopType type) {
	for (const ArticleShop &shop : SHOPS) {
		if (shop._type == type)
			return shop;
	}
	return SHOPS[0];
}

bool TownsOverworld::isCounter(int tile) {
	return tile >= Data::TTILE_COUNTER && tile <= Data::TTILE_LETTER_Z;
}

bool TownsOverworld::payGold(int amount) {
	int &gold = player()._gold;
	if (gold < amount)
		return false;
	gold -= amount;
	return true;
}

int TownsOverworld::getPrice(int article) {
	const Data::TownsCharacter &c = player();
	return Data::TownsItems::getPrice(article, c._intelligence + c._charisma);
}

void TownsOverworld::openShop() {
	const Data::TownsCharacter &c = player();

	_shop = Data::TownsWorld::getShop(_map.place()->_kind, c._x, c._y);
	switch (_shop) {
	case Data::TSHOP_ORACLE:
		openOracle();
		return;
	case Data::TSHOP_FOOD:
		openFoodShop();
		return;
	case Data::TSHOP_PUB:
		openPub();
		return;
	case Data::TSHOP_TRANSPORT:
		openHorseShop();
		return;
	case Data::TSHOP_CLERIC:
		message("cleric.cleric_shop");
		if (c._class != Data::TCLASS_CLERIC) {
			sound().playEffect(Shared::kEffectWhat);
			message("cleric.you_are_not_a_cleric");
			return;
		}
		printText(c._sex == Data::TSEX_MALE ? "cleric.welcome_brother" : "cleric.welcome_sister");
		_messageBox->printMappedAscii(c._name.c_str());
		_messageBox->advanceLine();
		break;
	case Data::TSHOP_WIZARD:
		message("wizard.wizard_shop");
		if (c._class != Data::TCLASS_WIZARD) {
			sound().playEffect(Shared::kEffectWhat);
			message("wizard.you_are_not_a_mage");
			return;
		}
		message("wizard.muserref_oldum");
		break;
	case Data::TSHOP_WEAPONS:
		message("weapon_shop.weapons_shoppe");
		message("weapon_shop.welcome");
		break;
	case Data::TSHOP_ARMOUR:
		message("armour_shop.armour_shoppe");
		message("armour_shop.welcome");
		break;
	default:
		return;
	}
	waitForKey(&TownsOverworld::openArticles);
}

void TownsOverworld::openArticles() {
	const ArticleShop &shop = getArticleShop(_shop);
	for (const char *key : shop._menuKeys)
		message(key);
	printText(shop._chooseKey);
	_state = kStateArticle;
}

void TownsOverworld::handleArticleKey(const KeypressMessage &msg) {
	const bool isPub = _shop == Data::TSHOP_PUB;
	const ArticleShop &shop = getArticleShop(_shop);
	const int article = msg.keycode - Common::KEYCODE_a + 1;

	if (msg.keycode == Common::KEYCODE_ESCAPE ||
			(msg.keycode == Common::KEYCODE_q && !isPub)) {
		message(isPub ? "pub.pass" : shop._passKeys[0]);
		message(isPub ? "pub.have_a_nice_day" : shop._passKeys[1]);
		runAction(nullptr);
	} else if (article >= 1 && article <= (isPub ? 2 : shop._count)) {
		_article = article;
		if (!isPub)
			runAction(&TownsOverworld::offerArticle);
		else
			runAction(article == 1 ? &TownsOverworld::buyDrink : &TownsOverworld::giveTip);
	} else if (msg.ascii != 0) {
		sound().playEffect(Shared::kEffectWhat);
	}
}

void TownsOverworld::offerArticle() {
	const ArticleShop &shop = getArticleShop(_shop);
	switch (_shop) {
	case Data::TSHOP_WEAPONS:
		message(Data::TownsItems::getWeaponKey(_article));
		break;
	case Data::TSHOP_ARMOUR:
		message(Data::TownsItems::getArmourKey(_article));
		break;
	default:
		message(Data::TownsItems::getSpellKey(_shop == Data::TSHOP_WIZARD ?
			WIZARD_SPELLS[_article - 1] : _article));
		break;
	}

	_price = getPrice(_article);
	printText(shop._priceKey);
	if (shop._askKey)
		_messageBox->advanceLine();
	printNumber(*_messageBox, _price, 4);
	printText(shop._offerKey);
	if (shop._askKey) {
		_messageBox->advanceLine();
		printText(shop._askKey);
	}
	askYesNo(&TownsOverworld::buyArticle, &TownsOverworld::declineArticle);
}

void TownsOverworld::declineArticle() {
	message(getArticleShop(_shop)._noDealKey);
}

void TownsOverworld::buyArticle() {
	Data::TownsCharacter &c = player();
	const ArticleShop &shop = getArticleShop(_shop);

	_messageBox->advanceLine();
	if (!payGold(_price)) {
		sound().playEffect(Shared::kEffectFuzz);
		message(shop._cantPayKey);
		return;
	}
	if (shop._soldKey)
		message(shop._soldKey);

	int *count;
	int amount = 1;
	if (_shop == Data::TSHOP_WEAPONS) {
		count = &c._weapons[_article];
	} else if (_shop == Data::TSHOP_ARMOUR) {
		count = &c._armour[_article];
	} else {
		count = &c._spells[_shop == Data::TSHOP_WIZARD ?
			WIZARD_SPELLS[_article - 1] : _article];
		amount = Data::TownsItems::kSpellsPerSale;
	}

	*count += amount;
	if (*count > MAX_ITEMS) {
		*count = MAX_ITEMS;
		sound().playEffect(Shared::kEffectBump);
		message(shop._tooManyKey);
	} else {
		message(shop._thanksKey);
	}
}

void TownsOverworld::openPub() {
	message("pub.pub");
	message("pub.welcome_to_the_pub");
	printText("pub.menu");
	_state = kStateArticle;
}

void TownsOverworld::buyDrink() {
	message("pub.have_a_drink");
	if (!payGold(Data::TownsItems::kDrinkPrice)) {
		sound().playEffect(Shared::kEffectFuzz);
		message("pub.what_cant_pay");
		return;
	}
	message("pub.here_have_a_strong_one");
	tellHint(getRandomNumber(5));
}

void TownsOverworld::giveTip() {
	// Asks first, then comes back with the number
	if (_article != 0) {
		_article = 0;
		message("pub.tip");
		printText("pub.how_much");
		askNumber(TIP_DIGITS, &TownsOverworld::giveTip);
		return;
	}

	if (_number < 1) {
		message("pub.thank_you_come_again");
		return;
	}
	if (!payGold(_number)) {
		message("pub.come_next_time");
		return;
	}

	int hint = _number / 3;
	if (getRandomNumber(9) < 7)
		hint += getRandomNumber(9) < 5 ? -1 : 1;
	if (hint < 0 || hint > LAST_HINT)
		hint = 0;
	else
		hint = MAX(hint, 3);
	tellHint(hint);
}

void TownsOverworld::tellHint(int hint) {
	message("pub.the_barkeeper_says");
	if (hint >= 3)
		message(player()._sex == Data::TSEX_FEMALE ? "pub.by_the_way" : "pub.by_the_way_man");
	// There are only ten hints, the next text in the program is one of the oracle
	message(hint == LAST_HINT ? "oracle_text.text0" :
		Common::String::format("hint.hint%d", hint).c_str());
}

void TownsOverworld::openOracle() {
	message("oracle.oracle");
	message("oracle.time_and_travel_made_me");
	message("oracle.precious_gold_a_clue_it");
	printText("oracle.how_much_will_you_pay");
	askNumber(GOLD_DIGITS, &TownsOverworld::payOracle);
}

void TownsOverworld::payOracle() {
	if (_number < 1) {
		message("oracle.then_have_a_nice_journey");
		return;
	}
	if (!payGold(_number)) {
		sound().playEffect(Shared::kEffectFuzz);
		message("oracle.what_cant_pay");
		message("oracle.come_back_again");
		return;
	}

	// The first text always comes before the one that was paid for
	_article = 0;
	if (_number < GOLD_PER_ORACLE_TEXT) {
		message("oracle.cant_prophet");
		message("oracle.but_ill_accept");
		waitForKey(&TownsOverworld::showOracleText);
	} else {
		showOracleText();
	}
}

void TownsOverworld::showOracleText() {
	say(Common::String::format("oracle_text.text%d", _article).c_str());
	if (_article == 0) {
		_article = CLIP(_number / GOLD_PER_ORACLE_TEXT, 1, LAST_ORACLE_TEXT);
		waitForKey(&TownsOverworld::showOracleText);
	} else {
		waitForKey(nullptr);
	}
}

void TownsOverworld::openFoodShop() {
	message("food.grocer");
	message("food.the_food_costs");
	_price = getPrice(Data::TownsItems::kFoodArticle);
	printNumber(*_messageBox, _price, 4);
	printText("food.gold_per_100_want_one");
	askYesNo(&TownsOverworld::buyFood, &TownsOverworld::declineSale);
}

void TownsOverworld::buyFood() {
	int &food = player()._food;

	_messageBox->advanceLine();
	if (!payGold(_price)) {
		sound().playEffect(Shared::kEffectFuzz);
		message("food.cant_pay");
		return;
	}
	food += FOOD_PER_SALE;
	if (food > MAX_FOOD) {
		food = MAX_FOOD;
		sound().playEffect(Shared::kEffectBump);
		message("food.too_many");
	}
	message("food.thankyou");
	message("food.please_come_back_again");
}

void TownsOverworld::openHorseShop() {
	message("transport.transport_shop");
	message("transport.welcome");
	_price = getPrice(Data::TownsItems::kHorseArticle);
	printNumber(*_messageBox, _price, 4);
	printText("transport.deal");
	askYesNo(&TownsOverworld::buyHorse, &TownsOverworld::declineSale);
}

void TownsOverworld::buyHorse() {
	if (!payGold(_price)) {
		sound().playEffect(Shared::kEffectFuzz);
		message("transport.cant_pay");
		return;
	}
	message("transport.thank_you_ride_swiftly");
	player()._shape = Data::TVEHICLE_HORSE;
}

void TownsOverworld::declineSale() {
	message(_shop == Data::TSHOP_FOOD ? "food.no_deal" : "transport.no_deal");
}

} // namespace Views
} // namespace Ultima2
} // namespace Ultima
