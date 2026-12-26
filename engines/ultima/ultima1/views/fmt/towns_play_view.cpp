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

#include "ultima/ultima1/views/fmt/towns_play_view.h"

#include "common/util.h"
#include "ultima/ultima1/ultima1.h"
#include "ultima/ultima1/data/towns_world.h"
#include "ultima/shared/fmt/fmtowns_resources.h"

namespace Ultima {
namespace Ultima1 {
namespace Views {

Data::TownsCharacter &TownsPlayView::player() {
	return g_engine->_townsCharacter;
}

void TownsPlayView::message(const char *key, uint16 color) {
	_messageBox->setFontColor(color);
	_messageBox->applyFont();
	print(*_messageBox, key);
	_messageBox->advanceLine();
	_messageBox->setFontColor(15);
}

void TownsPlayView::optionalMessage(const char *key) {
	if (!_resources->text(key).empty())
		message(key);
}

void TownsPlayView::skipMessageLine() {
	const Shared::TextBoxState &state = _messageBox->state();
	_messageBox->applyFont();
	_messageBox->fillArea(state.cursorColumn, state.cursorRow,
		state.cursorColumn + 1, state.cursorRow);
	_messageBox->applyFont();
	_messageBox->advanceLine();
}

void TownsPlayView::collectInventory() {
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
			countVehicles(i), i == c._vehicle);
	}
	for (int i = 0; i < ARRAYSIZE(c._gems); ++i)
		addInventoryLine(Common::String::format("items.gem%d", i), c._gems[i]);
}

void TownsPlayView::printCharacter(int row) {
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

	const Data::TownsCharacter &c = player();
	printAt(*_noticeBox, 2, row, "stats.name_label");
	_noticeBox->printMappedAscii(c._name.c_str());
	printAt(*_noticeBox, 2, row + 1, "stats.a_level");
	_noticeBox->setCursor(36, row + 1);
	printNumber(*_noticeBox, c._experience / 1000 + 1, 2);
	printAt(*_noticeBox, 2, row + 2, "stats.sex_label");
	printAt(*_noticeBox, 24, row + 2, SEX_KEYS[c._sex]);
	printAt(*_noticeBox, 2, row + 3, "stats.race_label");
	printAt(*_noticeBox, 24, row + 3, RACE_KEYS[c._race]);
	printAt(*_noticeBox, 2, row + 4, "stats.type_label");
	printAt(*_noticeBox, 24, row + 4, CLASS_KEYS[c._class]);
}

void TownsPlayView::printInventory(int row, int lastRow) {
	const uint NAME_LENGTH = 13;	// Shorter names are followed by dots

	for (; row <= lastRow && !_inventory.empty(); ++row) {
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
		printAt(*_noticeBox, 0, lastRow + 1, "items.more");
	showInfo("ui.press_space_continue");
}

void TownsPlayView::printResources(Shared::TextBox &box) {
	Data::TownsCharacter &c = player();
	c._hits = CLIP(c._hits, 0, Data::TOWNS_MAX_VALUE);
	c._food = CLIP(c._food, 0, Data::TOWNS_MAX_VALUE);
	c._experience = CLIP(c._experience, 0, Data::TOWNS_MAX_VALUE);
	c._gold = CLIP(c._gold, 0, Data::TOWNS_MAX_VALUE);

	box.setFontColor(c._hits == 0 ? 14 : (c._hits < 50 ? 11 : 15));
	box.applyFont();
	box.setCursor(7, 1);
	printNumber(box, c._hits, 4);
	box.setCursor(7, 2);
	printNumber(box, c._food, 4);
	box.setCursor(22, 1);
	printNumber(box, c._experience, 4);
	box.setCursor(22, 2);
	printNumber(box, c._gold, 4);
	box.setFontColor(15);
}

bool TownsPlayView::chooseReadyKind(const Graphics::Views::KeypressMessage &msg) {
	Data::TownsCharacter &c = player();
	switch (msg.keycode) {
	case Common::KEYCODE_a:
		_readyList = { "weapons.ready_armour", "armour_names.long%d",
			c._armour, ARRAYSIZE(c._armour), &c._readyArmour, 0 };
		break;
	case Common::KEYCODE_s:
		_readyList = { "spells.spell_label", "spells.long%d",
			c._spells, ARRAYSIZE(c._spells), &c._readySpell, 0 };
		break;
	case Common::KEYCODE_w:
		_readyList = { "weapons.ready_weapon", "weapon_names.long%d",
			c._weapons, ARRAYSIZE(c._weapons), &c._readyWeapon, 0 };
		break;
	default:
		message("weapons.ready_nothing");
		return false;
	}
	return true;
}

void TownsPlayView::listReadyItems(int y, int height) {
	_noticeBox = createBox(28, y, 316, height, 41, 17, 15, 15, 9);
	printAt(*_noticeBox, 13, 0, _readyList._titleKey);

	// Bare hands, no armour and prayer have an amount too, but it isn't positive
	int listed = 0;
	for (int i = _readyList._first; i < _readyList._count; ++i)
		listed += _readyList._amounts[i] != 0;

	int row = 9 - listed / 2;
	for (int i = _readyList._first; i < _readyList._count; ++i) {
		if (_readyList._amounts[i] == 0)
			continue;

		const char letter[] = { (char)('A' + i), '\0' };
		_noticeBox->applyFont();
		_noticeBox->setCursor(2, row);
		_noticeBox->printMappedAscii(letter);
		_noticeBox->printSjis(")");
		print(*_noticeBox, Common::String::format(_readyList._nameKey, i).c_str());
		++row;
	}
}

void TownsPlayView::readyItem(const Graphics::Views::KeypressMessage &msg) {
	// With any other key it stays the same
	const int item = msg.keycode - Common::KEYCODE_a;
	if (item >= 0 && item < _readyList._count && _readyList._amounts[item] != 0)
		*_readyList._ready = item;

	_messageBox->applyFont();
	print(*_messageBox,
		Common::String::format(_readyList._nameKey, *_readyList._ready).c_str());
	message("weapons.ready_done");
}

void TownsPlayView::eraseTypedCharacter() {
	const int column = _messageBox->state().cursorColumn - 2;
	const int row = _messageBox->state().cursorRow;
	_messageBox->fillArea(column, row, column + 3, row);
	_messageBox->setCursor(column, row);
	present();
}

void TownsPlayView::askWord() {
	message("npc.yell");
	_messageBox->applyFont();
	print(*_messageBox, "npc.word");
	_word.clear();
}

bool TownsPlayView::typeWord(const Graphics::Views::KeypressMessage &msg) {
	const uint MAX_LENGTH = 9;

	if (msg.keycode == Common::KEYCODE_BACKSPACE) {
		if (!_word.empty()) {
			_word.deleteLastChar();
			eraseTypedCharacter();
		}
		return false;
	}

	if (msg.keycode == Common::KEYCODE_ESCAPE || msg.keycode == Common::KEYCODE_RETURN ||
			msg.keycode == Common::KEYCODE_KP_ENTER) {
		skipMessageLine();
		if (msg.keycode == Common::KEYCODE_ESCAPE)
			_word.clear();
		if (_word.empty())
			return true;

		// Only the first word counts
		_word.trim();
		const size_t end = _word.findFirstOf(' ');
		if (end != Common::String::npos)
			_word = _word.substr(0, end);
		return true;
	}

	if (_word.size() < MAX_LENGTH && (Common::isAlnum(msg.ascii) || msg.ascii == ' ')) {
		const char letter[] = { (char)toupper(msg.ascii), '\0' };
		_word += letter[0];
		_messageBox->applyFont();
		_messageBox->printMappedAscii(letter);
		present();
	}
	return false;
}

bool TownsPlayView::replyToWord(const Common::String &word) {
	static const char *const REPLIES[][2] = {
		{ "EVOCARE", "npc.yell_evocare" }, { "ULTIMA", "npc.yell_ultima" },
		{ "HOHOHO", "npc.yell_hohoho" }, { "ZZZ", "npc.yell_zzz" },
		{ "IOLO", "npc.yell_iolo" }, { "TOWNS", "npc.yell_towns" },
		{ "BRITISH", "npc.yell_british" }
	};

	for (const char *const *reply : REPLIES) {
		if (word == reply[0]) {
			if (reply == REPLIES[0])
				sound().playEffect(Shared::kEffectFuzz);
			message(reply[1]);
			return true;
		}
	}
	if (word != "VOLUME" && word != "VOL")
		return false;

	cycleSoundMode();
	return true;
}

void TownsPlayView::cycleSoundMode() {
	sound().cycleMode();
	message("ui.volume");
	message(sound().isMusicOn() ? "ui.bgm_on" : "ui.bgm_off");
	message(sound().areEffectsOn() ? "ui.se_on" : "ui.se_off");
}

void TownsPlayView::freeResources() {
	delete _messageBox;
	delete _noticeBox;
	_messageBox = nullptr;
	_noticeBox = nullptr;
	TownsView::freeResources();
}

TownsPlayView::TownsPlayView(const Common::String &name) : Shared::TownsView(name) {
}

TownsPlayView::~TownsPlayView() {
	TownsPlayView::freeResources();
}

void TownsPlayView::addInventoryLine(const Common::String &nameKey, int value,
		bool isReady) {
	if (value == 0)
		return;

	const InventoryLine line = { nameKey, value, isReady };
	_inventory.push_back(line);
}

} // namespace Views
} // namespace Ultima1
} // namespace Ultima
