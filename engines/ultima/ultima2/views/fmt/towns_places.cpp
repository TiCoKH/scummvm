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

#include "common/translation.h"
#include "common/util.h"
#include "ultima/ultima2/towns_music.h"
#include "ultima/ultima2/ultima2.h"

namespace Ultima {
namespace Ultima2 {
namespace Views {

static const int MAX_ITEMS = 99;
static const int MAX_ATTRIBUTE = 99;
static const int MAX_HITS = 9999;

static const int TRIBUTE = 50;
static const int OFFER_DIGITS = 4;
static const int BIG_OFFER = 500;		// For the quick sword and the ring
static const int SMALL_OFFER = 100;

// Weapons and armour that can be stolen or found, 0 stands for none
static const int LAST_WEAPON = 7;
static const int LAST_ARMOUR = 4;

// Persons of New San Antonio that sell something for an offer
enum OfferDialog {
	kOfferSantre = 1,
	kOfferOldMan = 2,
	kOfferFlop = 3
};

struct Speech {
	int _type;
	const char *_whoKey;
	const char *_textKey;
};

static const Speech SPEECHES[] = {
	{ Data::TMONSTER_GUARD, "transact.a_guard_says", "transact.pay_your_taxes" },
	{ Data::TMONSTER_JESTER, "transact.a_jester_sings", "transact.ho_ho_ho" },
	{ Data::TMONSTER_MERCHANT, "transact.a_merchant_says",
		"transact.will_you_buy_my_apples" },
	{ Data::TMONSTER_FIGHTER, "transact.a_fighter_says", "transact.ugh_me_tough" },
	{ Data::TMONSTER_CLERIC, "transact.a_cleric_says", "transact.believe" },
	{ Data::TMONSTER_WIZARD, "transact.a_wizard_says", "transact.hee_e_poo_hexon_you" },
	{ Data::TMONSTER_THIEF, "transact.a_thief_says", "transact.psst_wanna_buy_a_watch" }
};

// Where a ship from a towne gets into the water, in this order
static const int SHIP_STEPS[][2] = {
	{ 0, -1 }, { -1, -1 }, { -1, 0 }, { -1, 1 }, { 0, 1 }, { 1, 1 }, { 1, 0 }, { 1, -1 }
};

// Three pages of text, nullptr is an empty line
static const char *const CREDITS[] = {
	"credits.conversion_staff", "credits.program", "credits.t_kitagawa",
	"credits.toshi_kanchi", "credits.hotchi", nullptr,
	"credits.graphics", "credits.mari_miyazawa", "credits.ichiro_unuma",
	"credits.sound", "credits.kyoko_tominaga", "credits.hotchi", "credits.flair",
	"credits.thanks", "credits.superstation", "credits.miss_freeway",
	"credits.flair_1990", nullptr
};
static const int CREDITS_PAGES[] = { 0, 6, 13, ARRAYSIZE(CREDITS) };

static void addItems(int &count, int amount) {
	count = MIN(count + amount, MAX_ITEMS);
}

void TownsOverworld::enter() {
	Data::TownsCharacter &c = player();
	if (_map.place()) {
		sound().playEffect(Shared::kEffectWhat);
		message("command.enter");
		message("command.enter_nothing");
		return;
	}
	if (c._shape != Data::TOWNS_ON_FOOT) {
		sound().playEffect(Shared::kEffectFuzz);
		message("command.enter");
		message("command.only_on_foot");
		return;
	}

	const Data::TownsPlace *place = Data::TownsWorld::findPlace(_map.world(), c._x, c._y);
	const Data::TownsSign *sign = Data::TownsWorld::findSign(_map.world(), c._x, c._y);
	if (place && place->_people) {
		enterPlace(*place);
	} else if (sign) {
		message("command.enter_sign");
		readSign(*sign);
	} else {
		sound().playEffect(Shared::kEffectWhat);
		message("command.enter_what");
	}
}

void TownsOverworld::enterPlace(const Data::TownsPlace &place) {
	Data::TownsCharacter &c = player();
	const char *enterKey = "command.enter_village";
	int tune = kTuneVillage;
	if (place._kind == Data::TMAP_TOWNE) {
		enterKey = "command.enter_towne";
		tune = kTuneTowne;
	} else if (place._kind == Data::TMAP_CASTLE) {
		enterKey = "command.enter_castle";
		tune = kTuneCastle;
	}
	message(enterKey);

	c._armsParalyzed = 0;
	c._legsParalyzed = 0;
	c._mapKind = place._kind;
	c._worldX = c._x;
	c._worldY = c._y;
	c._x = Data::TownsWorld::kPlaceStartX;
	c._y = Data::TownsWorld::kPlaceStartY;
	_isAlarmed = false;

	_map.enterPlace(place);
	worlds().enterPlace(place);
	prepareMonsters();
	message(place._nameKey);
	sound().playTune(tune);
}

void TownsOverworld::leavePlace() {
	Data::TownsCharacter &c = player();
	c._mapKind = Data::TMAP_WORLD;
	c._x = c._worldX;
	c._y = c._worldY;
	_effects.clear();
	if (!enterWorld(c._world)) {
		showDialog(_("Could not load the FM Towns map."));
		g_engine->quitGame();
		return;
	}
	if (c._shape != Data::TVEHICLE_FRIGATE)
		return;

	for (const auto &step : SHIP_STEPS) {
		const int x = Data::TownsMap::wrap(c._worldX + step[0]);
		const int y = Data::TownsMap::wrap(c._worldY + step[1]);
		if (getObject(x, y) == Data::TOBJECT_NONE &&
				_map.getTerrain(x, y) == Data::TTILE_WATER) {
			c._x = c._worldX = x;
			c._y = c._worldY = y;
			break;
		}
	}
}

void TownsOverworld::readSign(const Data::TownsSign &sign) {
	message("sign.the_sign_reads");
	if (sign._key) {
		message(sign._key);
		return;
	}

	sound().playEffect(Shared::kEffectWhirl);
	message("credits.strange_ancient_scripts_are_there");
	_creditsPage = 0;
	waitForKey(&TownsOverworld::showCredits);
}

void TownsOverworld::showCredits() {
	const int page = _creditsPage++;
	for (int i = CREDITS_PAGES[page]; i < CREDITS_PAGES[page + 1]; ++i)
		message(CREDITS[i]);
	if (_creditsPage + 1 < ARRAYSIZE(CREDITS_PAGES))
		waitForKey(&TownsOverworld::showCredits);
}

void TownsOverworld::get() {
	Data::TownsCharacter &c = player();
	const int object = getObject(c._x, c._y);
	const bool isWeapon = object == (Data::TOBJECT_WEAPON & 0xff);

	printText("get.get");
	if (!isWeapon && object != (Data::TOBJECT_ARMOUR & 0xff)) {
		sound().playEffect(Shared::kEffectWhat);
		message("get.what");
		return;
	}

	message(isWeapon ? "get.weapon" : "get.armour");
	worlds().setObject(mapNumber(), c._x, c._y, Data::TOBJECT_NONE);
	const int item = getRandomNumber(isWeapon ? LAST_WEAPON : LAST_ARMOUR);
	if (item == 0) {
		sound().playEffect(Shared::kEffectFuzz);
		message("get.empty");
		return;
	}
	printText(isWeapon ? Data::TownsItems::getWeaponKey(item) :
		Data::TownsItems::getArmourKey(item));
	message("get.got");
	addItems(isWeapon ? c._weapons[item] : c._armour[item], 1);
}

void TownsOverworld::unlock(int deltaX, int deltaY) {
	Data::TownsCharacter &c = player();
	const int x = Data::TownsMap::wrap(c._x + deltaX);
	const int y = Data::TownsMap::wrap(c._y + deltaY);

	_messageBox->advanceLine();
	if (getObject(x, y) != Data::TOBJECT_NONE || _map.getTerrain(x, y) != Data::TTILE_DOOR) {
		sound().playEffect(Shared::kEffectWhat);
		message("command.no_door");
		return;
	}
	--c._keys;
	sound().playEffect(Shared::kEffectDoor);
	_map.openDoor(x, y);
}

void TownsOverworld::transact(int deltaX, int deltaY) {
	const Data::TownsCharacter &c = player();
	const int x = Data::TownsMap::wrap(c._x + deltaX);
	const int y = Data::TownsMap::wrap(c._y + deltaY);
	if (const Data::TownsMonster *monster = worlds().findMonster(mapNumber(), x, y)) {
		talk(*monster);
		return;
	}

	if (_map.place() && isCounter(_map.getTerrain(x, y))) {
		const Data::TownsMonster *merchant = worlds().findMonster(mapNumber(),
			Data::TownsMap::wrap(x + deltaX), Data::TownsMap::wrap(y + deltaY));
		if (merchant && merchant->_type == Data::TMONSTER_MERCHANT) {
			openShop();
			return;
		}
	}
	sound().playEffect(Shared::kEffectFuzz);
	message("transact.funny_no_response");
}

void TownsOverworld::talk(const Data::TownsMonster &monster) {
	const Data::TownsPlace *place = _map.place();
	const bool isHostile = monster._state == Data::TSTATE_ATTACKS;

	if (place && monster._dialog != 0) {
		if (place->_world == Data::TWORLD_PLANET_X && place->_kind == Data::TMAP_CASTLE &&
				monster._dialog == 1) {
			// The father, who makes the old man give away the ring
			player()._found = 1;
			sound().playEffect(Shared::kEffectCast);
			startFlash(kFlashSpell);
		}
		say(Common::String::format("%s_%d", place->_dialogKey, monster._dialog).c_str());
		return;
	}
	if (monster._type == Data::TMONSTER_KING) {
		if (isHostile)
			message("transact.denied");
		else
			talkToKing();
		return;
	}
	if (isHostile) {
		say("transact.eat_death_scum");
		return;
	}

	for (const Speech &speech : SPEECHES) {
		if (speech._type == monster._type) {
			say(speech._whoKey);
			say(speech._textKey);
			return;
		}
	}
	say("transact.good_day");
}

void TownsOverworld::talkToKing() {
	Data::TownsCharacter &c = player();

	_messageBox->setFontColor(11);
	printText("transact.welcome_my_child");
	_messageBox->printMappedAscii(c._name.c_str());
	_messageBox->advanceLine();
	say("transact.first_my_50gp_tribute");
	if (!payGold(TRIBUTE)) {
		sound().playEffect(Shared::kEffectFuzz);
		say("transact.not_enough_money");
		return;
	}

	if (c._hits < 5000) {
		c._hits += 150;
	} else if (c._hits < 7500) {
		c._hits += 100;
	} else if (c._hits < MAX_HITS) {
		c._hits = MIN(c._hits + 50, MAX_HITS);
	} else {
		say("transact.no_more_h_p");
		return;
	}
	c._maxHits = MAX(c._maxHits, c._hits);
	say("transact.thou_are_greater");
	sound().playEffect(Shared::kEffectSwell);
	startFlash(kFlashSpell);
}

void TownsOverworld::offer(int deltaX, int deltaY) {
	const Data::TownsCharacter &c = player();
	const Data::TownsMonster *monster = worlds().findMonster(mapNumber(),
		Data::TownsMap::wrap(c._x + deltaX), Data::TownsMap::wrap(c._y + deltaY));
	if (!monster) {
		message("offer.no_effect");
		return;
	}

	_offerDialog = monster->_dialog;
	_messageBox->advanceLine();
	printText("offer.how_much");
	askNumber(OFFER_DIGITS, &TownsOverworld::giveOffer);
}

void TownsOverworld::giveOffer() {
	Data::TownsCharacter &c = player();
	const Data::TownsPlace *place = _map.place();

	if (_number < 1) {
		message("offer.pass");
		return;
	}
	if (!payGold(_number)) {
		sound().playEffect(Shared::kEffectBump);
		message("offer.not_enough");
		return;
	}
	if (!place || place->_world != Data::TWORLD_2008_AD ||
			place->_kind != Data::TMAP_TOWNE || _offerDialog == 0) {
		message("offer.thank_you");
		return;
	}

	switch (_offerDialog) {
	case kOfferSantre:
		message("offer.santre_said");
		if (_number >= BIG_OFFER) {
			sound().playEffect(Shared::kEffectCast);
			message("offer.enilno_is_yours");
			addItems(c._weapons[Data::TWEAPON_QUICK_SWORD], 1);
		}
		break;
	case kOfferOldMan:
		message("offer.old_man_said");
		if (_number >= BIG_OFFER) {
			if (c._found) {
				sound().playEffect(Shared::kEffectCast);
				message("offer.the_ring_is_yours");
				c._items[Data::TITEM_RING] = 1;
			} else {
				message("offer.earn_the_ring");
			}
			return;
		}
		break;
	case kOfferFlop:
		message("offer.flop_said");
		if (_number >= SMALL_OFFER) {
			int &count = c._weapons[getRandomNumber(Data::TWEAPON_PHASER - 1) + 1];
			if (count < MAX_ITEMS) {
				sound().playEffect(Shared::kEffectCast);
				++count;
				message("offer.here_take_this");
				return;
			}
		}
		break;
	default:
		if (_number >= SMALL_OFFER && getRandomNumber(7) < 6) {
			offerForAttribute();
			return;
		}
		break;
	}
	message("offer.thank_you");
}

void TownsOverworld::offerForAttribute() {
	Data::TownsCharacter &c = player();
	int *const attributes[] = {
		&c._strength, &c._agility, &c._stamina, &c._charisma, &c._wisdom, &c._intelligence
	};
	int &attribute = *attributes[getRandomNumber(ARRAYSIZE(attributes) - 1)];
	if (attribute < MAX_ATTRIBUTE)
		++attribute;
	sound().playEffect(Shared::kEffectSwell);
	message("offer.alakazam");
}

void TownsOverworld::askSteal() {
	const Data::TownsCharacter &c = player();
	const Data::TownsPlace *place = _map.place();
	if (!place || place->_kind == Data::TMAP_CASTLE) {
		message("steal.steal");
		return;
	}

	_shop = Data::TownsWorld::getShop(place->_kind, c._x, c._y);
	switch (_shop) {
	case Data::TSHOP_WEAPONS:
		message("steal.steal_weapon");
		break;
	case Data::TSHOP_ARMOUR:
		message("steal.steal_armour");
		break;
	case Data::TSHOP_FOOD:
		message("steal.steal_food");
		break;
	default:
		message("steal.steal_question");
		message("steal.not_here");
		return;
	}
	askDirection(kUseSteal);
}

void TownsOverworld::steal(int deltaX, int deltaY) {
	Data::TownsCharacter &c = player();
	if (!isCounter(_map.getTerrain(c._x + deltaX, c._y + deltaY))) {
		sound().playEffect(Shared::kEffectFuzz);
		message("steal.funny_no_shop");
		return;
	}

	bool isCaught;
	if (_isAlarmed)
		isCaught = getRandomNumber(32) != 0;
	else if (c._class == Data::TCLASS_THIEF)
		isCaught = getRandomNumber(10) > 4;
	else
		isCaught = getRandomNumber(12) >= c._agility / 20 + 1;
	if (isCaught) {
		failStealing();
		return;
	}

	if (_shop == Data::TSHOP_FOOD) {
		const int MAX_FOOD = 9999 * Data::TOWNS_FOOD_UNIT;
		const int food = getRandomNumber(2) + 1;
		// The original forgets to add it
		c._food = MIN(c._food + food * Data::TOWNS_FOOD_UNIT, MAX_FOOD);
		printText("steal.food_plus");
		printNumber(*_messageBox, food, 3);
		message("steal.food_got");
		return;
	}

	const bool isWeapon = _shop == Data::TSHOP_WEAPONS;
	const int item = getRandomNumber(isWeapon ? LAST_WEAPON : LAST_ARMOUR);
	if (item == 0) {
		failStealing();
		return;
	}
	printText(isWeapon ? Data::TownsItems::getWeaponKey(item) :
		Data::TownsItems::getArmourKey(item));
	message("steal.got");
	addItems(isWeapon ? c._weapons[item] : c._armour[item], 1);
}

void TownsOverworld::failStealing() {
	sound().playEffect(Shared::kEffectFuzz);
	message("steal.no_luck");
	if (getRandomNumber(10) <= 3)
		return;

	alarmMonsters();
	_isAlarmed = true;
	message("steal.alarm_watched_out");
	sound().playEffect(Shared::kEffectSwell);
}

} // namespace Views
} // namespace Ultima2
} // namespace Ultima
