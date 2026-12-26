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

static const int STATUS_COLUMNS = 38;
static const int STATUS_ROWS = 18;
static const int STATUS_COLUMN = 3;
static const int FIRST_LIST_ROW = 4;
static const int LAST_LIST_ROW = 13;

enum ZtatsPage {
	kZtatsAttributes,
	kZtatsInventory,
	kZtatsWeapons,
	kZtatsArmours,
	kZtatsPageCount
};

static uint16 getStatusColor(int status) {
	switch (status) {
	case Data::TSTATUS_GOOD:
		return 12;
	case Data::TSTATUS_POISONED:
		return 13;
	case Data::TSTATUS_DEAD:
		return 14;
	case Data::TSTATUS_ASHES:
		return 9;
	default:
		return 15;
	}
}

void TownsOverworld::openStatusBox() {
	// Between the squares of the title
	static const char SQUARES[] = "\x81\xa1\x81\xa1\x81\xa1";

	delete _statusBox;
	_statusBox = createBox(26, 63, 320, 320, STATUS_COLUMNS, STATUS_ROWS, 15, 15, 10);
	_statusBox->setCursor(4, 0);
	_statusBox->setFontColor(13);
	_statusBox->applyFont();
	_statusBox->printSjis(SQUARES);
	_statusBox->setFontColor(11);
	_statusBox->applyFont();
	print(*_statusBox, "ztats.status");
	_statusBox->setFontColor(13);
	_statusBox->applyFont();
	_statusBox->printSjis(SQUARES);
	_statusBox->setFontColor(15);
	printAt(*_statusBox, STATUS_COLUMN, 2, "ztats.name");
}

void TownsOverworld::closeStatusBox() {
	if (_statusBox)
		_statusBox->hide(0);
	delete _statusBox;
	_statusBox = nullptr;
}

int TownsOverworld::getLastItem(bool isArmour) const {
	if (isArmour) {
		if (party()._canUseExoticArmour)
			return Data::TARMOUR_EXOTIC;
		return party()._canUseExotics ? Data::TARMOUR_PLATE_2 : Data::TARMOUR_PLATE;
	}
	if (party()._canUseExoticArms)
		return Data::TWEAPON_EXOTIC;
	return party()._canUseExotics ? Data::TWEAPON_SWORD_4 : Data::TWEAPON_TWO_HANDED_SWORD;
}

void TownsOverworld::chooseWeapon(int index) {
	_actor = index;
	chooseItem(false);
}

void TownsOverworld::chooseArmour(int index) {
	_actor = index;
	chooseItem(true);
}

void TownsOverworld::chooseItem(bool isArmour) {
	if (_actor == kNoAnswer) {
		message("common.pass");
		return;
	}

	const int last = getLastItem(isArmour);
	Common::String letters;
	for (int i = 0; i <= last; ++i)
		letters += (char)('A' + i);

	openStatusBox();
	_statusBox->printMappedAscii(party().member(_actor)._name.c_str());
	printAt(*_statusBox, 0, 3, isArmour ? "ztats.armours" : "ztats.weapons");
	_nextItem = 1;
	showItems(isArmour);

	printText(isArmour ? "wear.question" : "ready.question");
	askLetter(isArmour ? &TownsOverworld::wearArmour : &TownsOverworld::readyWeapon,
		letters, Shared::kEffectWhat);
}

void TownsOverworld::readyWeapon(int weapon) {
	closeStatusBox();
	if (weapon == kNoAnswer) {
		message("common.pass");
		return;
	}

	Data::TownsCharacter &c = party().member(_actor);
	const Data::TownsProfessionInfo *profession =
		TownsItems::getProfession((char)c._profession);
	if (weapon != Data::TWEAPON_EXOTIC && profession && weapon >= profession->_weaponCount) {
		sound().playEffect(Shared::kEffectFuzz);
		message("ready.not_allowed");
		return;
	}

	message(TownsItems::getWeaponKey(weapon));
	if (c._weapons[weapon] > 0) {
		c._readyWeapon = weapon;
		message("ready.readied");
	} else {
		sound().playEffect(Shared::kEffectBump);
		message("ready.none_owned");
	}
}

