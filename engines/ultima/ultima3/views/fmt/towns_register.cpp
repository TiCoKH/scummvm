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

#include "ultima/ultima3/views/fmt/towns_register.h"

#include "common/system.h"
#include "common/translation.h"
#include "common/util.h"
#include "ultima/ultima3/data/towns_world_state.h"
#include "ultima/ultima3/towns_music.h"
#include "ultima/ultima3/ultima3.h"

namespace Ultima {
namespace Ultima3 {
namespace Views {

// Estimates, as the original waits with busy loops
static const uint32 CHOSEN_MILLIS = 200;
static const uint32 CURSOR_MILLIS = 100;

static const int LAST_COLUMN = 77;
static const int LAST_ROW = 23;

static const int STARTING_POINTS = 30;
static const int MIN_ATTRIBUTE = 5;
static const int MAX_ATTRIBUTE = 25;

// Position of the values of a new character
static const int VALUE_COLUMN = 40;
static const int VALUE_END = 67;
static const int ATTRIBUTE_COLUMN = 52;
static const int POINTS_ROW = 5;
static const int FIRST_ROW = 6;
// The typed number is this far behind the start of its prompt
static const int ENTRY_OFFSET = 24;

static const int MESSAGE_COLUMN = 15;
static const int LOOK_COLUMN = 11;
static const int NAMES_COLUMN = 7;
static const int NAMES_ROW = 4;
static const int PROMPT_COLUMN = 31;
static const int MEMBERS_COLUMN = 55;

static const char *const NAME_LETTERS = "ABCDEFGHIJKLMNOPQRST";

static const char *const MENU_KEYS[] = {
	"register_menu.examine_item", "register_menu.create_item", "register_menu.form_item",
	"register_menu.disperse_item", "register_menu.terminate_item",
	"register_menu.main_item", "register_menu.look_item"
};

static const char *const MENU_CHOSEN_KEYS[] = {
	"register_menu.examine", "register_menu.create", "register_menu.form",
	"register_menu.disperse", "register_menu.terminate", "register_menu.main",
	"register_menu.look"
};

static const char *const CREATE_KEYS[] = {
	"create.label_name", "create.label_sex", "create.label_race", "create.label_type",
	"create.label_strength", "create.label_dexterity", "create.label_intelligence",
	"create.label_wisdom"
};

struct ChoiceList {
	const char *_letters;
	const char *_titleKey;
	const char *_itemKeys[6];
	int _itemCount;
	int _titleColumn;
	int _itemColumn;
	int _x;
	int _y;
	int _width;
	int _height;
	int _columns;
};

static const ChoiceList CHOICES[] = {
	{
		// The letter for "other" works, but isn't shown
		"MFO", "create.sex_heading", {
			"create.sex_male", "create.sex_female", nullptr, nullptr, nullptr, nullptr
		}, 2, 4, 6, 210, 300, 214, 52, 25
	}, {
		"HEDBF", "create.race_heading", {
			"create.race_human", "create.race_elf", "create.race_dwarf",
			"create.race_bobbit", "create.race_fuzzy", nullptr
		}, 5, 4, 6, 200, 300, 214, 102, 25
	}, {
		"FCWTPLBDIAR", "create.type_heading", {
			"create.types1", "create.types2", "create.types3",
			"create.types4", "create.types5", "create.types6"
		}, 6, 2, 1, 131, 268, 376, 118, 47
	}
};

static bool isYes(const Graphics::Views::KeypressMessage &msg) {
	return msg.keycode == Common::KEYCODE_y;
}

static bool isNo(const Graphics::Views::KeypressMessage &msg) {
	return msg.keycode == Common::KEYCODE_n || msg.keycode == Common::KEYCODE_ESCAPE;
}

Data::TownsParty &TownsRegister::party() const {
	return *g_engine->_townsParty;
}

void TownsRegister::openMenu() {
	clearPage();
	_box->fillArea(19, 2, 42, 2);
	for (int i = 0; i < ARRAYSIZE(MENU_KEYS); ++i)
		printAt(*_box, 2, 3 + i, MENU_KEYS[i]);

	_state = kStateMenu;
	openList(*_box, 2, 3, 42, "ECFDTML");
	present();
}

void TownsRegister::runMenuItem() {
	switch (_menuItem) {
	case kMenuExamine:
		examineRegister();
		break;
	case kMenuCreate:
		startCreate();
		break;
	case kMenuForm:
		startForm();
		break;
	case kMenuDisperse:
		disperse();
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

void TownsRegister::clearPage() {
	_box->fillArea(0, 3, LAST_COLUMN, LAST_ROW);
}

void TownsRegister::printTitle(const char *key) {
	clearPage();
	_box->setFontColor(14);
	printAt(*_box, 0, 3, key);
	_box->setFontColor(11);
}

void TownsRegister::waitForKey(Action nextAction) {
	showInfo("common.press_space");
	_nextAction = nextAction;
	_state = kStateWaitKey;
	present();
}

void TownsRegister::examineRegister() {
	printTitle("register.title");

	for (int i = 0; i < Data::TOWNS_REGISTER_SIZE; ++i) {
		const Data::TownsCharacter &c = party().character(i);
		const int row = 4 + i;
		// The members of the party are red
		_box->setFontColor(c._isMember ? 12 : 11);
		_box->applyFont();
		_box->setCursor(0, row);
		printNumber(*_box, i + 1, 2);
		_box->printMappedAscii(":");

		if (c.isEmpty()) {
			printAt(*_box, 6, row, "register.empty");
		} else {
			printName(*_box, 6, row, c._name);
			printAt(*_box, 23, row, Data::TownsItems::getSexKey((char)c._sex));
			printAt(*_box, 35, row, Data::TownsItems::getRace((char)c._race)->_nameKey);
			printAt(*_box, 47, row,
				Data::TownsItems::getProfession((char)c._profession)->_nameKey);
			printAt(*_box, 69, row, Data::TownsItems::getStatusKey((char)c._status));
		}
	}
	_box->setFontColor(11);
	waitForKey(&TownsRegister::openMenu);
}

void TownsRegister::startLook() {
	clearPage();
	printAt(*_box, 0, 3, "look_character.title");
	_isLooking = true;
	startEntry(0, 4);
}

void TownsRegister::showCharacter() {
	const Data::TownsCharacter &c = party().character(_slot);
	printAt(*_box, 0, 4, "register.entry");
	if (c.isEmpty()) {
		printAt(*_box, ENTRY_OFFSET, 4, "look_character.no_one_there");
		waitForKey(&TownsRegister::startLook);
		return;
	}

	_box->setCursor(ENTRY_OFFSET, 4);
	printNumber(*_box, _slot + 1, 2);

	printAt(*_box, LOOK_COLUMN, 5, "look_character.label_name");
	_box->printMappedAscii(c._name.c_str());
	printAt(*_box, LOOK_COLUMN, 6, "look_character.label_sex");
	print(*_box, Data::TownsItems::getSexKey((char)c._sex));
	printAt(*_box, LOOK_COLUMN, 7, "look_character.label_race");
	print(*_box, Data::TownsItems::getRace((char)c._race)->_nameKey);
	printAt(*_box, LOOK_COLUMN, 8, "look_character.label_type");
	print(*_box, Data::TownsItems::getProfession((char)c._profession)->_nameKey);
	printAt(*_box, LOOK_COLUMN, 9, "look_character.label_status");
	print(*_box, Data::TownsItems::getStatusKey((char)c._status));
	printAt(*_box, LOOK_COLUMN, 10, "look_character.label_weapon");
	print(*_box, Data::TownsItems::getWeaponKey(c._readyWeapon));
	printAt(*_box, LOOK_COLUMN, 11, "look_character.label_armour");
	print(*_box, Data::TownsItems::getArmourKey(c._readyArmour));

	showValue(12, "look_character.label_strength", c._strength, 2);
	showValue(13, "look_character.label_dexterity", c._dexterity, 2);
	showValue(14, "look_character.label_intelligence", c._intelligence, 2);
	showValue(15, "look_character.label_wisdom", c._wisdom, 2);
	showValue(16, "look_character.label_hit_points", c._hits, 4);
	showValue(17, "look_character.label_experience", c._experience, 4);
	showValue(18, "look_character.label_food", c._food / Data::TOWNS_FOOD_UNIT, 4);
	showValue(19, "look_character.label_gold", c._gold, 4);
	waitForKey(&TownsRegister::startLook);
}

void TownsRegister::showValue(int row, const char *key, int value, int digits) {
	printAt(*_box, LOOK_COLUMN, row, key);
	printNumber(*_box, value, digits);
}

void TownsRegister::startEntry(int column, int row) {
	printAt(*_box, column, row, "register.entry");
	_box->setFontColor(14);
	_box->setCursor(column + ENTRY_OFFSET, row);
	_entry.clear();
	_state = kStateSlot;
	present();
}

void TownsRegister::handleSlotKey(const Graphics::Views::KeypressMessage &msg) {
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
		} else if (msg.ascii != 0) {
			sound().playEffect(Shared::kEffectWhat);
		}
		break;
	}
}

void TownsRegister::enterSlot() {
	const int number = atoi(_entry.c_str());
	eraseCursor(*_box);
	_box->setFontColor(11);

	if (number == 0) {
		openMenu();
	} else if (number > Data::TOWNS_REGISTER_SIZE) {
		if (_isLooking) {
			printAt(*_box, ENTRY_OFFSET, 4, "register.entry_range");
			waitForKey(&TownsRegister::startLook);
		} else {
			printAt(*_box, MESSAGE_COLUMN, 3, "register.entry_range");
			waitForKey(&TownsRegister::startCreate);
		}
	} else {
		_slot = number - 1;
		if (_isLooking)
			showCharacter();
		else
			createCharacter();
	}
}

void TownsRegister::startCreate() {
	clearPage();
	printAt(*_box, 0, 3, "create.title");
	_isLooking = false;
	startEntry(MESSAGE_COLUMN, 3);
}

void TownsRegister::createCharacter() {
	if (!party().character(_slot).isEmpty()) {
		printAt(*_box, MESSAGE_COLUMN, 3, "create.not_empty");
		waitForKey(&TownsRegister::startCreate);
		return;
	}

	printAt(*_box, 14, POINTS_ROW, "create.points");
	for (int i = 0; i < ARRAYSIZE(CREATE_KEYS); ++i)
		printAt(*_box, i < kStepStrength ? 14 : 20, FIRST_ROW + i, CREATE_KEYS[i]);

	_character = Data::TownsCharacter();
	openStep(kStepName);
}

void TownsRegister::openStep(int step) {
	if (step == kStepStrength) {
		// Coming from above starts the attributes again
		if (_step < kStepStrength) {
			_character._strength = _character._dexterity = MIN_ATTRIBUTE;
			_character._intelligence = _character._wisdom = MIN_ATTRIBUTE;
			_points = STARTING_POINTS;
		}
		step = findMissingStep();
	}
	_step = step;

	const int row = FIRST_ROW + step;
	if (step == kStepName) {
		_box->fillArea(VALUE_COLUMN, row, VALUE_END, row);
		_box->setCursor(VALUE_COLUMN, row);
		_entry.clear();
		_state = kStateName;
	} else if (step < kStepStrength) {
		openChoice();
	} else if (step <= kStepWisdom) {
		_state = kStateAttribute;
		drawAttribute(true);
	} else {
		_box->fillArea(MESSAGE_COLUMN, 3, LAST_COLUMN, 3);
		printName(*_box, MESSAGE_COLUMN, 3, _character._name);
		print(*_box, "create.create_question");
		showInfo("create.ok");
		_state = kStateConfirmCreate;
	}
	present();
}

int TownsRegister::findMissingStep() const {
	if (!_character._sex)
		return kStepSex;
	if (!_character._race)
		return kStepRace;
	return _character._profession ? kStepStrength : kStepProfession;
}

void TownsRegister::handleNameKey(const Graphics::Views::KeypressMessage &msg) {
	const int row = FIRST_ROW + kStepName;

	switch (msg.keycode) {
	case Common::KEYCODE_ESCAPE:
		startCreate();
		break;
	case Common::KEYCODE_RETURN:
	case Common::KEYCODE_KP_ENTER:
		eraseCursor(*_box);
		_entry.trim();
		if (_entry.empty()) {
			startCreate();
		} else {
			_character._name = _entry;
			_box->fillArea(VALUE_COLUMN, row, VALUE_END, row);
			printName(*_box, VALUE_COLUMN, row, _character._name);
			openStep(kStepSex);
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

int &TownsRegister::choice() {
	if (_step == kStepSex)
		return _character._sex;
	return _step == kStepRace ? _character._race : _character._profession;
}

const char *TownsRegister::choiceKey() {
	const char letter = (char)choice();
	if (!letter)
		return nullptr;
	if (_step == kStepSex)
		return Data::TownsItems::getSexKey(letter);
	return _step == kStepRace ? Data::TownsItems::getRace(letter)->_nameKey :
		Data::TownsItems::getProfession(letter)->_nameKey;
}

void TownsRegister::openChoice() {
	const ChoiceList &list = CHOICES[_step - kStepSex];
	const int row = FIRST_ROW + _step;

	delete _popup;
	_popup = createBox(list._x, list._y, list._width, list._height, list._columns,
		list._itemCount, 11, 15, 10);
	printAt(*_popup, list._titleColumn, 0, list._titleKey);
	for (int i = 0; i < list._itemCount; ++i)
		printAt(*_popup, list._itemColumn, 1 + i, list._itemKeys[i]);

	_box->fillArea(VALUE_COLUMN, row, VALUE_END, row);
	_box->setCursor(VALUE_COLUMN, row);
	_state = kStateChoice;
}

void TownsRegister::closeChoice() {
	const int row = FIRST_ROW + _step;
	_popup->hide(13);
	_box->fillArea(VALUE_COLUMN, row, VALUE_END, row);
	if (choiceKey())
		printAt(*_box, VALUE_COLUMN, row, choiceKey());
}

void TownsRegister::handleChoiceKey(const Graphics::Views::KeypressMessage &msg) {
	switch (msg.keycode) {
	case Common::KEYCODE_ESCAPE:
		closeChoice();
		startCreate();
		break;
	case Common::KEYCODE_UP:
	case Common::KEYCODE_KP8:
		closeChoice();
		openStep(_step - 1);
		break;
	case Common::KEYCODE_DOWN:
	case Common::KEYCODE_KP2:
		closeChoice();
		openStep(_step + 1);
		break;
	default:
		for (const char *letter = CHOICES[_step - kStepSex]._letters; *letter; ++letter) {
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

int &TownsRegister::attribute() {
	int *const attributes[] = {
		&_character._strength, &_character._dexterity, &_character._intelligence,
		&_character._wisdom
	};
	return *attributes[_step - kStepStrength];
}

void TownsRegister::drawAttribute(bool isActive) {
	_box->setFontColor(isActive ? 14 : 11);
	_box->applyFont();
	_box->setCursor(VALUE_COLUMN, POINTS_ROW);
	printNumber(*_box, _points, 2);
	_box->setCursor(ATTRIBUTE_COLUMN, FIRST_ROW + _step);
	printNumber(*_box, attribute(), 2);
	_box->setFontColor(11);
	present();
}

void TownsRegister::handleAttributeKey(const Graphics::Views::KeypressMessage &msg) {
	int &value = attribute();

	switch (msg.keycode) {
	case Common::KEYCODE_ESCAPE:
		startCreate();
		break;
	case Common::KEYCODE_UP:
	case Common::KEYCODE_KP8:
		drawAttribute(false);
		openStep(_step - 1);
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

void TownsRegister::finishCreate() {
	clearInfo();
	_character.setStartingValues();
	party().setCharacter(_slot, _character);
	if (!party().saveRegister()) {
		party().setCharacter(_slot, Data::TownsCharacter());
		showDialog(_("Could not save the roster."));
		startCreate();
		return;
	}

	_box->fillArea(MESSAGE_COLUMN, 3, LAST_COLUMN, 3);
	printName(*_box, MESSAGE_COLUMN, 3, _character._name);
	print(*_box, "create.created");
	waitForKey(&TownsRegister::startCreate);
}

void TownsRegister::printNames() {
	for (int i = 0; i < Data::TOWNS_REGISTER_SIZE; ++i) {
		_box->applyFont();
		_box->setCursor(1, NAMES_ROW + i);
		printNumber(*_box, i + 1, 2);
		_box->printMappedAscii(":");
		printName(*_box, NAMES_COLUMN, NAMES_ROW + i, party().character(i)._name);
	}
}

void TownsRegister::openNames(State state) {
	_state = state;
	openList(*_box, NAMES_COLUMN, NAMES_ROW, 14, NAME_LETTERS);
	present();
}

void TownsRegister::showPrompt(const char *key) {
	_box->fillArea(PROMPT_COLUMN, 3, LAST_COLUMN, 3);
	printAt(*_box, PROMPT_COLUMN, 3, key);
}

void TownsRegister::startTerminate() {
	printTitle("terminate.title");
	printNames();
	selectTermination();
}

void TownsRegister::selectTermination() {
	showPrompt("terminate.help");
	openNames(kStateTerminate);
}

void TownsRegister::confirmTermination() {
	const Data::TownsCharacter &c = party().character(_slot);
	if (c.isEmpty() || c._isMember) {
		showPrompt(c.isEmpty() ? "terminate.no_one_there" : "terminate.with_a_party");
		waitForKey(&TownsRegister::selectTermination);
		return;
	}

	_box->fillArea(PROMPT_COLUMN, 3, LAST_COLUMN, 3);
	printName(*_box, PROMPT_COLUMN, 3, c._name);
	print(*_box, "terminate.question");
	showInfo("terminate.ok");
	_state = kStateConfirmTerminate;
	present();
}

void TownsRegister::terminateCharacter() {
	const Data::TownsCharacter previous = party().character(_slot);
	clearInfo();
	party().setCharacter(_slot, Data::TownsCharacter());
	if (!party().saveRegister()) {
		party().setCharacter(_slot, previous);
		showDialog(_("Could not save the roster."));
		selectTermination();
		return;
	}

	_box->fillArea(NAMES_COLUMN, NAMES_ROW + _slot, LAST_COLUMN, NAMES_ROW + _slot);
	showPrompt("terminate.terminated");
	waitForKey(&TownsRegister::selectTermination);
}

void TownsRegister::startForm() {
	printTitle("form.title");
	if (party().isFormed()) {
		showPrompt("form.party_in_use");
		waitForKey(&TownsRegister::openMenu);
		return;
	}

	_slotCount = 0;
	printNames();
	selectMember();
}

void TownsRegister::selectMember() {
	showPrompt("form.help");
	openNames(kStateForm);
}

void TownsRegister::addMember(int slot) {
	const Data::TownsCharacter &c = party().character(slot);
	for (int i = 0; i < _slotCount; ++i) {
		if (_slots[i] == slot) {
			showPrompt("form.already_selected");
			waitForKey(&TownsRegister::selectMember);
			return;
		}
	}
	if (c.isEmpty()) {
		showPrompt("form.no_one_there");
		waitForKey(&TownsRegister::selectMember);
		return;
	}

	_box->applyFont();
	_box->setCursor(MEMBERS_COLUMN, NAMES_ROW + _slotCount);
	_slots[_slotCount++] = slot;
	printNumber(*_box, _slotCount, 2);
	_box->printMappedAscii(":");
	_box->printMappedAscii(c._name.c_str());
	if (_slotCount < Data::TOWNS_PARTY_SIZE) {
		selectMember();
		return;
	}

	bool isAnyAlive = false;
	for (int member : _slots)
		isAnyAlive = isAnyAlive || party().character(member).isAlive();
	if (!isAnyAlive) {
		showPrompt("form.no_active_players");
		waitForKey(&TownsRegister::startForm);
		return;
	}

	_box->fillArea(0, 3, MEMBERS_COLUMN - 1, LAST_ROW);
	showPrompt("form.ok");
	showInfo("ask.yes_or_no");
	_state = kStateConfirmForm;
	present();
}

void TownsRegister::finishForm() {
	const Data::TownsParty previous = party();
	Data::TownsWorldState world;
	clearInfo();
	if (!world.create()) {
		showDialog(_("Could not load the FM Towns map."));
		openMenu();
		return;
	}

	// The world first, so that there is no party without it
	party().form(_slots);
	if (!world.save() || !party().saveRegister() || !party().saveParty()) {
		party() = previous;
		showDialog(_("Could not save the party."));
		openMenu();
		return;
	}

	printAt(*_box, 0, 4, "form.formed");
	waitForKey(&TownsRegister::openMenu);
}

void TownsRegister::disperse() {
	printTitle("disperse.title");
	if (!party().isFormed()) {
		printAt(*_box, 0, 4, "disperse.no_party");
		waitForKey(&TownsRegister::openMenu);
		return;
	}

	const Data::TownsParty previous = party();
	party().disperse();
	if (!party().saveRegister() || !party().saveParty()) {
		party() = previous;
		showDialog(_("Could not save the party."));
		openMenu();
		return;
	}

	_box->fillArea(0, 3, LAST_COLUMN, 3);
	printAt(*_box, 0, 3, "disperse.dispersed");
	waitForKey(&TownsRegister::openMenu);
}

void TownsRegister::start() {
	party().load();
	sound().playCdTrack(kCdTrackRoster);
	openScreen();
	_box = createBox(5, 28, 630, 390, 77, 23, 11, 15, 13);
	_box->setFontColor(14);
	printAt(*_box, 19, 0, "register.header");
	_box->setFontColor(11);
	printAt(*_box, 5, 2, "register.option");
	openMenu();
}

void TownsRegister::freeResources() {
	delete _popup;
	delete _box;
	_popup = nullptr;
	_box = nullptr;

	_state = kStateNone;
	TownsView::freeResources();
}

TownsRegister::TownsRegister() : Shared::TownsView("TownsRegister") {
}

TownsRegister::~TownsRegister() {
	TownsRegister::freeResources();
}

bool TownsRegister::msgKeypress(const Graphics::Views::KeypressMessage &msg) {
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

	case kStateName:
		handleNameKey(msg);
		break;

	case kStateChoice:
		handleChoiceKey(msg);
		break;

	case kStateAttribute:
		handleAttributeKey(msg);
		break;

	case kStateConfirmCreate:
		if (isYes(msg)) {
			finishCreate();
		} else if (isNo(msg)) {
			clearInfo();
			openStep(kStepWisdom);
		}
		break;

	case kStateTerminate:
		item = handleListKey(msg);
		if (item == kListCanceled) {
			showPrompt("terminate.canceled");
			waitForKey(&TownsRegister::openMenu);
		} else if (item != kListNone) {
			_slot = item;
			confirmTermination();
		}
		break;

	case kStateConfirmTerminate:
		if (isYes(msg)) {
			terminateCharacter();
		} else if (isNo(msg)) {
			clearInfo();
			selectTermination();
		}
		break;

	case kStateForm:
		item = handleListKey(msg);
		if (item == kListCanceled) {
			showPrompt("form.canceled");
			waitForKey(&TownsRegister::openMenu);
		} else if (item != kListNone) {
			addMember(item);
		}
		break;

	case kStateConfirmForm:
		if (isYes(msg)) {
			finishForm();
		} else if (isNo(msg)) {
			clearInfo();
			showPrompt("form.canceled_end");
			waitForKey(&TownsRegister::openMenu);
		}
		break;

	default:
		break;
	}
	return true;
}

bool TownsRegister::tick() {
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
} // namespace Ultima3
} // namespace Ultima
