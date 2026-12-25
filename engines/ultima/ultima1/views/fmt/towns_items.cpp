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

// Searching, stealing, dropping things, the inventory and yelling, part of the
// overworld view
#include "ultima/ultima1/views/fmt/towns_overworld.h"

#include "common/util.h"
#include "ultima/ultima1/gfx/fmt/fmtowns_resources.h"

namespace Ultima {
namespace Ultima1 {
namespace Views {

static const int MAX_VALUE = 9999;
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

static const uint MAX_WORD_LENGTH = 9;
static const int NAMED_TUNES = 10;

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
		sound().playEffect(kEffectWhat);
		endTurn();
		return;
	}
	if (!_location.isInCastle()) {
		message("items.get_what");
		sound().playEffect(kEffectWhat);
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
		sound().playEffect(kEffectWhat);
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
		sound().playEffect(kEffectWhat);
		endTurn();
		return;
	}

	const byte tile = _location.getTile(player()._mapX, player()._mapY);
	if (tile != ARMOUR_TILE && tile != FOOD_TILE && tile != WEAPON_TILE) {
		message("items.steal_nothing_here");
		sound().playEffect(kEffectWhat);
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
		sound().playEffect(kEffectWhat);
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
		sound().playEffect(kEffectWhat);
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
	sound().playEffect(kEffectCast);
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
	sound().playEffect(kEffectCast);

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

void TownsOverworld::showInventory() {
	static const char *const SEX_KEYS[] = {
		"race_sex_class.sex_male", "race_sex_class.sex_female", "race_sex_class.sex_other"
	};
	static const char *const RACE_KEYS[] = {
		"race_sex_class.race_human", "race_sex_class.race_elf",
		"race_sex_class.race_dwarf", "race_sex_class.race_bobbit"
	};
	static const char *const CLASS_KEYS[] = {
		"race_sex_class.class_fighter", "race_sex_class.class_cleric",
		"race_sex_class.class_wizard", "race_sex_class.class_thief"
	};
	const int FIRST_ROW = 7;

	const Data::TownsCharacter &c = player();
	const int attributes[] = {
		c._strength, c._agility, c._stamina, c._charisma, c._wisdom, c._intelligence
	};

	_inventory.clear();
	addInventoryLine("stats.hit_points", c._hits);
	for (int i = 0; i < ARRAYSIZE(attributes); ++i)
		addInventoryLine(Common::String::format("items.attribute%d", i), attributes[i]);
	addInventoryLine("currency.copper_pence", c._gold % 10);
	addInventoryLine("currency.silver_pieces", c._gold % 100 / 10);
	addInventoryLine("currency.gold_crowns", c._gold / 100);
	addInventoryLine("currency.enemy_vessels", c._enemyVessels);
	for (int i = 1; i < ARRAYSIZE(c._armour); ++i) {
		addInventoryLine(Common::String::format("armour_names.long%d", i),
			c._armour[i], i == c._readyArmour);
	}
	for (int i = 1; i < ARRAYSIZE(c._weapons); ++i) {
		addInventoryLine(Common::String::format("weapon_names.long%d", i),
			c._weapons[i], i == c._readyWeapon);
	}
	for (int i = 1; i < ARRAYSIZE(c._spells); ++i) {
		addInventoryLine(Common::String::format("spells.long%d", i),
			c._spells[i], i == c._readySpell);
	}
	for (int i = Data::TVEHICLE_HORSE; i <= Data::TVEHICLE_TIME_MACHINE; ++i) {
		addInventoryLine(Common::String::format("transport.vehicle%d", i),
			_world.countVehicles(i, c), i == c._vehicle);
	}
	for (int i = 0; i < ARRAYSIZE(c._gems); ++i)
		addInventoryLine(Common::String::format("items.gem%d", i), c._gems[i]);

	message("stats.ztats");
	openMapBox(15);
	_noticeBox->setFontColor(11);
	printAt(*_noticeBox, 12, 1, "items.inventory");
	_noticeBox->setFontColor(15);
	printAt(*_noticeBox, 2, 2, "stats.name_label");
	_noticeBox->printMappedAscii(c._name.c_str());
	printAt(*_noticeBox, 2, 3, "stats.a_level");
	_noticeBox->setCursor(36, 3);
	printNumber(*_noticeBox, c._experience / 1000 + 1, 2);
	printAt(*_noticeBox, 2, 4, "stats.sex_label");
	printAt(*_noticeBox, 24, 4, SEX_KEYS[c._sex]);
	printAt(*_noticeBox, 2, 5, "stats.race_label");
	printAt(*_noticeBox, 24, 5, RACE_KEYS[c._race]);
	printAt(*_noticeBox, 2, 6, "stats.type_label");
	printAt(*_noticeBox, 24, 6, CLASS_KEYS[c._class]);
	listInventory(FIRST_ROW);
}

void TownsOverworld::addInventoryLine(const Common::String &nameKey, int value,
		bool isReady) {
	if (value == 0)
		return;

	const InventoryLine line = { nameKey, value, isReady };
	_inventory.push_back(line);
}

void TownsOverworld::listInventory(int row) {
	const int LAST_ROW = 16;
	const uint NAME_LENGTH = 13;	// Shorter names are followed by dots

	for (; row <= LAST_ROW && !_inventory.empty(); ++row) {
		const InventoryLine line = _inventory.remove_at(0);
		printAt(*_noticeBox, 2, row, line._nameKey.c_str());
		for (uint i = _resources->text(line._nameKey.c_str()).size(); i < NAME_LENGTH; ++i)
			print(*_noticeBox, "items.dot");

		_noticeBox->setFontColor(line._ready ? 14 : 15);
		_noticeBox->applyFont();
		_noticeBox->setCursor(32, row);
		printNumber(*_noticeBox, line._value, 4);
		_noticeBox->setFontColor(15);
	}

	if (!_inventory.empty())
		printAt(*_noticeBox, 0, LAST_ROW + 1, "items.more");
	showInfo("ui.press_space_continue");
	_state = kStateInventory;
	drawMap();
	present();
}

void TownsOverworld::closeInventoryPage() {
	clearInfo();
	if (_inventory.empty()) {
		closeReadyList();
	} else {
		openMapBox(15);
		listInventory(1);
	}
}

void TownsOverworld::yell() {
	message("npc.yell");
	_messageBox->applyFont();
	print(*_messageBox, "npc.word");
	_word.clear();
	_state = kStateYell;
	present();
}

void TownsOverworld::handleYellKey(const KeypressMessage &msg) {
	if (msg.keycode == Common::KEYCODE_BACKSPACE) {
		if (!_word.empty()) {
			_word.deleteLastChar();
			eraseTypedCharacter();
		}
		return;
	}

	const bool isCanceled = msg.keycode == Common::KEYCODE_ESCAPE;
	if (isCanceled || msg.keycode == Common::KEYCODE_RETURN ||
			msg.keycode == Common::KEYCODE_KP_ENTER) {
		skipMessageLine();
		_state = kStateWalk;
		if (isCanceled || _word.empty())
			message("npc.yell_pass");
		else
			useWord(_word);
		// The sound tests still need a number
		if (_state == kStateWalk)
			endTurn();
		return;
	}

	if (_word.size() < MAX_WORD_LENGTH && (Common::isAlnum(msg.ascii) || msg.ascii == ' ')) {
		const char letter[] = { (char)toupper(msg.ascii), '\0' };
		_word += letter[0];
		_messageBox->applyFont();
		_messageBox->printMappedAscii(letter);
		present();
	}
}

void TownsOverworld::useWord(const Common::String &word) {
	static const char *const REPLIES[][2] = {
		{ "EVOCARE", "npc.yell_evocare" }, { "ULTIMA", "npc.yell_ultima" },
		{ "HOHOHO", "npc.yell_hohoho" }, { "ZZZ", "npc.yell_zzz" },
		{ "IOLO", "npc.yell_iolo" }, { "TOWNS", "npc.yell_towns" },
		{ "BRITISH", "npc.yell_british" }
	};

	// Only the first word counts
	Common::String first = word;
	first.trim();
	const size_t end = first.findFirstOf(' ');
	if (end != Common::String::npos)
		first = first.substr(0, end);

	for (const char *const *reply : REPLIES) {
		if (first == reply[0]) {
			if (reply == REPLIES[0])
				sound().playEffect(kEffectFuzz);
			message(reply[1]);
			return;
		}
	}
	if (first == "HELP")
		recallQuest();
	else if (first == "MODE")
		showDebugMode();
	else if (first == "VOLUME" || first == "VOL")
		cycleSoundMode();
	else if (first == "SOUND" || first == "MUSIC")
		askSoundNumber(first == "MUSIC");
	else if (!useDebugWord(first))
		_messageBox->advanceLine();
}

void TownsOverworld::recallQuest() {
	const int *quests = player()._quests;
	const int count = ARRAYSIZE(player()._quests);

	// First the last castle, then the ones that want a monster killed
	int castle = _lastCastle;
	if (castle != -1 && quests[castle] != Data::TQUEST_ACTIVE)
		castle = -1;
	for (int i = 1; i < count && castle == -1; i += 2) {
		if (quests[i] == Data::TQUEST_ACTIVE)
			castle = i;
	}
	for (int i = 0; i < count && castle == -1; i += 2) {
		if (quests[i] == Data::TQUEST_ACTIVE)
			castle = i;
	}
	if (castle == -1)
		return;

	optionalMessage("npc.help_voice");
	if (castle % 2) {
		optionalMessage("npc.help_kill");
		printMonsterName((castle + 1) * 5 / 2 + 4);
		message("npc.help_kill_end");
	} else {
		const int LAST_LANDMARK = 48;
		optionalMessage("npc.help_find");
		_messageBox->applyFont();
		print(*_messageBox,
			Common::String::format("world.location%d", LAST_LANDMARK - castle).c_str());
		message("npc.help_find_end");
	}
}

bool TownsOverworld::useDebugWord(const Common::String &word) {
	const int SECRET_AMOUNT = 1000;
	const int BONUS = 5000;
	const int BEST_WEAPON = 15;
	const int BEST_ARMOUR = 5;

	Data::TownsCharacter &c = player();
	if (word == "RIE") {
		if (c._food == SECRET_AMOUNT && c._gold == SECRET_AMOUNT && c._hits == SECRET_AMOUNT) {
			c._debugMode = 1;
			c._food += BONUS;
			drawResources();
		}
		return true;
	}
	if (c._debugMode != 1)
		return false;

	if (word == "FOD") {
		c._food = MAX_VALUE;
		message("npc.yell_food");
	} else if (word == "GLD") {
		c._gold = MAX_VALUE;
		message("npc.yell_money");
	} else if (word == "HPT") {
		c._hits = MAX_VALUE;
		message("npc.yell_power");
	} else if (word == "POS") {
		_messageBox->applyFont();
		print(*_messageBox, "npc.yell_x");
		printNumber(*_messageBox, c._mapX, 3);
		_messageBox->applyFont();
		print(*_messageBox, "npc.yell_y");
		printNumber(*_messageBox, c._mapY, 3);
		_messageBox->advanceLine();
	} else if (word == "ZOMBIE") {
		c._hits = c._food = c._experience = c._gold = MAX_VALUE;
		c._weapons[BEST_WEAPON] = MIN(c._weapons[BEST_WEAPON] + 1, MAX_ITEM_COUNT);
		c._armour[BEST_ARMOUR] = MIN(c._armour[BEST_ARMOUR] + 1, MAX_ITEM_COUNT);
		c._readyWeapon = BEST_WEAPON;
		c._readyArmour = BEST_ARMOUR;
		message("npc.yell_thank_you");
	} else if (word == "NANNO") {
		c._debugMode = 0;
		c._gold += BONUS;
	} else {
		return false;
	}
	drawResources();
	drawAttributes();
	return true;
}

void TownsOverworld::showDebugMode() {
	const int MODES = 4;

	const int mode = player()._debugMode;
	message("npc.yell_mode");
	if (mode >= 1 && mode <= MODES)
		message(Common::String::format("npc.yell_mode%d", mode).c_str());
}

void TownsOverworld::makeNoise() {
	message("npc.noise");
	cycleSoundMode();
	endTurn();
}

void TownsOverworld::cycleSoundMode() {
	sound().cycleMode();
	message("ui.volume");
	message(sound().isMusicOn() ? "ui.bgm_on" : "ui.bgm_off");
	message(sound().areEffectsOn() ? "ui.se_on" : "ui.se_off");
}

void TownsOverworld::askSoundNumber(bool isMusic) {
	_testingMusic = isMusic;
	_amount.clear();
	message(isMusic ? "ui.music_test" : "ui.se_test");
	message(isMusic ? "ui.music_select" : "ui.se_select");
	_state = kStateSoundTest;
	present();
}

void TownsOverworld::handleSoundTest(const KeypressMessage &msg) {
	const uint MAX_DIGITS = 2;

	if (msg.ascii == 0)
		return;

	if (msg.keycode == Common::KEYCODE_BACKSPACE) {
		if (!_amount.empty()) {
			_amount.deleteLastChar();
			eraseTypedCharacter();
		}
	} else if (msg.keycode == Common::KEYCODE_ESCAPE) {
		_amount.clear();
		playTestedSound();
	} else if (msg.keycode == Common::KEYCODE_RETURN || msg.keycode == Common::KEYCODE_KP_ENTER) {
		playTestedSound();
	} else if (msg.ascii >= '0' && msg.ascii <= '9') {
		const char digit[] = { (char)msg.ascii, '\0' };
		_amount += digit[0];
		_messageBox->applyFont();
		_messageBox->printMappedAscii(digit);
		present();
		if (_amount.size() == MAX_DIGITS)
			playTestedSound();
	} else {
		sound().playEffect(kEffectWhat);
	}
}

void TownsOverworld::playTestedSound() {
	const int number = atoi(_amount.c_str());
	const bool isCanceled = _amount.empty();
	const int count = _testingMusic ? (int)TownsSound::kTuneCount : (int)kEffectCount;
	skipMessageLine();
	_amount.clear();

	if (!isCanceled && (number < 1 || number > count)) {
		sound().playEffect(kEffectWhat);
		message(_testingMusic ? "ui.music_select" : "ui.se_select");
		present();
		return;
	}

	if (!isCanceled && _testingMusic) {
		// The last two are variants of the first one, without a name
		if (number <= NAMED_TUNES)
			message(Common::String::format("ui.tune%d", number).c_str());
		sound().playTune(number - 1);
	} else if (!isCanceled) {
		message(Common::String::format("ui.effect%d", number).c_str());
		sound().playEffect(number - 1);
	}
	_state = kStateWalk;
	endTurn();
}

} // namespace Views
} // namespace Ultima1
} // namespace Ultima
