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

#include "common/algorithm.h"
#include "common/util.h"
#include "ultima/shared/fmt/tiff_loader.h"
#include "ultima/ultima3/towns_music.h"
#include "ultima/ultima3/ultima3.h"

namespace Ultima {
namespace Ultima3 {
namespace Views {

static const int TORCH_LIGHT = 48;
static const int GREMLIN_FOOD = 100;
static const int ROD_DAMAGE = 30;
static const int TIME_LORD_TEXTS = 9;
static const uint16 WRITING_COLOR = 14;

bool TownsOverworld::enterDungeon(int place) {
	if (!_dungeon.enter(place))
		return false;

	_light = 0;
	_hasEntered = true;
	_isInEvent = false;
	_isMove = false;
	_effects.clear();
	playPlaceTune();
	drawDungeonStatus();
	message("dungeon.entered");
	return true;
}

void TownsOverworld::leaveDungeon() {
	closeDungeon();
	playPlaceTune();
	message("dungeon.surface");
}

void TownsOverworld::closeDungeon() {
	if (!_dungeon.isActive())
		return;

	_dungeon.leave();
	_light = 0;
	_isInEvent = false;
	_isMove = false;
	_picture.clear();
	_moonBox->applyFont();
	_moonBox->fillArea(0, 0, 6, 0);
	drawMoons();
	showWind();
}

void TownsOverworld::drawDungeon() {
	const int ROWS = Shared::TownsDungeonScene::kRows;
	const int COLUMNS = Shared::TownsDungeonScene::kColumns;

	if (!_picture.empty()) {
		_viewPixels = _picture;
	} else if (_light == 0) {
		Common::fill(_viewPixels.begin(), _viewPixels.end(), 0);
	} else {
		Shared::TownsDungeonScene scene;
		for (int row = 0; row < ROWS; ++row) {
			for (int column = 0; column < COLUMNS; ++column) {
				byte cell = _dungeon.getCellAhead(ROWS - 1 - row, column - COLUMNS / 2);
				// The view has this ladder at the number of a fountain
				if (cell == Data::TCELL_LADDER_BOTH)
					cell = Shared::TDUNGEON_LADDER_BOTH;
				else if (cell == Shared::TDUNGEON_LADDER_BOTH)
					cell = Data::TCELL_FOUNTAIN_HEAL;
				scene._tiles[row][column] = cell;
			}
		}
		_dungeonView.draw(&_viewPixels[0], kViewSize, scene);
	}
	showView();
}

void TownsOverworld::drawDungeonStatus() {
	static const char *const HEADING_KEYS[] = {
		"dungeon.heading_north", "dungeon.heading_east",
		"dungeon.heading_south", "dungeon.heading_west"
	};

	_windBox->applyFont();
	_windBox->fillArea(0, 0, 19, 0);
	printAt(*_windBox, 0, 0, "dungeon.heading");
	printAt(*_windBox, 10, 0, HEADING_KEYS[_dungeon.direction()]);

	_moonBox->applyFont();
	_moonBox->fillArea(0, 0, 6, 0);
	printAt(*_moonBox, 0, 0, "dungeon.level");
	printNumber(*_moonBox, _dungeon.level(), 1);
}

bool TownsOverworld::handleDungeonKey(const KeypressMessage &msg) {
	switch (msg.keycode) {
	case Common::KEYCODE_c:
	case Common::KEYCODE_g:
	case Common::KEYCODE_h:
	case Common::KEYCODE_i:
	case Common::KEYCODE_j:
	case Common::KEYCODE_m:
	case Common::KEYCODE_n:
	case Common::KEYCODE_o:
	case Common::KEYCODE_p:
	case Common::KEYCODE_r:
	case Common::KEYCODE_v:
	case Common::KEYCODE_w:
	case Common::KEYCODE_y:
	case Common::KEYCODE_z:
		return false;
	case Common::KEYCODE_UP:
	case Common::KEYCODE_KP8:
		stepInDungeon();
		break;
	case Common::KEYCODE_RIGHT:
	case Common::KEYCODE_KP6:
		turnInDungeon(1, "dungeon.right_turn");
		break;
	case Common::KEYCODE_DOWN:
	case Common::KEYCODE_KP2:
		turnInDungeon(2, "dungeon.back_turn");
		break;
	case Common::KEYCODE_LEFT:
	case Common::KEYCODE_KP4:
		turnInDungeon(3, "dungeon.left_turn");
		break;
	case Common::KEYCODE_RETURN:
	case Common::KEYCODE_KP_ENTER:
	case Common::KEYCODE_ESCAPE:
	case Common::KEYCODE_SPACE:
		message("common.pass");
		break;
	case Common::KEYCODE_d:
		climb(false);
		break;
	case Common::KEYCODE_k:
		climb(true);
		break;
	default:
		if (msg.ascii == 0)
			return true;
		sound().playEffect(Shared::kEffectFuzz);
		message("dungeon.not_here");
		break;
	}

	finishTurn();
	return true;
}

void TownsOverworld::turnInDungeon(int quarters, const char *key) {
	_dungeon.turn(quarters);
	message(key);
}

void TownsOverworld::stepInDungeon() {
	message("dungeon.forward");
	switch (_dungeon.getCellAhead(1, 0)) {
	case Data::TCELL_WALL:
		sound().playEffect(Shared::kEffectBump);
		message("dungeon.wall_blocks");
		return;
	case Data::TCELL_DOOR:
		sound().playEffect(Shared::kEffectDoor);
		message("dungeon.door");
		break;
	case Data::TCELL_SECRET_DOOR:
		sound().playEffect(Shared::kEffectDoor);
		message("dungeon.secret_door");
		break;
	default:
		break;
	}
	_dungeon.stepForward();
	_isMove = true;
}

void TownsOverworld::climb(bool isUp) {
	const int cell = _dungeon.getCell();
	const int level = _dungeon.level() + (isUp ? -1 : 1);

	message(isUp ? "dungeon.klimb" : "dungeon.descend");
	if ((cell != Data::TCELL_LADDER_BOTH &&
			cell != (isUp ? Data::TCELL_LADDER_UP : Data::TCELL_LADDER_DOWN)) ||
			level > Data::TOWNS_DUNGEON_LEVELS) {
		sound().playEffect(Shared::kEffectFuzz);
		message("dungeon.no_ladder");
	} else if (level < 1) {
		leaveDungeon();
	} else {
		_dungeon.changeLevel(level);
	}
}

void TownsOverworld::jumpToLevel(int level) {
	_dungeon.changeLevel(level);
	_dungeon.jump();
	message("spell_effect.where");
}

void TownsOverworld::igniteTorch(int index) {
	if (index == kNoAnswer) {
		message("common.pass");
	} else if (party().member(index)._torches < 1) {
		sound().playEffect(Shared::kEffectBump);
		message("ignite.no_torches");
	} else {
		--party().member(index)._torches;
		_light = TORCH_LIGHT;
	}
}

void TownsOverworld::endDungeonTurn() {
	bool canMeetMonster = false;

	if (_hasEntered) {
		_hasEntered = false;
		passTime();
		if (!party().leader().isAlive())
			die();
		return;
	}

	if (_isInEvent) {
		// Its last question was answered
		_isInEvent = false;
		_picture.clear();
	} else {
		const bool isMove = _isMove;
		_isMove = false;
		if (_light > 0)
			--_light;
		drawDungeonStatus();

		canMeetMonster = _dungeon.getCell() == Data::TCELL_FLOOR;
		if (isMove)
			doCellEvent();
		if (_state != kStateCommand) {
			_isInEvent = true;
			return;
		}
	}

	if (_light == 0)
		message("dungeon.dark");
	passTime();
	if (!party().leader().isAlive())
		die();
	else if (canMeetMonster)
		tryEncounter();
}

void TownsOverworld::tryEncounter() {
	if (--_encounterCounter < 2)
		_encounterCounter = kEncounterStart;
	if (getRandomNumber(_encounterCounter) >= _dungeon.level())
		return;

	_encounterCounter = kEncounterStart;
	_isAttacked = true;
	startBattle(Data::TownsMonsters::getDungeonMonster(getRandomNumber(_dungeon.level() - 1)),
		Data::TARENA_FLOOR, false);
}

void TownsOverworld::doCellEvent() {
	switch (_dungeon.getCell()) {
	case Data::TCELL_WIND:
		blowWind();
		break;
	case Data::TCELL_GREMLINS:
		meetGremlins();
		break;
	case Data::TCELL_PIT:
		_dungeon.setCell(Data::TCELL_FLOOR);
		message("dungeon.pit");
		fallIntoPit();
		break;
	case Data::TCELL_FOUNTAIN_HEAL:
	case Data::TCELL_FOUNTAIN_CURE:
	case Data::TCELL_FOUNTAIN_HURT:
	case Data::TCELL_FOUNTAIN_POISON:
		showPicture("IZUMI.TIF");
		message("dungeon.fountain");
		printText("dungeon.fountain_question");
		askYesNo(&TownsOverworld::answerFountain);
		break;
	case Data::TCELL_WRITING:
		readWriting();
		break;
	case Data::TCELL_TIME_LORD:
		_dungeon.setCell(Data::TCELL_FLOOR);
		sound().playTune(kTuneFountain);
		showPicture("TIME.TIF");
		_item = 0;
		hearTimeLord(0);
		break;
	case Data::TCELL_MARK_KINGS:
	case Data::TCELL_MARK_FIRE:
	case Data::TCELL_MARK_SNAKE:
	case Data::TCELL_MARK_FORCE:
		showPicture("ROD.TIF");
		message("dungeon.rod1");
		message("dungeon.rod2");
		printText("dungeon.rod_question");
		askYesNo(&TownsOverworld::answerRod);
		break;
	default:
		break;
	}
}

void TownsOverworld::showPicture(const char *fileName) {
	_picture.resize(kViewSize * kViewSize);
	if (!Shared::TIFFLoader::loadTiles(fileName, &_picture[0], _picture.size()))
		_picture.clear();
}

void TownsOverworld::blowWind() {
	_dungeon.setCell(Data::TCELL_FLOOR);
	sound().playEffect(Shared::kEffectWind);
	if (getRandomNumber(9) < 2) {
		_light = 0;
		message("dungeon.wind1");
		message("dungeon.wind2");
	} else {
		message("dungeon.wind");
	}
}

void TownsOverworld::meetGremlins() {
	const int index = getRandomNumber(Data::TOWNS_PARTY_SIZE - 1);
	Data::TownsCharacter &c = party().member(index);

	_dungeon.setCell(Data::TCELL_FLOOR);
	c._food = MAX(c._food - GREMLIN_FOOD, 0);
	sound().playEffect(Shared::kEffectMonster);
	drawPlayer(index);
	message("dungeon.gremlins1");
	message("dungeon.gremlins2");
}

void TownsOverworld::fallIntoPit() {
	int first = 0;
	while (first < Data::TOWNS_PARTY_SIZE - 1 && !party().member(first).isAlive())
		++first;

	if (checkSkill(first)) {
		sound().playEffect(Shared::kEffectSwell);
		message("dungeon.pit_evaded");
	} else {
		bombParty();
	}
}

void TownsOverworld::answerFountain(int isWanted) {
	if (isWanted != 1)
		return;
	sound().playTune(kTuneFountain);
	message("dungeon.fountain_who");
	askPlayer(&TownsOverworld::drink, false);
}

void TownsOverworld::drink(int index) {
	playPlaceTune();
	if (index == kNoAnswer)
		return;

	Data::TownsCharacter &c = party().member(index);
	const char *key = "dungeon.fountain_good";
	bool hasEffect = true;
	switch (_dungeon.getCell()) {
	case Data::TCELL_FOUNTAIN_HEAL:
		c._hits = c._maxHits;
		break;
	case Data::TCELL_FOUNTAIN_CURE:
		hasEffect = c._status == Data::TSTATUS_POISONED;
		if (!hasEffect)
			key = "dungeon.fountain_ok";
		c._status = Data::TSTATUS_GOOD;
		break;
	case Data::TCELL_FOUNTAIN_HURT:
		c._hits /= 2;
		key = "dungeon.fountain_bad";
		break;
	default:
		c._status = Data::TSTATUS_POISONED;
		key = "dungeon.fountain_poison";
		break;
	}

	if (hasEffect)
		sound().playEffect(Shared::kEffectCast);
	message(key);
	drawPlayer(index);
}

void TownsOverworld::readWriting() {
	switch (_dungeon.place()) {
	case Data::TPLACE_DUNGEON_M:
	case Data::TPLACE_DUNGEON_FIRE:
		message("dungeon.writing_floor");
		break;
	case Data::TPLACE_DUNGEON_TIME:
	case Data::TPLACE_DUNGEON_P:
		message("dungeon.writing_parchment");
		break;
	default:
		message("dungeon.writing_voice");
		break;
	}
	printClue(Data::TownsWorld::getWritingKey(_dungeon.place(), _dungeon.level()),
		WRITING_COLOR);
}

void TownsOverworld::hearTimeLord(int) {
	message(Common::String::format("dungeon.time_lord%d", ++_item).c_str());
	if (_item < TIME_LORD_TEXTS) {
		waitForKey(&TownsOverworld::hearTimeLord);
		showInfo("dungeon.time_lord_more");
	} else {
		playPlaceTune();
	}
}

void TownsOverworld::answerRod(int isWanted) {
	if (isWanted != 1)
		return;
	sound().playTune(kTuneFountain);
	message("dungeon.rod_who");
	askPlayer(&TownsOverworld::touchRod, false);
}

void TownsOverworld::touchRod(int index) {
	playPlaceTune();
	if (index == kNoAnswer)
		return;

	Data::TownsCharacter &c = party().member(index);
	c.damage(ROD_DAMAGE);
	drawPlayer(index);
	flashPlayer(index);
	if (!c.isAlive())
		return;

	switch (_dungeon.getCell()) {
	case Data::TCELL_MARK_KINGS:
		c._marks[Data::TMARK_KINGS] = 1;
		break;
	case Data::TCELL_MARK_FIRE:
		c._marks[Data::TMARK_FIRE] = 1;
		break;
	case Data::TCELL_MARK_SNAKE:
		c._marks[Data::TMARK_SNAKE] = 1;
		break;
	default:
		c._marks[Data::TMARK_FORCE] = 1;
		break;
	}
	sound().playEffect(Shared::kEffectCast);
	message("dungeon.rod_mark1");
	message("dungeon.rod_mark2");
}

} // namespace Views
} // namespace Ultima3
} // namespace Ultima
