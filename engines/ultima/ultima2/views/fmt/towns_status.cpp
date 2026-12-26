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

#include "common/system.h"
#include "common/util.h"
#include "ultima/shared/fmt/towns_screen.h"
#include "ultima/ultima2/towns_music.h"

namespace Ultima {
namespace Ultima2 {
namespace Views {

using Data::TownsDungeon;
using Data::TownsItems;

// The part of the screen that has the map, on both pages
static const int FIELD[] = { 11, 48, 360, 397 };
static const int FIELD_1[] = { 64, 96, 415, 447 };

static const int MAP_X = 26;
static const int MAP_Y = 63;
static const int LEVEL_X = 50;
static const int LEVEL_Y = 87;
static const byte PLAYER_COLOR = 7;
static const byte OTHER_PLAYER_COLOR = 2;	// Only in a world or place
static const uint32 BLINK_MILLIS = 300;		// Estimate

static const int DUNGEON_MAPS = 10;
static const int CHEAT_LEVEL_POS = 5;		// In both directions
static const int DIALOGS_PER_PLACE = 5;

static const uint WORD_LENGTH = 9;
static const int SHAZAM_MAX_HITS = 1000;

static const int ZTATS_COLUMNS = 38;
static const int ZTATS_ROWS = 18;
static const int ZTATS_LIST_ROW = 4;
static const int ZTATS_LAST_LIST_ROW = 13;

/** Words that only get an answer */
struct Reply {
	const char *_word;
	const char *_key;
};

static const Reply REPLIES[] = {
	{ "EVOCARE", "yell.you_are_playing_ultima2" },
	{ "ULTIMA", "yell.king_of_rpg" },
	{ "HOHOHO", "yell.happy" },
	{ "ZZZ", "yell.are_you_sleepy" },
	{ "IOLO", "yell.my_old_freind" },
	{ "TOWNS", "yell.your_freind" },
	{ "BRITISH", "yell.maybe_with_you_always" }
};

// The original has no names for the last two and shows those of two effects
static const char *const TUNE_NAMES[] = {
	"Theme of Sosaria", "What's a fantastic fountain!", "In a deep dungeon",
	"Fight!Fight!Fight!", "Severe conflict", "Dark field", "Lord British",
	"Amem", "YASURAGI", "Voyger"
};

// In the order of TownsEffect
static const char *const EFFECT_NAMES[Shared::kEffectCount] = {
	"BUMP", "WHAT?", "SWELL", "FUZZ!", "FIRE!", "CAST!", "SWORD", "MONSTER",
	"HIT!!", "DOOR", "SPELL", "WHIRL", "WIND", "PUNCH"
};

void TownsOverworld::viewMap() {
	Data::TownsCharacter &c = player();
	const int mode = c.getCheatMode();
	int &helms = c._items[Data::TITEM_HELM];

	if (helms <= 0 && mode != Data::TCHEAT_DUNGEON_MASTER) {
		message("command.view");
		sound().playEffect(Shared::kEffectBump);
		message("command.no_helm");
		return;
	}
	if (mode != Data::TCHEAT_DUNGEON_MASTER && mode != Data::TCHEAT_ULTIMA_MASTER)
		--helms;

	message("command.view_of_helm");
	if (_dungeon.isActive()) {
		byte tiles[TownsDungeon::kSize * TownsDungeon::kSize];
		for (int i = 0; i < ARRAYSIZE(tiles); ++i)
			tiles[i] = _dungeon.square(i % TownsDungeon::kSize, i / TownsDungeon::kSize)._tile;
		showLevel(tiles, Common::Point(_dungeon.x(), _dungeon.y()), nullptr);
		return;
	}

	sound().playEffect(Shared::kEffectSwell);
	_overview.drawMap(_map);
	_overviewPos = Common::Point(MAP_X, MAP_Y);
	_overviewCell = Gfx::TownsOverview::kCellSize;
	_overviewPlayer = Common::Point(c._x, c._y);
	openOverview(nullptr);
}

void TownsOverworld::showLevel(const byte *tiles, const Common::Point &pos, Action nextAction) {
	_overview.drawLevel(tiles);
	_overviewPos = Common::Point(LEVEL_X, LEVEL_Y);
	_overviewCell = Gfx::TownsOverview::kSquareSize;
	_overviewPlayer = pos;
	openOverview(nextAction);
}

void TownsOverworld::openOverview(Action nextAction) {
	clearField();
	showInfo("dungeon.push_space");
	_nextAction = nextAction;
	_state = kStateOverview;
	drawOverview();
}

void TownsOverworld::drawOverview() {
	const Common::Array<byte> &pixels = _overview.pixels();
	screen().putPixelBlock(&pixels[0], pixels.size(), _overviewPos.x, _overviewPos.y,
		_overview.size(), _overview.size(), 8);

	const bool isLevel = _overviewCell == Gfx::TownsOverview::kSquareSize;
	const bool isMarked = g_system->getMillis() / BLINK_MILLIS % 2 == 0;
	if (isLevel && !isMarked)
		return;
	const int x = _overviewPos.x + _overviewPlayer.x * _overviewCell;
	const int y = _overviewPos.y + _overviewPlayer.y * _overviewCell;
	screen().drawColoredRectangle(x, y, x + _overviewCell - 1, y + _overviewCell - 1,
		isMarked ? PLAYER_COLOR : OTHER_PLAYER_COLOR);
}

void TownsOverworld::handleOverviewKey(const KeypressMessage &msg) {
	if (msg.ascii == 0)
		return;
	clearInfo();
	clearField();
	runAction(msg.keycode == Common::KEYCODE_ESCAPE ? nullptr : _nextAction);
}

void TownsOverworld::clearField() {
	Shared::TownsScreen &scr = screen();
	scr.drawColoredRectangle(FIELD[0], FIELD[1], FIELD[2], FIELD[3], 0);
	scr.setWritePage(1);
	scr.drawColoredRectangle(FIELD_1[0], FIELD_1[1], FIELD_1[2], FIELD_1[3], 0);
	scr.setWritePage(0);
}

bool TownsOverworld::isFieldCovered() const {
	return _state == kStateDead || _state == kStateOverview || _state == kStateZtats;
}

void TownsOverworld::openYell() {
	message("yell.yell");
	printText("yell.word");
	_entry.clear();
	_state = kStateYell;
}

void TownsOverworld::handleYellKey(const KeypressMessage &msg) {
	switch (msg.keycode) {
	case Common::KEYCODE_ESCAPE:
		_entry.clear();
		break;
	case Common::KEYCODE_RETURN:
	case Common::KEYCODE_KP_ENTER:
		break;
	case Common::KEYCODE_BACKSPACE:
		eraseCharacter(*_messageBox);
		return;
	default:
		if (msg.ascii == ' ' || (msg.ascii < 0x80 && Common::isAlnum(msg.ascii))) {
			if (_entry.size() < WORD_LENGTH)
				typeCharacter(*_messageBox, (char)toupper(msg.ascii));
		} else if (msg.ascii != 0) {
			sound().playEffect(Shared::kEffectWhat);
		}
		return;
	}

	eraseCursor(*_messageBox);
	runAction(&TownsOverworld::yellWord);
}

void TownsOverworld::yellWord() {
	if (_entry.empty()) {
		message("yell.pass");
		return;
	}
	_messageBox->advanceLine();

	// Only the first word counts
	Common::String word = _entry;
	word.trim();
	const size_t end = word.findFirstOf(' ');
	if (end != Common::String::npos)
		word = word.substr(0, end);

	for (const Reply &reply : REPLIES) {
		if (word == reply._word) {
			if (&reply == REPLIES)
				sound().playEffect(Shared::kEffectFuzz);
			message(reply._key);
			return;
		}
	}
	if (!yellCheat(word) && !yellSoundWord(word))
		message("yell.no_effect");
}

bool TownsOverworld::yellCheat(const Common::String &word) {
	Data::TownsCharacter &c = player();
	const int mode = c.getCheatMode();

	if (word == "SHAZAM") {
		message("yell.shazam");
		if (c._hits < SHAZAM_MAX_HITS)
			c._hits += mode == Data::TCHEAT_NONE ? 10 : 100;
	} else if (word == "KYONKYON") {
		message("yell.kyon2");
		if (mode != Data::TCHEAT_NONE) {
			c.refill();
			c._cheatMode = Data::TCHEAT_ULTIMA_MASTER;
		}
	} else if (word == "RIE") {
		message("yell.my_heart");
		c._cheatMode = Data::TCHEAT_NONE;
	} else if (word == "MODE") {
		static const char *const MODE_KEYS[] = {
			nullptr, "yell.zombie", "yell.dungeon_master", "yell.ultima_master", "yell.richman"
		};
		message("yell.mode_english");
		if (mode != Data::TCHEAT_NONE)
			message(MODE_KEYS[mode]);
		_messageBox->advanceLine();
	} else if (mode == Data::TCHEAT_NONE) {
		return false;
	} else if (word == "UTMASTER" && (mode == Data::TCHEAT_DUNGEON_MASTER ||
			mode == Data::TCHEAT_ULTIMA_MASTER)) {
		c.refill();
		c._cheatMode = Data::TCHEAT_DUNGEON_MASTER;
	} else if (word == "ZOMBIE" && mode == Data::TCHEAT_ZOMBIE) {
		c.refill();
		message("yell.thank_you");
	} else if (word == "GOLD") {
		c._gold = 9999;
		c._food = 9999 * Data::TOWNS_FOOD_UNIT;
		message("yell.money");
	} else if (word == "VALLIST") {
		_cheatPage = 0;
		showPosition();
	} else if (word == "DUNGEON") {
		_cheatPage = 0;
		showNextLevel();
	} else if (word == "TALK") {
		_cheatPage = 0;
		showNextDialog();
	} else {
		return false;
	}
	return true;
}

bool TownsOverworld::yellSoundWord(const Common::String &word) {
	if (word == "VOLUME" || word == "VOL") {
		sound().cycleMode();
		message("volume.volume");
		message(sound().isMusicOn() ? "volume.bgm_on" : "volume.bgm_off");
		message(sound().areEffectsOn() ? "volume.se_on" : "volume.se_off");
	} else if (word == "MUSIC") {
		message("cheat.music_test");
		askTune();
	} else if (word == "SOUND") {
		message("cheat.se_test");
		askEffect();
	} else {
		return false;
	}
	return true;
}

void TownsOverworld::askTune() {
	message("cheat.select_1_12");
	askNumber(2, &TownsOverworld::testTune);
}

void TownsOverworld::testTune() {
	if (_number == 0)
		return;
	if (_number > Shared::TownsSound::kTuneCount) {
		sound().playEffect(Shared::kEffectWhat);
		askTune();
		return;
	}

	const int tune = _number - 1;
	if (tune < ARRAYSIZE(TUNE_NAMES)) {
		_messageBox->applyFont();
		_messageBox->printSjis(TUNE_NAMES[tune]);
		_messageBox->advanceLine();
	}
	sound().playTune(tune);
}

void TownsOverworld::askEffect() {
	message("cheat.select_1_14");
	askNumber(2, &TownsOverworld::testEffect);
}

void TownsOverworld::testEffect() {
	if (_number == 0)
		return;
	if (_number > Shared::kEffectCount) {
		sound().playEffect(Shared::kEffectWhat);
		askEffect();
		return;
	}
	_messageBox->applyFont();
	_messageBox->printMappedAscii(EFFECT_NAMES[_number - 1]);
	_messageBox->advanceLine();
	sound().playEffect(_number - 1);
}

void TownsOverworld::printValue(const char *label, int value) {
	_messageBox->applyFont();
	_messageBox->printSjis(label);
	printNumber(*_messageBox, value, 2);
	_messageBox->advanceLine();
}

void TownsOverworld::showPosition() {
	// In the order of TownsMapKind
	static const char *const MAP_KINDS[] = {
		"MAPTYPE = OUTSIDE", "MAPTYPE = VILLAGE", "MAPTYPE = TOWN",
		"MAPTYPE = CASTLE", "MAPTYPE = TOWER", "MAPTYPE = DUNGEON"
	};
	const Data::TownsCharacter &c = player();

	switch (_cheatPage++) {
	case 0:
		printValue("WORLD = ", c._gatePhase);
		printValue("ERA = ", c._world);
		_messageBox->printSjis(MAP_KINDS[c._mapKind]);
		_messageBox->advanceLine();
		waitForKey(&TownsOverworld::showPosition);
		break;
	case 1:
		printValue("PLAYER_X = ", c._x);
		printValue("PLAYER_Y = ", c._y);
		printValue("DUNGEON_X = ", c._dungeonX);
		printValue("DUNGEON_Y = ", c._dungeonY);
		waitForKey(&TownsOverworld::showPosition);
		break;
	default:
		printValue("GATE X=", c._gateX);
		printValue("GATE Y=", c._gateY);
		printValue("MAP X=", c._worldX);
		printValue("MAP Y=", c._worldY);
		break;
	}
}

void TownsOverworld::showNextLevel() {
	if (_cheatPage >= DUNGEON_MAPS * TownsDungeon::kLevels)
		return;

	const int map = Data::TownsMap::kFirstDungeonMap + _cheatPage / TownsDungeon::kLevels;
	const int level = _cheatPage % TownsDungeon::kLevels;
	++_cheatPage;

	_messageBox->applyFont();
	_messageBox->printSjis("MAP:");
	printNumber(*_messageBox, map, 2);
	printValue("  LEV:", level + 1);
	showLevel(_map.getDungeonMap(map) + level * TownsDungeon::kSize * TownsDungeon::kSize,
		Common::Point(CHEAT_LEVEL_POS, CHEAT_LEVEL_POS), &TownsOverworld::showNextLevel);
}

void TownsOverworld::showNextDialog() {
	static const Data::TownsMapKind KINDS[] = {
		Data::TMAP_VILLAGE, Data::TMAP_TOWNE, Data::TMAP_CASTLE
	};
	const int DIALOGS_PER_KIND = Data::TOWNS_WORLD_COUNT * DIALOGS_PER_PLACE;

	while (_cheatPage < ARRAYSIZE(KINDS) * DIALOGS_PER_KIND) {
		const int number = _cheatPage % DIALOGS_PER_PLACE + 1;
		const Data::TownsPlace *place = Data::TownsWorld::getPlace(
			_cheatPage / DIALOGS_PER_PLACE % Data::TOWNS_WORLD_COUNT,
			KINDS[_cheatPage / DIALOGS_PER_KIND]);
		++_cheatPage;
		if (!place || !place->_dialogKey)
			continue;

		const Common::String key = Common::String::format("%s_%d", place->_dialogKey, number);
		if (!hasText(key.c_str()))
			continue;
		if (number == 1)
			message(place->_nameKey);
		message(key.c_str());
		waitForKey(&TownsOverworld::showNextDialog);
		return;
	}
}

void TownsOverworld::openZtats() {
	// Between the squares of the title
	static const char SQUARES[] = "\x81\xa1\x81\xa1\x81\xa1";

	message("ztats.command");
	message("ztats.title");
	clearField();
	delete _ztatsBox;
	_ztatsBox = createBox(26, 63, 320, 320, ZTATS_COLUMNS, ZTATS_ROWS, 15, 15, 10);

	_ztatsBox->setCursor(2, 0);
	_ztatsBox->setFontColor(13);
	_ztatsBox->applyFont();
	_ztatsBox->printSjis("  ");
	_ztatsBox->printSjis(SQUARES);
	_ztatsBox->setFontColor(11);
	_ztatsBox->applyFont();
	print(*_ztatsBox, "ztats.status");
	_ztatsBox->setFontColor(13);
	_ztatsBox->applyFont();
	_ztatsBox->printSjis(SQUARES);
	_ztatsBox->setFontColor(15);

	printAt(*_ztatsBox, 2, 2, "ztats.name");
	_ztatsBox->printMappedAscii(player()._name.c_str());
	_state = kStateZtats;
	openZtatsPage(kZtatsAttributes);
}

void TownsOverworld::openZtatsPage(int page) {
	static const char *const HEADING_KEYS[kZtatsPageCount] = {
		"ztats.attributes", "ztats.inventory", "ztats.weapons", "ztats.armours",
		"ztats.spells", "ztats.items"
	};
	_ztatsPage = page;
	_ztatsBox->applyFont();
	_ztatsBox->fillArea(0, 3, ZTATS_COLUMNS, ZTATS_ROWS);
	printAt(*_ztatsBox, 0, 3, HEADING_KEYS[page]);

	if (page == kZtatsAttributes) {
		showZtatsAttributes();
	} else if (page == kZtatsInventory) {
		showZtatsInventory();
	} else {
		// Everybody has hands and skin, and the first spell is none
		_ztatsItem = page == kZtatsItems ? 0 : 1;
		showZtatsList();
	}
	showInfo("ask.more");
}

void TownsOverworld::showZtatsAttributes() {
	const int COLUMN = 1;
	const Data::TownsCharacter &c = player();
	const struct {
		const char *_key;
		int _value;
	} VALUES[] = {
		{ "ztats.str", c._strength },
		{ "ztats.agi", c._agility },
		{ "ztats.int", c._intelligence },
		{ "ztats.wis", c._wisdom },
		{ "ztats.chr", c._charisma },
		{ "ztats.stam", c._stamina }
	};
	const Data::TownsBonus *sex = TownsItems::getSex(c._sex);
	const Data::TownsBonus *race = TownsItems::getRace(c._race);
	const Data::TownsBonus *type = TownsItems::getClass(c._class);
	int row = 4;

	printAt(*_ztatsBox, COLUMN, row++, "ztats.level");
	printNumber(*_ztatsBox, c._experience / 100 + 1, 3);
	printAt(*_ztatsBox, COLUMN, row++, "ztats.sex");
	if (sex)
		print(*_ztatsBox, sex->_nameKey);
	printAt(*_ztatsBox, COLUMN, row++, "ztats.race");
	if (race)
		print(*_ztatsBox, race->_nameKey);
	printAt(*_ztatsBox, COLUMN, row++, "ztats.type");
	if (type)
		print(*_ztatsBox, type->_nameKey);

	for (const auto &value : VALUES) {
		printAt(*_ztatsBox, COLUMN, row++, value._key);
		_ztatsBox->printSjis("    ");
		printNumber(*_ztatsBox, value._value, 3);
	}
}

void TownsOverworld::showZtatsInventory() {
	const int COLUMN = 1;
	const Data::TownsCharacter &c = player();

	printAt(*_ztatsBox, COLUMN, 4, "ztats.weapon");
	print(*_ztatsBox, TownsItems::getWeaponKey(c._readyWeapon));
	printAt(*_ztatsBox, COLUMN, 5, "ztats.armour");
	print(*_ztatsBox, TownsItems::getArmourKey(c._readyArmour));
	printAt(*_ztatsBox, COLUMN, 6, "ztats.spell");
	print(*_ztatsBox, c._readySpell == Data::TSPELL_MAGIC_MISSILE ? "ztats.missile" :
		TownsItems::getSpellKey(c._readySpell));
	printAt(*_ztatsBox, COLUMN, 7, "ztats.keys");
	printNumber(*_ztatsBox, c._keys, 5);
	printAt(*_ztatsBox, COLUMN, 8, "ztats.torch");
	printNumber(*_ztatsBox, c._torches, 5);
	printAt(*_ztatsBox, COLUMN, 9, "ztats.tool");
	printNumber(*_ztatsBox, c._tools, 5);
}

const int *TownsOverworld::getZtatsList(int &count) const {
	const Data::TownsCharacter &c = player();
	switch (_ztatsPage) {
	case kZtatsWeapons:
		count = ARRAYSIZE(c._weapons);
		return c._weapons;
	case kZtatsArmour:
		count = ARRAYSIZE(c._armour);
		return c._armour;
	case kZtatsSpells:
		count = ARRAYSIZE(c._spells);
		return c._spells;
	case kZtatsItems:
		count = ARRAYSIZE(c._items);
		return c._items;
	default:
		count = 0;
		return nullptr;
	}
}

void TownsOverworld::showZtatsList() {
	const int column = _ztatsPage == kZtatsSpells ? 0 : 1;
	int row = ZTATS_LIST_ROW;
	int count;
	const int *list = getZtatsList(count);

	_ztatsBox->applyFont();
	_ztatsBox->fillArea(0, ZTATS_LIST_ROW, ZTATS_COLUMNS, ZTATS_ROWS);
	for (; _ztatsItem < count; ++_ztatsItem) {
		if (list[_ztatsItem] <= 0)
			continue;
		if (row > ZTATS_LAST_LIST_ROW)
			return;		// The rest comes after a key

		const char *nameKey;
		switch (_ztatsPage) {
		case kZtatsWeapons:
			nameKey = TownsItems::getWeaponKey(_ztatsItem);
			break;
		case kZtatsArmour:
			nameKey = TownsItems::getArmourKey(_ztatsItem);
			break;
		case kZtatsSpells:
			nameKey = TownsItems::getSpellKey(_ztatsItem);
			break;
		default:
			nameKey = TownsItems::getItemKey(_ztatsItem);
			break;
		}
		_ztatsBox->setCursor(column, row++);
		_ztatsBox->printMappedAscii(Common::String::format("%c:", 'A' + _ztatsItem).c_str());
		print(*_ztatsBox, nameKey);
		// Brackets of the ExtFont
		_ztatsBox->printSjis(" \xeb\x93");
		printNumber(*_ztatsBox, list[_ztatsItem], 2);
		_ztatsBox->printSjis("\xeb\x94");
	}
}

void TownsOverworld::handleZtatsKey(const KeypressMessage &msg) {
	if (msg.ascii == 0)
		return;
	clearInfo();

	int count;
	getZtatsList(count);
	if (msg.keycode != Common::KEYCODE_ESCAPE) {
		if (count > 0 && _ztatsItem < count) {
			showZtatsList();
			showInfo("ask.more");
			return;
		}
		if (_ztatsPage + 1 < kZtatsPageCount) {
			openZtatsPage(_ztatsPage + 1);
			return;
		}
	}

	closeZtats();
	runAction(nullptr);
}

void TownsOverworld::closeZtats() {
	delete _ztatsBox;
	_ztatsBox = nullptr;
	clearField();
}

} // namespace Views
} // namespace Ultima2
} // namespace Ultima
