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

#include "ultima/ultima1/views/fmt/towns_roster_view.h"

#include "common/system.h"
#include "common/translation.h"
#include "common/util.h"

namespace Ultima {
namespace Ultima1 {
namespace Views {

// Estimates, as the original waits with busy loops
static const uint32 CHOSEN_MILLIS = 200;
static const uint32 CURSOR_MILLIS = 100;

static const int LAST_COLUMN = 77;
static const int LAST_ROW = 23;

static const int STARTING_POINTS = 30;
static const int MIN_ATTRIBUTE = 10;
static const int MAX_ATTRIBUTE = 25;

// Position of the values of a new character
static const int VALUE_COLUMN = 40;
static const int ATTRIBUTE_COLUMN = 52;
static const int POINTS_ROW = 5;
static const int FIRST_ROW = 6;
static const int NAME_ROW = FIRST_ROW + 9;
// The typed number is this far behind the start of its prompt
static const int ENTRY_OFFSET = 23;

static const char *const MENU_KEYS[] = {
	"roster.menu_examine", "roster.menu_create", "roster.menu_terminate",
	"roster.menu_main", "roster.menu_look"
};

static const char *const MENU_CHOSEN_KEYS[] = {
	"roster.menu_examine_chosen", "roster.menu_create_chosen",
	"roster.menu_terminate_chosen", "roster.menu_main_chosen",
	"roster.menu_look_chosen"
};

static const char *const CREATE_KEYS[] = {
	"roster.create_strength", "roster.create_agility", "roster.create_stamina",
	"roster.create_charisma", "roster.create_wisdom", "roster.create_intelligence",
	"roster.create_race", "roster.create_sex", "roster.create_type",
	"roster.create_name"
};

static const char *const RACE_KEYS[] = {
	"race_sex_class.race_human", "race_sex_class.race_elf",
	"race_sex_class.race_dwarf", "race_sex_class.race_bobbit"
};

static const char *const SEX_KEYS[] = {
	"race_sex_class.sex_male", "race_sex_class.sex_female", "race_sex_class.sex_other"
};

static const char *const CLASS_KEYS[] = {
	"race_sex_class.class_fighter", "race_sex_class.class_cleric",
	"race_sex_class.class_wizard", "race_sex_class.class_thief"
};

struct ChoiceList {
	const char *_letters;
	const char *const *_nameKeys;
	const char *_titleKey;
	const char *_itemKeys[4];
	int _itemCount;
	int _itemColumn;
	int _height;
};

// The original accepts O for other, but doesn't list it
static const ChoiceList CHOICES[] = {
	{
		"HEDB", RACE_KEYS, "race_sex_class.choose_race", {
			"race_sex_class.choose_human", "race_sex_class.choose_elf",
			"race_sex_class.choose_dwarf", "race_sex_class.choose_bobbit"
		}, 4, 6, 84
	}, {
		"MFO", SEX_KEYS, "race_sex_class.choose_sex", {
			"race_sex_class.choose_male", "race_sex_class.choose_female",
			nullptr, nullptr
		}, 2, 6, 52
	}, {
		"FCWT", CLASS_KEYS, "race_sex_class.choose_class", {
			"race_sex_class.choose_fighter", "race_sex_class.choose_cleric",
			"race_sex_class.choose_wizard", "race_sex_class.choose_thief"
		}, 4, 5, 84
	}
};

void TownsRosterView::openMenu() {
	clearPage();
	_box->fillArea(19, 2, 42, 2);
	for (int i = 0; i < ARRAYSIZE(MENU_KEYS); ++i)
		printAt(*_box, 8, 3 + i, MENU_KEYS[i]);

	_state = kStateMenu;
	openList(*_box, 8, 3, 44, "ECTML");
	present();
}

void TownsRosterView::runMenuItem() {
	switch (_menuItem) {
	case kMenuExamine:
		examineRegister();
		break;
	case kMenuCreate:
		startCreate();
		break;
	case kMenuTerminate:
		startTerminate();
		break;
	case kMenuLook:
		startLook();
		break;
	default:
		replaceView("TownsTitle");
		break;
	}
}

void TownsRosterView::clearPage() {
	_box->fillArea(0, 3, LAST_COLUMN, LAST_ROW);
}

void TownsRosterView::waitForKey(Action nextAction) {
	showInfo("ui.press_space");
	_nextAction = nextAction;
	_state = kStateWaitKey;
	present();
}

void TownsRosterView::examineRegister() {
	clearPage();
	_box->setFontColor(14);
	printAt(*_box, 2, 3, "roster.register_label");
	_box->setFontColor(11);

	for (int i = 0; i < Data::TOWNS_ROSTER_SIZE; ++i) {
		const Data::TownsCharacter &c = _roster[i];
		const int row = 4 + i * 2;
		_box->applyFont();
		_box->setCursor(1, row);
		printNumber(*_box, i + 1, 2);
		_box->printMappedAscii(":");

		if (c.isEmpty()) {
			printAt(*_box, 8, row, "roster.empty");
		} else {
			printName(*_box, 8, row, c._name);
			printAt(*_box, 20, row + 1, SEX_KEYS[c._sex]);
			printAt(*_box, 40, row + 1, RACE_KEYS[c._race]);
			printAt(*_box, 58, row + 1, CLASS_KEYS[c._class]);
		}
	}
	waitForKey(&TownsRosterView::openMenu);
}

void TownsRosterView::startLook() {
	clearPage();
	printAt(*_box, 1, 3, "roster.look_at_character");
	_looking = true;
	startEntry(1, 4);
}

void TownsRosterView::showCharacter() {
	const Data::TownsCharacter &c = _roster[_slot];
	if (c.isEmpty()) {
		printAt(*_box, 25, 4, "roster.no_entry");
		waitForKey(&TownsRosterView::startLook);
		return;
	}

	printAt(*_box, 1, 4, "roster.entry");
	_box->setCursor(25, 4);
	printNumber(*_box, _slot + 1, 2);

	printAt(*_box, 11, 5, "roster.create_name");
	_box->printMappedAscii(c._name.c_str());
	printAt(*_box, 11, 6, "roster.create_type");
	print(*_box, CLASS_KEYS[c._class]);
	printAt(*_box, 11, 7, "roster.create_sex");
	print(*_box, SEX_KEYS[c._sex]);
	printAt(*_box, 11, 8, "roster.create_race");
	print(*_box, RACE_KEYS[c._race]);

	printAt(*_box, 11, 10, "roster.look_weapon");
	print(*_box, Common::String::format("weapon_names.weapon%d", c._readyWeapon).c_str());
	printAt(*_box, 11, 11, "roster.look_armour");
	print(*_box, Common::String::format("armour_names.armour%d", c._readyArmour).c_str());

	showValue(12, "roster.look_strength", c._strength);
	showValue(13, "roster.look_agility", c._agility);
	showValue(14, "roster.look_stamina", c._stamina);
	showValue(15, "roster.look_charisma", c._charisma);
	showValue(16, "roster.look_wisdom", c._wisdom);
	showValue(17, "roster.look_intelligence", c._intelligence);
	showValue(18, "roster.look_hits", c._hits);
	showValue(19, "roster.look_experience", c._experience);
	showValue(20, "roster.look_food", c._food);
	showValue(21, "roster.look_gold", c._gold);
	waitForKey(&TownsRosterView::startLook);
}

void TownsRosterView::showValue(int row, const char *key, int value) {
	printAt(*_box, 11, row, key);
	printNumber(*_box, value, 4);
}

void TownsRosterView::startEntry(int column, int row) {
	printAt(*_box, column, row, "roster.entry");
	_box->setFontColor(14);
	_box->setCursor(column + ENTRY_OFFSET, row);
	_entry.clear();
	_state = kStateSlot;
	present();
}

void TownsRosterView::typeCharacter(char c) {
	const char text[] = { c, '\0' };
	_entry += c;
	_box->applyFont();
	_box->printMappedAscii(text);
	present();
}

void TownsRosterView::eraseCharacter() {
	if (_entry.empty())
		return;

	eraseCursor();
	_entry.deleteLastChar();
	_box->setCursor(_box->state().cursorColumn - 2, _box->state().cursorRow);
	present();
}

void TownsRosterView::eraseCursor() {
	const int column = _box->state().cursorColumn;
	const int row = _box->state().cursorRow;
	_box->applyFont();
	_box->printMappedAscii(" ");
	_box->setCursor(column, row);
}

void TownsRosterView::handleSlotKey(const KeypressMessage &msg) {
	switch (msg.keycode) {
	case Common::KEYCODE_ESCAPE:
		_entry.clear();
		enterSlot();
		break;
	case Common::KEYCODE_RETURN:
	case Common::KEYCODE_KP_ENTER:
		enterSlot();
		break;
	case Common::KEYCODE_BACKSPACE:
	case Common::KEYCODE_LEFT:
		eraseCharacter();
		break;
	default:
		if (Common::isDigit(msg.ascii)) {
			typeCharacter((char)msg.ascii);
			if (_entry.size() == 2)
				enterSlot();
		}
		break;
	}
}

void TownsRosterView::enterSlot() {
	const int number = atoi(_entry.c_str());
	eraseCursor();
	_box->setFontColor(11);

	if (number == 0) {
		openMenu();
	} else if (number > Data::TOWNS_ROSTER_SIZE) {
		if (_looking) {
			printAt(*_box, 24, 4, "roster.entry_invalid");
			waitForKey(&TownsRosterView::startLook);
		} else {
			printAt(*_box, 15, 3, "roster.entry_invalid");
			waitForKey(&TownsRosterView::startCreate);
		}
	} else {
		_slot = number - 1;
		if (_looking)
			showCharacter();
		else
			createCharacter();
	}
}

void TownsRosterView::startCreate() {
	clearPage();
	printAt(*_box, 1, 3, "roster.create");
	_looking = false;
	startEntry(16, 3);
}

void TownsRosterView::createCharacter() {
	if (!_roster[_slot].isEmpty()) {
		printAt(*_box, 15, 3, "roster.not_empty");
		waitForKey(&TownsRosterView::startCreate);
		return;
	}

	printAt(*_box, 14, POINTS_ROW, "roster.points_label");
	for (int i = 0; i < ARRAYSIZE(CREATE_KEYS); ++i)
		printAt(*_box, i < kStepRace ? 20 : 14, FIRST_ROW + i, CREATE_KEYS[i]);

	_character = Data::TownsCharacter();
	_character._race = -1;
	_character._sex = -1;
	_character._class = -1;
	for (int i = 0; i <= kStepIntelligence; ++i)
		attribute(i) = MIN_ATTRIBUTE;
	_points = STARTING_POINTS;
	openStep(0);
}

void TownsRosterView::openStep(int step) {
	_step = step;

	if (step <= kStepIntelligence) {
		_state = kStateAttribute;
		drawAttribute(true);
	} else if (step <= kStepClass) {
		openChoice();
	} else if (step == kStepName) {
		_box->fillArea(VALUE_COLUMN, NAME_ROW, 68, NAME_ROW);
		_box->setCursor(VALUE_COLUMN, NAME_ROW);
		_entry.clear();
		_state = kStateName;
	} else {
		_box->fillArea(15, 3, 43, 3);
		printName(*_box, 15, 3, _character._name);
		printAt(*_box, 15, 4, "roster.create_confirm");
		showInfo("ui.push_y_n");
		_state = kStateConfirmCreate;
	}
	present();
}

int &TownsRosterView::attribute(int index) {
	int *const attributes[] = {
		&_character._strength, &_character._agility, &_character._stamina,
		&_character._charisma, &_character._wisdom, &_character._intelligence
	};
	return *attributes[index];
}

void TownsRosterView::drawAttribute(bool active) {
	_box->setFontColor(active ? 14 : 11);
	_box->applyFont();
	_box->setCursor(VALUE_COLUMN, POINTS_ROW);
	printNumber(*_box, _points, 2);
	_box->setCursor(ATTRIBUTE_COLUMN, FIRST_ROW + _step);
	printNumber(*_box, attribute(_step), 2);
	_box->setFontColor(11);
	present();
}

void TownsRosterView::handleAttributeKey(const KeypressMessage &msg) {
	int &value = attribute(_step);

	switch (msg.keycode) {
	case Common::KEYCODE_ESCAPE:
		startCreate();
		break;
	case Common::KEYCODE_UP:
	case Common::KEYCODE_KP8:
		drawAttribute(false);
		openStep(MAX(_step - 1, 0));
		break;
	case Common::KEYCODE_DOWN:
	case Common::KEYCODE_KP2:
	case Common::KEYCODE_RETURN:
	case Common::KEYCODE_KP_ENTER:
		drawAttribute(false);
		openStep(_step + 1);
		break;
	case Common::KEYCODE_RIGHT:
	case Common::KEYCODE_KP6:
		if (value < MAX_ATTRIBUTE && _points > 0) {
			++value;
			--_points;
			drawAttribute(true);
		}
		break;
	case Common::KEYCODE_LEFT:
	case Common::KEYCODE_KP4:
	case Common::KEYCODE_BACKSPACE:
		if (value > MIN_ATTRIBUTE) {
			--value;
			++_points;
			drawAttribute(true);
		}
		break;
	default:
		break;
	}
}

int &TownsRosterView::choice() {
	if (_step == kStepRace)
		return _character._race;
	return _step == kStepSex ? _character._sex : _character._class;
}

void TownsRosterView::openChoice() {
	const ChoiceList &list = CHOICES[_step - kStepRace];

	delete _popup;
	_popup = createBox(208, 296, 208, list._height, 25, list._itemCount, 11, 15, 10);
	printAt(*_popup, 4, 0, list._titleKey);
	for (int i = 0; i < list._itemCount; ++i)
		printAt(*_popup, list._itemColumn, 1 + i, list._itemKeys[i]);

	_box->fillArea(VALUE_COLUMN, FIRST_ROW + _step, 62, FIRST_ROW + _step);
	_box->setCursor(VALUE_COLUMN, FIRST_ROW + _step);
	_state = kStateChoice;
}

void TownsRosterView::closeChoice() {
	_popup->hide(13);
	_box->fillArea(VALUE_COLUMN, FIRST_ROW + _step, 62, FIRST_ROW + _step);
	if (choice() >= 0) {
		printAt(*_box, VALUE_COLUMN, FIRST_ROW + _step,
			CHOICES[_step - kStepRace]._nameKeys[choice()]);
	}
}

void TownsRosterView::handleChoiceKey(const KeypressMessage &msg) {
	switch (msg.keycode) {
	case Common::KEYCODE_ESCAPE:
		closeChoice();
		startCreate();
		break;
	case Common::KEYCODE_UP:
		closeChoice();
		openStep(_step - 1);
		break;
	case Common::KEYCODE_DOWN:
		closeChoice();
		openStep(choice() >= 0 ? _step + 1 : _step);
		break;
	default: {
		const char *letters = CHOICES[_step - kStepRace]._letters;
		for (int i = 0; letters[i]; ++i) {
			if (msg.keycode == Common::KEYCODE_a + letters[i] - 'A') {
				choice() = i;
				closeChoice();
				openStep(_step + 1);
				break;
			}
		}
		break;
	}
	}
}

void TownsRosterView::handleNameKey(const KeypressMessage &msg) {
	switch (msg.keycode) {
	case Common::KEYCODE_ESCAPE:
		startCreate();
		break;
	case Common::KEYCODE_RETURN:
	case Common::KEYCODE_KP_ENTER:
		eraseCursor();
		_entry.trim();
		if (_entry.empty()) {
			startCreate();
		} else {
			_character._name = _entry;
			_box->fillArea(VALUE_COLUMN, NAME_ROW, 68, NAME_ROW);
			printName(*_box, VALUE_COLUMN, NAME_ROW, _character._name);
			openStep(kStepConfirm);
		}
		break;
	case Common::KEYCODE_BACKSPACE:
	case Common::KEYCODE_LEFT:
		eraseCharacter();
		break;
	default:
		// The font has only capital letters for names
		if (_entry.size() < (uint)Data::TOWNS_NAME_LENGTH &&
				(Common::isAlnum(msg.ascii) || msg.ascii == ' '))
			typeCharacter((char)toupper(msg.ascii));
		break;
	}
}

void TownsRosterView::finishCreate() {
	static const int BONUS_STEPS[] = { 0, 1, 4, 5 };

	clearInfo();
	_character.setStartingValues();
	for (int step : BONUS_STEPS) {
		_box->applyFont();
		_box->setCursor(ATTRIBUTE_COLUMN, FIRST_ROW + step);
		printNumber(*_box, attribute(step), 2);
	}

	if (saveCharacter(_character)) {
		printAt(*_box, 15, 4, "roster.created");
		waitForKey(&TownsRosterView::startCreate);
	} else {
		startCreate();
	}
}

void TownsRosterView::startTerminate() {
	clearPage();
	_box->setFontColor(14);
	printAt(*_box, 2, 3, "roster.terminate");
	_box->setFontColor(11);

	for (int i = 0; i < Data::TOWNS_ROSTER_SIZE; ++i) {
		_box->applyFont();
		_box->setCursor(1, 6 + i);
		printNumber(*_box, i + 1, 2);
		printName(*_box, 8, 6 + i, ":");
		printName(*_box, 8, 6 + i, _roster[i]._name);
	}
	selectTermination();
}

void TownsRosterView::selectTermination() {
	_box->fillArea(24, 3, LAST_COLUMN, 3);
	printAt(*_box, 18, 4, "roster.terminate_select");
	_state = kStateTerminate;
	openList(*_box, 8, 6, 28, "ABCD");
	present();
}

void TownsRosterView::confirmTermination() {
	if (_roster[_slot].isEmpty()) {
		printAt(*_box, 31, 3, "roster.no_one_there");
		waitForKey(&TownsRosterView::selectTermination);
		return;
	}

	printName(*_box, 24, 3, _roster[_slot]._name);
	printAt(*_box, 18, 4, "roster.terminate_confirm");
	showInfo("ui.push_y_n");
	_state = kStateConfirmTerminate;
	present();
}

void TownsRosterView::terminateCharacter() {
	clearInfo();
	// The original keeps the other values as well
	Data::TownsCharacter c = _roster[_slot];
	c._name.clear();

	if (saveCharacter(c)) {
		_box->fillArea(7, 6 + _slot, LAST_COLUMN, 6 + _slot);
		printAt(*_box, 18, 4, "roster.terminated");
		waitForKey(&TownsRosterView::selectTermination);
	} else {
		selectTermination();
	}
}

bool TownsRosterView::saveCharacter(const Data::TownsCharacter &character) {
	const Data::TownsCharacter previous = _roster[_slot];
	_roster[_slot] = character;
	if (_roster.save())
		return true;

	_roster[_slot] = previous;
	showDialog(_("Could not save the roster."));
	return false;
}

void TownsRosterView::start() {
	_roster.load();
	sound().playCdTrack(kCdTrackRoster);
	openScreen();
	_box = createBox(5, 28, 630, 390, 77, 23, 11, 15, 13);
	_box->setFontColor(14);
	printAt(*_box, 15, 0, "roster.generate_character");
	_box->setFontColor(11);
	printAt(*_box, 5, 2, "roster.option");
	openMenu();
}

void TownsRosterView::freeResources() {
	delete _popup;
	delete _box;
	_popup = nullptr;
	_box = nullptr;

	_state = kStateNone;
	TownsGameView::freeResources();
}

TownsRosterView::TownsRosterView() : TownsGameView("TownsRoster") {
}

TownsRosterView::~TownsRosterView() {
	TownsRosterView::freeResources();
}

bool TownsRosterView::msgKeypress(const KeypressMessage &msg) {
	int item;

	switch (_state) {
	case kStateMenu:
		item = handleListKey(msg);
		if (item != kListNone) {
			_menuItem = item == kListCanceled ? (int)kMenuMain : item;
			printAt(*_box, 19, 2, MENU_CHOSEN_KEYS[_menuItem]);
			present();
			_state = kStateChosen;
			_nextTime = g_system->getMillis() + CHOSEN_MILLIS;
		}
		break;

	case kStateWaitKey:
		clearInfo();
		(this->*_nextAction)();
		break;

	case kStateSlot:
		handleSlotKey(msg);
		break;

	case kStateAttribute:
		handleAttributeKey(msg);
		break;

	case kStateChoice:
		handleChoiceKey(msg);
		break;

	case kStateName:
		handleNameKey(msg);
		break;

	case kStateConfirmCreate:
		if (msg.keycode == Common::KEYCODE_y) {
			finishCreate();
		} else if (msg.keycode == Common::KEYCODE_n || msg.keycode == Common::KEYCODE_ESCAPE) {
			clearInfo();
			openStep(kStepRace);
		}
		break;

	case kStateTerminate:
		item = handleListKey(msg);
		if (item == kListCanceled) {
			printAt(*_box, 18, 4, "roster.terminate_canceled");
			waitForKey(&TownsRosterView::openMenu);
		} else if (item != kListNone) {
			_slot = item;
			confirmTermination();
		}
		break;

	case kStateConfirmTerminate:
		if (msg.keycode == Common::KEYCODE_y) {
			terminateCharacter();
		} else if (msg.keycode == Common::KEYCODE_n || msg.keycode == Common::KEYCODE_ESCAPE) {
			clearInfo();
			selectTermination();
		}
		break;

	default:
		break;
	}
	return true;
}

bool TownsRosterView::tick() {
	const uint32 now = g_system->getMillis();
	if (_state == kStateChosen && now >= _nextTime) {
		runMenuItem();
	} else if ((_state == kStateSlot || _state == kStateChoice || _state == kStateName) &&
			now >= _nextCursorTime) {
		_nextCursorTime = now + CURSOR_MILLIS;
		drawCursor(*_box);
		present();
	}
	return TownsGameView::tick();
}

} // namespace Views
} // namespace Ultima1
} // namespace Ultima
