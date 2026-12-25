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

#include "ultima/ultima1/ultima1.h"
#include "ultima/ultima1/data/towns_world.h"
#include "ultima/ultima1/gfx/fmt/fmtowns_resources.h"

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
	const Gfx::TextBoxState &state = _messageBox->state();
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
	TownsGameView::freeResources();
}

TownsPlayView::TownsPlayView(const Common::String &name) : TownsGameView(name) {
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