void TownsOverworld::wearArmour(int armour) {
	closeStatusBox();
	if (armour == kNoAnswer) {
		message("common.pass");
		return;
	}

	Data::TownsCharacter &c = party().member(_actor);
	const Data::TownsProfessionInfo *profession =
		TownsItems::getProfession((char)c._profession);
	if (armour != Data::TARMOUR_EXOTIC && profession && armour >= profession->_armourCount) {
		sound().playEffect(Shared::kEffectFuzz);
		message("wear.not_allowed");
		return;
	}

	message(TownsItems::getArmourKey(armour));
	if (c._armours[armour] > 0) {
		c._readyArmour = armour;
		message("wear.readied");
	} else {
		sound().playEffect(Shared::kEffectBump);
		message("wear.none_owned");
	}
}

void TownsOverworld::showItems(bool isArmour) {
	const Data::TownsCharacter &c = party().member(_actor);
	const int count = isArmour ? Data::TOWNS_ARMOUR_COUNT : Data::TOWNS_WEAPON_COUNT;
	const int first = _nextItem;
	int row = FIRST_LIST_ROW;

	_nextItem = 0;
	_statusBox->applyFont();
	_statusBox->fillArea(0, FIRST_LIST_ROW, STATUS_COLUMNS, STATUS_ROWS);
	for (int item = first; item < count; ++item) {
		const int owned = isArmour ? c._armours[item] : c._weapons[item];
		if (owned <= 0)
			continue;
		if (row > LAST_LIST_ROW) {
			_nextItem = item;
			break;
		}

		const char letter[] = { (char)('A' + item), '\0' };
		_statusBox->applyFont();
		_statusBox->setCursor(STATUS_COLUMN + 2, row++);
		_statusBox->printMappedAscii(letter);
		_statusBox->printSjis("\x81\x7c\x81\x40");
		print(*_statusBox, isArmour ? TownsItems::getArmourKey(item) :
			TownsItems::getWeaponKey(item));
		_statusBox->printSjis("\x81\x40\x81\x7c");
		_statusBox->printMappedAscii("(");
		printNumber(*_statusBox, owned, 2);
		_statusBox->printMappedAscii(")");
	}

	clearInfo();
	if (_nextItem > 0 || _state == kStateZtats)
		showInfo("ask.more");
}

void TownsOverworld::openZtats(int index) {
	if (index == kNoAnswer) {
		message("common.pass");
		return;
	}

	const Data::TownsCharacter &c = party().member(index);
	_actor = index;
	clearField();
	openStatusBox();
	_statusBox->setFontColor(getStatusColor(c._status));
	_statusBox->applyFont();
	_statusBox->printMappedAscii(c._name.c_str());
	_statusBox->printSjis("  ");
	print(*_statusBox, TownsItems::getStatusKey((char)c._status));
	_statusBox->setFontColor(15);

	_state = kStateZtats;
	_ztatsPage = kZtatsAttributes;
	showZtatsPage();
}

void TownsOverworld::showZtatsPage() {
	static const char *const HEADING_KEYS[kZtatsPageCount] = {
		"ztats.attributes", "ztats.inventory", "ztats.weapons", "ztats.armours"
	};

	_nextItem = 0;
	_statusBox->applyFont();
	_statusBox->fillArea(0, 3, STATUS_COLUMNS, STATUS_ROWS);
	printAt(*_statusBox, 0, 3, HEADING_KEYS[_ztatsPage]);
	switch (_ztatsPage) {
	case kZtatsAttributes:
		showZtatsAttributes();
		showInfo("ask.more");
		break;
	case kZtatsInventory:
		showZtatsInventory();
		showInfo("ask.more");
		break;
	default:
		// Everybody has hands and skin
		_nextItem = 1;
		showItems(_ztatsPage == kZtatsArmours);
		break;
	}
}

