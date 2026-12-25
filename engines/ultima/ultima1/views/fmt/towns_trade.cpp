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

// Trading and talking to the king, part of the overworld view
#include "ultima/ultima1/views/fmt/towns_overworld.h"

#include "common/system.h"
#include "ultima/ultima1/gfx/fmt/towns_screen.h"

namespace Ultima {
namespace Ultima1 {
namespace Views {

// Estimate, as the original waits with a busy loop
static const uint32 SHOP_NAME_MILLIS = 1000;
static const uint MAX_AMOUNT_DIGITS = 4;
static const int SHUTTLE_SUPPLIES = 1000;

// In the order of TownsShopType
static const char *const SHOP_KEYS[] = {
	"", "armour", "food", "weapons", "magic", "pub", "transport"
};

void TownsOverworld::trade() {
	if (_location.isActive() && _location.isInCastle()) {
		talkToKing();
		return;
	}
	if (!_location.isActive()) {
		message("trade.transact_what");
		sound().playEffect(kEffectWhat);
		endTurn();
		return;
	}

	message("trade.transact");
	if (_location.isHostile()) {
		message("npc.none_will_talk");
		endTurn();
		return;
	}
	_shop = Data::TownsShop::getType(_location.getTile(player()._mapX, player()._mapY));
	if (_shop == Data::TSHOP_NONE) {
		_messageBox->advanceLine();
		message("trade.not_by_counter");
		sound().playEffect(kEffectWhat);
		endTurn();
		return;
	}

	message("trade.buy_sell");
	_state = kStateTradeKind;
	present();
}

void TownsOverworld::handleTradeKind(const KeypressMessage &msg) {
	if (msg.ascii == 0)
		return;

	_buying = msg.keycode == Common::KEYCODE_b;
	if (!_buying && msg.keycode != Common::KEYCODE_s) {
		message("trade.nothing_chosen");
		_state = kStateWalk;
		endTurn();
		return;
	}

	skipMessageLine();
	message(_buying ? "trade.buy" : "trade.sell");
	openTradeBox();
	showShopName();
	_state = kStateNotice;
	_tradeItems.clear();

	if (_shop == Data::TSHOP_PUB) {
		visitPub();
	} else if (_shop == Data::TSHOP_FOOD) {
		askFoodAmount();
	} else if (_buying) {
		if (_shop == Data::TSHOP_TRANSPORT)
			_tradeItems = _world.getVehicleGoods(_worldX, _worldY, player()._turnCount);
		else
			_tradeItems = Data::TownsShop::getGoods(_shop, _location.shopIndex(),
				player(), getRandomNumber(1, 30) == 1);

		if (_tradeItems.empty())
			printAt(*_noticeBox, 0, 3, "trade.closed");
		else
			listTradeItems();
	} else if (_shop == Data::TSHOP_MAGIC) {
		message("trade.no_spells");
		message("trade.no_spells2");
		_refused = true;
	} else if (_shop == Data::TSHOP_TRANSPORT) {
		message("trade.no_used_transport");
		_refused = true;
	} else {
		_tradeItems = Data::TownsShop::getOffers(_shop, player());
		if (_tradeItems.empty()) {
			message(_shop == Data::TSHOP_WEAPONS ?
				"trade.no_weaponry_sell" : "trade.no_armour_sell");
			_refused = true;
		} else {
			listTradeItems();
		}
	}
	present();
}

void TownsOverworld::handleTradeItem(const KeypressMessage &msg) {
	if (msg.ascii == 0)
		return;

	// The vehicles start with A, and the rest with B
	const int item = msg.keycode - Common::KEYCODE_a +
		(_shop == Data::TSHOP_TRANSPORT ? 1 : 0);
	for (int tradeItem : _tradeItems) {
		if (tradeItem != item)
			continue;

		if (_buying) {
			buyItem(item);
		} else {
			Data::TownsShop::sellItem(_shop, item, player());
			message(Common::String::format(_shop == Data::TSHOP_WEAPONS ?
				"weapon_names.long%d" : "armour_names.long%d", item).c_str());
			message("trade.done");
			finishTrade();
		}
		return;
	}

	cancelTrade();
}

void TownsOverworld::handleTradeAmount(const KeypressMessage &msg) {
	if (msg.keycode == Common::KEYCODE_ESCAPE) {
		skipMessageLine();
		_amount.clear();
		acceptAmount();
	} else if (msg.keycode == Common::KEYCODE_BACKSPACE) {
		if (_amount.empty())
			return;
		_amount.deleteLastChar();
		eraseTypedCharacter();
	} else if (msg.keycode == Common::KEYCODE_RETURN || msg.keycode == Common::KEYCODE_KP_ENTER) {
		acceptAmount();
	} else if (msg.ascii >= '0' && msg.ascii <= '9' && (msg.ascii != '0' || !_amount.empty())) {
		const char digit[] = { (char)msg.ascii, '\0' };
		_amount += digit[0];
		_messageBox->applyFont();
		_messageBox->printMappedAscii(digit);
		present();
		if (_amount.size() == MAX_AMOUNT_DIGITS)
			acceptAmount();
	}
}

void TownsOverworld::eraseTypedCharacter() {
	const int column = _messageBox->state().cursorColumn - 2;
	const int row = _messageBox->state().cursorRow;
	_messageBox->fillArea(column, row, column + 3, row);
	_messageBox->setCursor(column, row);
	present();
}

void TownsOverworld::acceptAmount() {
	if (_droppingPence)
		dropPence();
	else if (_location.isInCastle())
		payKing();
	else
		buyFood();
}

void TownsOverworld::openTradeBox() {
	// Raised edge: left, top, right, bottom and color
	static const int16 EDGES[][5] = {
		{ 372, 113, 628, 114, 9 }, { 372, 113, 373, 289, 9 },
		{ 371, 291, 631, 291, 10 }, { 372, 292, 631, 292, 10 },
		{ 631, 112, 631, 292, 10 }, { 632, 113, 632, 292, 10 },
		{ 370, 289, 630, 290, 15 }, { 629, 111, 630, 290, 15 }
	};

	delete _noticeBox;
	_noticeBox = createBox(370, 111, 263, 182, 31, 10, 15, 15, 10);
	for (const int16 *edge : EDGES)
		screen().drawColoredRectangle(edge[0], edge[1], edge[2], edge[3], edge[4]);
}

void TownsOverworld::cancelTrade() {
	message("trade.nothing");
	closeNotice();
}

void TownsOverworld::skipMessageLine() {
	const Gfx::TextBoxState &state = _messageBox->state();
	_messageBox->applyFont();
	_messageBox->fillArea(state.cursorColumn, state.cursorRow,
		state.cursorColumn + 1, state.cursorRow);
	_messageBox->applyFont();
	_messageBox->advanceLine();
}

void TownsOverworld::showShopName() {
	const Common::String key = Common::String::format("shop_names.%s%d",
		SHOP_KEYS[_shop], _location.shopIndex());
	_locationBox->applyFont();
	print(*_locationBox, key.c_str());
	_shopNameTime = g_system->getMillis() + SHOP_NAME_MILLIS;
}

void TownsOverworld::showShopName2() {
	_shopNameTime = 0;
	const Common::String key = Common::String::format("shop_names.%s%d_2",
		SHOP_KEYS[_shop], _location.shopIndex());
	if (!hasText(key.c_str()))
		return;

	_locationBox->applyFont();
	_locationBox->advanceLine();
	print(*_locationBox, key.c_str());
}

void TownsOverworld::listTradeItems() {
	const bool isTransport = _shop == Data::TSHOP_TRANSPORT;
	const char *const format = isTransport ? "transport.vehicle%d" :
		(_shop == Data::TSHOP_WEAPONS ? "weapon_names.weapon%d" :
		(_shop == Data::TSHOP_ARMOUR ? "armour_names.armour%d" : "spells.spell%d"));
	int row = !_buying && _shop == Data::TSHOP_WEAPONS ? 2 : 1;

	for (int item : _tradeItems) {
		const char letter[] = { (char)('A' + item - (isTransport ? 1 : 0)), '\0' };
		_noticeBox->applyFont();
		_noticeBox->setCursor(0, row);
		_noticeBox->printMappedAscii(letter);
		_noticeBox->printSjis(")");
		print(*_noticeBox, Common::String::format(format, item).c_str());
		_noticeBox->printSjis("-");
		if (isTransport)
			_noticeBox->setCursor(20, row);
		printNumber(*_noticeBox, _buying ?
			Data::TownsShop::getPrice(_shop, item, player()) :
			Data::TownsShop::getOfferPrice(_shop, item, player()), isTransport ? 4 : 3);
		++row;
	}
	_state = kStateTradeItem;
}

void TownsOverworld::finishTrade() {
	drawResources();
	_state = kStateNotice;
	present();
}

void TownsOverworld::buyItem(int item) {
	Data::TownsCharacter &c = player();
	if (!Data::TownsShop::pay(c, Data::TownsShop::getPrice(_shop, item, c))) {
		message("trade.nothing");
		message("trade.cant_afford");
		sound().playEffect(kEffectWhat);
		finishTrade();
		return;
	}

	const char *format;
	switch (_shop) {
	case Data::TSHOP_TRANSPORT:
		format = "transport.vehicle%d";
		_world.deliverVehicle(item, _worldX, _worldY);
		if (item == Data::TVEHICLE_SHUTTLE) {
			c._shipFuel = SHUTTLE_SUPPLIES;
			c._shipShield = SHUTTLE_SUPPLIES;
		}
		break;
	case Data::TSHOP_WEAPONS:
		format = "weapon_names.long%d";
		break;
	case Data::TSHOP_ARMOUR:
		format = "armour_names.long%d";
		break;
	default:
		format = "spells.long%d";
		break;
	}
	if (_shop != Data::TSHOP_TRANSPORT)
		Data::TownsShop::addItem(_shop, item, c);

	message(Common::String::format(format, item).c_str());
	message("trade.sold");
	finishTrade();
}

void TownsOverworld::askFoodAmount() {
	if (!_buying) {
		message("trade.used_food");
		message("trade.no_thanks");
		_refused = true;
		return;
	}

	printAt(*_noticeBox, 0, 3, "trade.food_packs");
	printAt(*_noticeBox, 0, 4, "trade.food_cost");
	printAt(*_noticeBox, 0, 5, "trade.food_price");
	printNumber(*_noticeBox, Data::TownsShop::getFoodPrice(player()), 1);
	print(*_noticeBox, "trade.pence_each");
	message("trade.how_many");
	message("trade.how_many2");
	_amount.clear();
	_state = kStateTradeAmount;
}

void TownsOverworld::buyFood() {
	Data::TownsCharacter &c = player();
	const int packs = atoi(_amount.c_str());
	if (packs == 0) {
		cancelTrade();
		return;
	}

	if (Data::TownsShop::pay(c, packs * Data::TownsShop::getFoodPrice(c))) {
		c._food += packs * Data::TownsShop::kFoodPerPack;
		message("trade.packs_bought");
		message("trade.sold");
	} else {
		message("trade.nothing");
		message("trade.cant_afford");
		sound().playEffect(kEffectWhat);
	}
	finishTrade();
}

void TownsOverworld::visitPub() {
	Data::TownsCharacter &c = player();
	if (!_buying) {
		message("pub.plenty");
		message("pub.plenty2");
		_refused = true;
		return;
	}
	if (!Data::TownsShop::pay(c, 1)) {
		message("pub.broke");
		message("pub.come_back");
		print(*_messageBox, "pub.some_money");
		message("pub.some_money2");
		_refused = true;
		return;
	}

	drawResources();
	_messageBox->applyFont();
	print(*_messageBox, "pub.keeper");
	message("pub.sayeth");
	print(*_messageBox, "pub.have_a_cold");
	message("pub.one");
	_state = kStatePubServed;
}

void TownsOverworld::serveAle() {
	skipMessageLine();
	skipMessageLine();
	message("pub.ale");
	skipMessageLine();
	skipMessageLine();
	++_alesDrunk;
	_state = kStatePubDrunk;
	present();
}

void TownsOverworld::finishAle() {
	Data::TownsCharacter &c = player();
	const int MIN_WISDOM = 5;

	if (_alesDrunk > c._stamina / 4 &&
			_location.isPersonNear(Data::TPERSON_WENCH, c._mapX, c._mapY)) {
		showRumour(0);
		c._gold /= 2;
		if (c._wisdom != MIN_WISDOM)
			--c._wisdom;
		drawResources();
	}
	if (getRandomNumber(1, 255) < 75)
		showRumour(getRandomNumber(11, 89) / 10);

	if (_pages.empty())
		closeNotice();
	else
		showNextPage();
}

void TownsOverworld::showRumour(int number) {
	const int LAST_RUMOUR = 8;
	const int LAST_RUMOUR_PAGES = 4;

	if (number == LAST_RUMOUR) {
		for (int i = 1; i <= LAST_RUMOUR_PAGES; ++i)
			_pages.push_back(Common::String::format("pub.rumour%d_%d", number, i));
	} else if (number == 2) {
		_pages.push_back(player()._sex == 0 ? "pub.rumour2_male" : "pub.rumour2_female");
	} else {
		_pages.push_back(Common::String::format("pub.rumour%d", number));
	}
}

void TownsOverworld::showNextPage() {
	const Common::String key = _pages.remove_at(0);
	openTradeBox();
	printAt(*_noticeBox, 0, 1, key.c_str());
	_state = kStateNotice;
	present();
}

void TownsOverworld::talkToKing() {
	const byte KING_TILE = 0x4b;	// Around the throne

	message("king.with_king");
	if (_location.getTile(player()._mapX, player()._mapY) != KING_TILE) {
		message("king.he_is_not_here");
		endTurn();
	} else if (_location.isHostile()) {
		message("king.he_rejects_offer");
		endTurn();
	} else if (player()._quests[_location.castleIndex()] == Data::TQUEST_COMPLETED) {
		rewardQuest();
	} else {
		message("king.offer_pence");
		message("king.offer_service");
		_state = kStateKingOffer;
		present();
	}
}

void TownsOverworld::handleKingOffer(const KeypressMessage &msg) {
	if (msg.ascii == 0)
		return;

	if (msg.keycode == Common::KEYCODE_p) {
		message("king.pence");
		message("king.how_much");
		_amount.clear();
		_state = kStateTradeAmount;
		present();
	} else if (msg.keycode == Common::KEYCODE_s) {
		giveQuest();
	} else {
		message("king.neither");
		_state = kStateWalk;
		endTurn();
	}
}

void TownsOverworld::payKing() {
	Data::TownsCharacter &c = player();
	const int pence = atoi(_amount.c_str());
	skipMessageLine();

	if (pence == 0) {
		message("king.none");
	} else if (pence > c._gold) {
		skipMessageLine();
		message("king.not_that_much");
		sound().playEffect(kEffectWhat);
	} else {
		const int hits = pence * 3 / 2;
		c._gold -= pence;
		c._hits += hits;
		skipMessageLine();
		message("king.in_return");
		printNumber(*_messageBox, hits, 4);
		message("king.hit_points");
		drawResources();
	}

	_state = kStateWalk;
	endTurn();
}

void TownsOverworld::giveQuest() {
	const int castle = _location.castleIndex();
	int &quest = player()._quests[castle];

	if (quest == Data::TQUEST_ACTIVE) {
		skipMessageLine();
		message("king.already_on_quest");
		_state = kStateWalk;
		endTurn();
		return;
	}

	quest = Data::TQUEST_ACTIVE;
	message(Common::String::format("king.quest%d", castle + 1).c_str());
	message("king.do_not_return");
	message("king.until_done");
	waitForKey();
}

void TownsOverworld::rewardQuest() {
	const int castle = _location.castleIndex();
	player()._quests[castle] = Data::TQUEST_NONE;

	message("king.ah");
	_messageBox->applyFont();
	_messageBox->printMappedAscii(player()._name.c_str());
	message("king.ah2");
	message("king.quest_done");

	// The kings that want a monster dead give the gems
	if (castle % 2)
		giveGem();
	else
		giveStrength();
	waitForKey();
}

void TownsOverworld::giveStrength() {
	const int MAX_STRENGTH = 99;
	Data::TownsCharacter &c = player();
	int points = (MAX_STRENGTH - c._strength) / 8;
	if (points == 0 && c._strength != MAX_STRENGTH)
		points = 1;
	c._strength += points;

	message("king.for_this_give_thee");
	printNumber(*_messageBox, points, 2);
	print(*_messageBox, "king.point");
	if (points != 1)
		print(*_messageBox, "king.points");
	_messageBox->advanceLine();
	message("king.of_strength");
	drawAttributes();
}

void TownsOverworld::giveGem() {
	const int continent = Data::TownsWorld::getContinent(_worldX, _worldY);
	const int WHITE_GEM = 3;
	const int REWARD_ITEMS = 9;

	++player()._gems[continent];
	if (continent == WHITE_GEM)
		_location.allowItems(REWARD_ITEMS);

	delete _noticeBox;
	_noticeBox = createBox(370, 111, 263, 182, 31, 11, 15, 15, 10);
	printAt(*_noticeBox, 0, 1, Common::String::format("king.gem%d", continent).c_str());
}

void TownsOverworld::waitForKey() {
	showInfo("ui.press_space_continue");
	_state = kStateWaitKey;
	drawMap();
	present();
}

} // namespace Views
} // namespace Ultima1
} // namespace Ultima
