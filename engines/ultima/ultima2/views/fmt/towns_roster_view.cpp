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

#include "ultima/ultima2/views/fmt/towns_roster_view.h"

#include "common/system.h"
#include "common/translation.h"
#include "common/util.h"
#include "ultima/ultima2/towns_music.h"

namespace Ultima {
namespace Ultima2 {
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
static const int VALUE_END = 67;
static const int ATTRIBUTE_COLUMN = 52;
static const int POINTS_ROW = 5;
static const int FIRST_ROW = 6;
static const int NAME_ROW = FIRST_ROW + 9;
// The typed number is this far behind the start of its prompt
static const int ENTRY_OFFSET = 23;

static const int MESSAGE_COLUMN = 15;
static const int LOOK_COLUMN = 11;
static const int TERMINATE_COLUMN = 31;

static const char *const MENU_KEYS[] = {
	"create_menu.examine_item", "create_menu.create_item",
	"create_menu.terminate_item", "create_menu.main_item", "create_menu.look_item"
};

static const char *const MENU_CHOSEN_KEYS[] = {
	"create_menu.examine", "create_menu.create", "create_menu.terminate",
	"create_menu.main", "create_menu.look"
};

static const char *const CREATE_KEYS[] = {
	"create.points_strength", "create.points_agility", "create.points_stamina",
	"create.points_charisma", "create.points_wisdom", "create.points_intelligence",
	"create.label_race", "create.label_sex", "create.label_type", "create.label_name"
};

struct ChoiceList {
	const char *_letters;
	const Data::TownsBonus *(*_find)(char letter);
	const char *_titleKey;
	const char *_itemKeys[4];
	int _itemCount;
	int _itemColumn;
	int _height;
};

// The original accepts O for the sex, but then asks for it again
static const ChoiceList CHOICES[] = {
	{
		"HEDB", Data::TownsItems::getRace, "create.race_heading", {
			"create.h_uman", "create.e_lf", "create.d_warf", "create.b_obbit"
		}, 4, 6, 96
	}, {
		"MF", Data::TownsItems::getSex, "create.sex_heading", {
			"create.m_ale", "create.f_emale", nullptr, nullptr
		}, 2, 6, 64
	}, {
		"FCWT", Data::TownsItems::getClass, "create.type_heading", {
			"create.f_ighter", "create.c_leric", "create.w_izard", "create.t_hief"
		}, 4, 5, 96
	}
};

void TownsRosterView::openMenu() {
	clearPage();
	_box->fillArea(19, 2, 42, 2);
	for (int i = 0; i < ARRAYSIZE(MENU_KEYS); ++i)
		printAt(*_box, 2, 3 + i, MENU_KEYS[i]);

	_state = kStateMenu;
	openList(*_box, 2, 3, 46, "ECTML");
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
	showInfo("create.press_space");
	_nextAction = nextAction;
	_state = kStateWaitKey;
	present();
}

void TownsRosterView::examineRegister() {
	clearPage();
	_box->setFontColor(14);
	printAt(*_box, 2, 3, "create.register");
	_box->setFontColor(11);

	for (int i = 0; i < Data::TOWNS_ROSTER_SIZE; ++i) {
		const Data::TownsCharacter &c = _roster[i];
		const int row = 4 + i;
		_box->applyFont();
		_box->setCursor(1, row);
		printNumber(*_box, i + 1, 2);
		_box->printMappedAscii(":");

		if (c.isEmpty()) {
			printAt(*_box, 8, row, "create.empty");
		} else {
			printName(*_box, 8, row, c._name);
			printAt(*_box, 24, row, Data::TownsItems::getSex(c._sex)->_nameKey);
			printAt(*_box, 36, row, Data::TownsItems::getRace(c._race)->_nameKey);
			printAt(*_box, 48, row, Data::TownsItems::getClass(c._class)->_nameKey);
		}
	}
	waitForKey(&TownsRosterView::openMenu);
}

void TownsRosterView::startLook() {
	clearPage();
	printAt(*_box, 1, 3, "create.look");
	_looking = true;
	startEntry(1, 4);
}

void TownsRosterView::showCharacter() {
	const Data::TownsCharacter &c = _roster[_slot];
	printAt(*_box, 1, 4, "create.entry");
	if (c.isEmpty()) {
		printAt(*_box, 25, 4, "create.look_no_one_there");
		waitForKey(&TownsRosterView::startLook);
		return;
	}

	_box->setCursor(25, 4);
	printNumber(*_box, _slot + 1, 2);

	printAt(*_box, LOOK_COLUMN, 5, "create.label_name");
	_box->printMappedAscii(c._name.c_str());
	printAt(*_box, LOOK_COLUMN, 6, "create.label_type");
	print(*_box, Data::TownsItems::getClass(c._class)->_nameKey);
	printAt(*_box, LOOK_COLUMN, 7, "create.label_sex");
	print(*_box, Data::TownsItems::getSex(c._sex)->_nameKey);
	printAt(*_box, LOOK_COLUMN, 8, "create.label_race");
	print(*_box, Data::TownsItems::getRace(c._race)->_nameKey);

	printAt(*_box, LOOK_COLUMN, 10, "create.label_weapon");
	print(*_box, Data::TownsItems::getWeaponKey(c._readyWeapon));
	printAt(*_box, LOOK_COLUMN, 11, "create.label_armour");
	print(*_box, Data::TownsItems::getArmourKey(c._readyArmour));

	showValue(12, "create.label_strength", c._strength);
	showValue(13, "create.label_agility", c._agility);
	showValue(14, "create.label_stamina", c._stamina);
	showValue(15, "create.label_charisma", c._charisma);
	showValue(16, "create.label_wisdom", c._wisdom);
	showValue(17, "create.label_intelligence", c._intelligence);
	showValue(18, "create.label_hit_points", c._hits);
	showValue(19, "create.label_experience", c._experience);
	showValue(20, "create.label_food", c._food / Data::TOWNS_FOOD_UNIT);
	showValue(21, "create.label_gold", c._gold);
	waitForKey(&TownsRosterView::startLook);
}

void TownsRosterView::showValue(int row, const char *key, int value) {
	printAt(*_box, LOOK_COLUMN, row, key);
	printNumber(*_box, value, 4);
}

void TownsRosterView::startEntry(int column, int row) {
	printAt(*_box, column, row, "create.entry");
	_box->setFontColor(14);
	_box->setCursor(column + ENTRY_OFFSET, row);
	_entry.clear();
	_state = kStateSlot;
	present();
}

void TownsRosterView::handleSlotKey(const Graphics::Views::KeypressMessage &msg) {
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
		eraseCharacter(*_box);
		break;
	default:
		if (Common::isDigit(msg.ascii)) {
			typeCharacter(*_box, (char)msg.ascii);
			if (_entry.size() == 2)
				enterSlot();
		}
		break;
	}
}

void TownsRosterView::enterSlot() {
	const int number = atoi(_entry.c_str());
	eraseCursor(*_box);
	_box->setFontColor(11);

	if (number == 0) {
		openMenu();
	} else if (number > Data::TOWNS_ROSTER_SIZE) {
		if (_looking) {
			printAt(*_box, 24, 4, "create.entry_invalid");
			waitForKey(&TownsRosterView::startLook);
		} else {
			printAt(*_box, MESSAGE_COLUMN, 3, "create.entry_invalid");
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
	printAt(*_box, 1, 3, "create.create");
	_looking = false;
	startEntry(16, 3);
}

void TownsRosterView::createCharacter() {
	if (!_roster[_slot].isEmpty()) {
		printAt(*_box, MESSAGE_COLUMN, 3, "create.not_empty");
		waitForKey(&TownsRosterView::startCreate);
		return;
	}

	printAt(*_box, 14, POINTS_ROW, "create.points");
	for (int i = 0; i < ARRAYSIZE(CREATE_KEYS); ++i)
		printAt(*_box, i < kStepRace ? 20 : 14, FIRST_ROW + i, CREATE_KEYS[i]);

	_character = Data::TownsCharacter();
	for (int i = 0; i <= kStepIntelligence; ++i)
		attribute(i) = MIN_ATTRIBUTE;
	_points = STARTING_POINTS;
	openStep(0);
}

void TownsRosterView::openStep(int step) {
	if (step == kStepConfirm)
		step = findMissingStep();
	_step = step;

	if (step <= kStepIntelligence) {
		_state = kStateAttribute;
		drawAttribute(true);
	} else if (step <= kStepClass) {
		openChoice();
	} else if (step == kStepName) {
		_box->fillArea(VALUE_COLUMN, NAME_ROW, VALUE_END, NAME_ROW);
		_box->setCursor(VALUE_COLUMN, NAME_ROW);
		_entry.clear();
		_state = kStateName;
	} else {
		_box->fillArea(MESSAGE_COLUMN, 3, LAST_COLUMN, 3);
		printName(*_box, MESSAGE_COLUMN, 3, _character._name);
		print(*_box, "create.create_question");
		showInfo("create.ok");
		_state = kStateConfirmCreate;
	}
	present();
}

int TownsRosterView::findMissingStep() const {
	if (!_character._sex)
		return kStepSex;
	if (!_character._race)
		return kStepRace;
	if (!_character._class)
		return kStepClass;
	return _character._name.empty() ? kStepName : kStepConfirm;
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

void TownsRosterView::handleAttributeKey(const Graphics::Views::KeypressMessage &msg) {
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

	_box->fillArea(VALUE_COLUMN, FIRST_ROW + _step, VALUE_END, FIRST_ROW + _step);
	_box->setCursor(VALUE_COLUMN, FIRST_ROW + _step);
	_state = kStateChoice;
}

void TownsRosterView::closeChoice() {
	_popup->hide(13);
	_box->fillArea(VALUE_COLUMN, FIRST_ROW + _step, VALUE_END, FIRST_ROW + _step);
	if (choice()) {
		printAt(*_box, VALUE_COLUMN, FIRST_ROW + _step,
			CHOICES[_step - kStepRace]._find(choice())->_nameKey);
	}
}

void TownsRosterView::handleChoiceKey(const Graphics::Views::KeypressMessage &msg) {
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
		// The class has to be chosen
		if (_step != kStepClass) {
			closeChoice();
			openStep(_step + 1);
		}
		break;
	default:
		for (const char *letter = CHOICES[_step - kStepRace]._letters; *letter; ++letter) {
			if (msg.keycode == Common::KEYCODE_a + *letter - 'A') {
				choice() = *letter;
				closeChoice();
				openStep(_step + 1);
				break;
			}
		}
		break;
	}
}

void TownsRosterView::handleNameKey(const Graphics::Views::KeypressMessage &msg) {
	switch (msg.keycode) {
	case Common::KEYCODE_ESCAPE:
		startCreate();
		break;
	case Common::KEYCODE_RETURN:
	case Common::KEYCODE_KP_ENTER:
		eraseCursor(*_box);
		if (_entry.empty()) {
			startCreate();
		} else {
			_entry.trim();
			_character._name = _entry;
			_box->fillArea(VALUE_COLUMN, NAME_ROW, VALUE_END, NAME_ROW);
			printName(*_box, VALUE_COLUMN, NAME_ROW, _character._name);
			openStep(kStepConfirm);
		}
		break;
	case Common::KEYCODE_BACKSPACE:
	case Common::KEYCODE_LEFT:
		eraseCharacter(*_box);
		break;
	default:
		// The font has only capital letters for names
		if (_entry.size() < (uint)Data::TOWNS_NAME_LENGTH &&
				(Common::isAlnum(msg.ascii) || msg.ascii == ' '))
			typeCharacter(*_box, (char)toupper(msg.ascii));
		break;
	}
}

void TownsRosterView::finishCreate() {
	clearInfo();
	_character.setStartingValues();
	for (int i = 0; i <= kStepIntelligence; ++i) {
		_box->applyFont();
		_box->setCursor(ATTRIBUTE_COLUMN, FIRST_ROW + i);
		printNumber(*_box, attribute(i), 2);
	}

	// The worlds first, so that nobody is in the roster without them
	Data::TownsWorldState worlds;
	worlds.reset();
	if (!worlds.save(_slot)) {
		showDialog(_("Could not save the worlds."));
		startCreate();
	} else if (saveCharacter(_character)) {
		_box->fillArea(MESSAGE_COLUMN, 3, LAST_COLUMN, 3);
		printName(*_box, MESSAGE_COLUMN, 3, _character._name);
		print(*_box, "create.created");
		waitForKey(&TownsRosterView::startCreate);
	} else {
		startCreate();
	}
}

void TownsRosterView::startTerminate() {
	clearPage();
	_box->setFontColor(14);
	printAt(*_box, 2, 3, "create.terminate");
	_box->setFontColor(11);

	for (int i = 0; i < Data::TOWNS_ROSTER_SIZE; ++i) {
		_box->applyFont();
		_box->setCursor(1, 4 + i);
		printNumber(*_box, i + 1, 2);
		_box->printMappedAscii(":");
		printName(*_box, 7, 4 + i, _roster[i]._name);
	}
	selectTermination();
}

void TownsRosterView::selectTermination() {
	showTerminatePrompt("create.select_with_arrows");
	_state = kStateTerminate;
	openList(*_box, 7, 4, 14, "ABCD");
	present();
}

void TownsRosterView::confirmTermination() {
	if (_roster[_slot].isEmpty()) {
		showTerminatePrompt("create.no_one_there");
		waitForKey(&TownsRosterView::selectTermination);
		return;
	}

	_box->fillArea(TERMINATE_COLUMN, 3, LAST_COLUMN, 3);
	printName(*_box, TERMINATE_COLUMN, 3, _roster[_slot]._name);
	print(*_box, "create.terminate_question");
	showInfo("create.ok");
	_state = kStateConfirmTerminate;
	present();
}

void TownsRosterView::terminateCharacter() {
	clearInfo();
	if (saveCharacter(Data::TownsCharacter())) {
		_box->fillArea(7, 4 + _slot, LAST_COLUMN, 4 + _slot);
		showTerminatePrompt("create.terminated");
		waitForKey(&TownsRosterView::selectTermination);
	} else {
		selectTermination();
	}
}

void TownsRosterView::showTerminatePrompt(const char *key) {
	_box->fillArea(TERMINATE_COLUMN, 3, LAST_COLUMN, 3);
	printAt(*_box, TERMINATE_COLUMN, 3, key);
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
	printAt(*_box, 18, 0, "create.menu");
	_box->setFontColor(11);
	printAt(*_box, 5, 2, "create.option");
	openMenu();
}

void TownsRosterView::freeResources() {
	delete _popup;
	delete _box;
	_popup = nullptr;
	_box = nullptr;

	_state = kStateNone;
	TownsView::freeResources();
}

TownsRosterView::TownsRosterView() : Shared::TownsView("TownsRoster") {
}

TownsRosterView::~TownsRosterView() {
	TownsRosterView::freeResources();
}

bool TownsRosterView::msgKeypress(const Graphics::Views::KeypressMessage &msg) {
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
			showTerminatePrompt("create.canceled");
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
	return TownsView::tick();
}

} // namespace Views
} // namespace Ultima2
} // namespace Ultima