void TownsOverworld::showZtatsAttributes() {
	const Data::TownsCharacter &c = party().member(_actor);
	const struct {
		const char *_key;
		const char *_spaces;
		int _value;
		int _digits;
	} VALUES[] = {
		{ "ztats.str", "    ", c._strength, 3 },
		{ "ztats.dex", "    ", c._dexterity, 3 },
		{ "ztats.int", "    ", c._intelligence, 3 },
		{ "ztats.wis", "    ", c._wisdom, 3 },
		{ "ztats.m_p", "    ", c._magic, 3 },
		{ "ztats.h_p", "  ", c._hits, 4 },
		{ "ztats.m_h", "  ", c._maxHits, 4 },
		{ "ztats.exp", "", c._experience, 5 }
	};
	int row = FIRST_LIST_ROW;

	for (const auto &value : VALUES) {
		printAt(*_statusBox, STATUS_COLUMN, row++, value._key);
		_statusBox->printSjis(value._spaces);
		printNumber(*_statusBox, value._value, value._digits);
	}
}

void TownsOverworld::showZtatsInventory() {
	const Data::TownsCharacter &c = party().member(_actor);
	const struct {
		const char *_key;
		int _value;
	} VALUES[] = {
		{ "ztats.gold", c._gold },
		{ "ztats.gems", c._gems },
		{ "ztats.keys", c._keys },
		{ "ztats.powd", c._powders },
		{ "ztats.trch", c._torches }
	}, THINGS[] = {
		{ "ztats.card_of_death", c._cards[Data::TCARD_DEATH] },
		{ "ztats.card_of_sol", c._cards[Data::TCARD_SOL] },
		{ "ztats.card_of_love", c._cards[Data::TCARD_LOVE] },
		{ "ztats.card_of_moons", c._cards[Data::TCARD_MOONS] },
		{ "ztats.mark_of_force", c._marks[Data::TMARK_FORCE] },
		{ "ztats.mark_of_fire", c._marks[Data::TMARK_FIRE] },
		{ "ztats.mark_of_snake", c._marks[Data::TMARK_SNAKE] },
		{ "ztats.mark_of_kings", c._marks[Data::TMARK_KINGS] }
	};
	int row = FIRST_LIST_ROW;

	for (const auto &value : VALUES) {
		printAt(*_statusBox, STATUS_COLUMN, row++, value._key);
		printNumber(*_statusBox, value._value, 5);
	}
	// Each one has its own row
	for (const auto &thing : THINGS) {
		if (thing._value)
			printAt(*_statusBox, STATUS_COLUMN, row, thing._key);
		++row;
	}
	printAt(*_statusBox, STATUS_COLUMN, row++, "ztats.weapon");
	print(*_statusBox, TownsItems::getWeaponKey(c._readyWeapon));
	printAt(*_statusBox, STATUS_COLUMN, row, "ztats.armour");
	print(*_statusBox, TownsItems::getArmourKey(c._readyArmour));
}

void TownsOverworld::handleZtatsKey(const KeypressMessage &msg) {
	if (msg.ascii == 0)
		return;

	clearInfo();
	if (msg.keycode != Common::KEYCODE_ESCAPE) {
		if (_nextItem > 0) {
			showItems(_ztatsPage == kZtatsArmours);
			present();
			return;
		}
		if (++_ztatsPage < kZtatsPageCount) {
			showZtatsPage();
			present();
			return;
		}
	}

	closeStatusBox();
	_state = kStateCommand;
	finishTurn();
}

void TownsOverworld::openChest(int index) {
	Data::TownsCharacter &c = party().member(index);
	int gold = getRandomNumber(60) + 30;
	if (_dungeon.isActive())
		gold += _dungeon.level() * 10 + getRandomNumber(30);

	sound().playEffect(Shared::kEffectSwell);
	c.addGold(gold);
	printText("chest.gold");
	printNumber(*_messageBox, gold, 3);
	message("chest.gold_end");
	if (getRandomNumber(3) == 0)
		return;

	// The better ones are rare
	const int random = getRandomNumber(255);
	const bool isWeapon = random < 128;
	const int item = random & getRandomNumber(255) & (isWeapon ? 7 : 3);
	if (item == 0)
		return;

	int &owned = isWeapon ? c._weapons[item] : c._armours[item];
	if (owned < TownsItems::kMaxOwned)
		++owned;
	printText("chest.item");
	print(*_messageBox, isWeapon ? TownsItems::getWeaponKey(item) : TownsItems::getArmourKey(item));
	message("chest.item_end");
}

} // namespace Views
} // namespace Ultima3
} // namespace Ultima
