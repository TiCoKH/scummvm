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

#include "ultima/ultima3/towns_music.h"
#include "ultima/ultima3/ultima3.h"

namespace Ultima {
namespace Ultima3 {
namespace Views {

static const uint16 TEXT_COLOR = 15;
static const uint16 SCENE_TEXT_COLOR = 11;

static const int GOLD_PER_POINT = 100;

// The Great Snake lies between these places
static const int SNAKE_X = 10;
static const int SNAKE_NORTH_Y = 55;
static const int SNAKE_SOUTH_Y = 59;

static const int FLOOR_SHOT_SPRITE = 0x8e;
static const int FLOOR_SHOT_FRAMES = 3;

// Where the party goes to see the light
static const int LIGHT_X = 32;
static const int LIGHT_Y = 8;

static const int DESTRUCTION_TEXTS = 8;
static const int DIM_LIGHT_TEXT = 3;
static const int LAVA_TEXT = 6;
static const int SCENE_FRAMES = 2;		// For each step of a scene

static const char *const SHRINE_KEYS[] = {
	"shrine.of_strength", "shrine.of_dexterity", "shrine.of_intelligence", "shrine.of_wisdom"
};

// In the order of the shrines
static const Data::TownsCard SHRINE_CARDS[] = {
	Data::TCARD_DEATH, Data::TCARD_LOVE, Data::TCARD_SOL, Data::TCARD_MOONS
};

struct CardInfo {
	Data::TownsCard _card;
	const char *_nameKey;
};

// In the order in which they have to be inserted. Q is for none.
static const char *const CARD_LETTERS = "LSMDQ";
static const CardInfo CARDS[] = {
	{ Data::TCARD_LOVE, "other.card_love" },
	{ Data::TCARD_SOL, "other.card_sol" },
	{ Data::TCARD_MOONS, "other.card_moons" },
	{ Data::TCARD_DEATH, "other.card_death" }
};

struct YellAnswer {
	const char *_word;
	const char *_key;
};

// The words for cheating are left out
static const YellAnswer YELL_ANSWERS[] = {
	{ "ULTIMA", "yell.king_of_rpg" },
	{ "HOHOHO", "yell.happy" },
	{ "KYONKYON", "yell.kyon2" },
	{ "ZZZ", "yell.are_you_sleepy" },
	{ "IOLO", "yell.my_old_freind" },
	{ "TOWNS", "yell.your_freind" },
	{ "RIE", "yell.my_heart" },
	{ "BRITISH", "yell.maybe_with_you_always" },
	{ "MODE", "yell.mode_english" }
};

// Four shrines, by the column that they are in
static int getShrine(int x) {
	return x & 3;
}

void TownsOverworld::enterWhirlpool() {
	sound().playEffect(Shared::kEffectWhirl);
	_effects.clear();
	_isDark = true;
	startFlash(kFlashFade);
	sound().stopTune();

	_messageBox->setFontColor(SCENE_TEXT_COLOR);
	_messageBox->advanceLine();
	message("whirlpool.engulfed");
	message("whirlpool.dragged");
	printText("whirlpool.fainted");
	waitForKey(&TownsOverworld::leaveWhirlpool);
}

void TownsOverworld::leaveWhirlpool(int) {
	const bool isInAmbrosia = _map.place() == Data::TPLACE_AMBROSIA;

	_isDark = false;
	_messageBox->setFontColor(TEXT_COLOR);
	_messageBox->advanceLine();

	if (isInAmbrosia) {
		// The two whirlpools are at the same place
		message("whirlpool.dark");
		if (!changePlace(Data::TPLACE_NONE, _x, _y))
			return;
		message("whirlpool.made_it");
		party()._vehicle = Data::TMONSTER_SHIP;
		updateSprite();
		return;
	}

	const Data::TownsPlace &info = Data::TownsWorld::getPlace(Data::TPLACE_AMBROSIA);
	printText("whirlpool.wait1");
	message("whirlpool.wait2");
	if (!changePlace(Data::TPLACE_AMBROSIA, info._startX, info._startY))
		return;
	party()._vehicle = Data::TMONSTER_PARTY;
	updateSprite();
	message("whirlpool.where");
	message("whirlpool.awakened");
	message("whirlpool.red");
	waitForKey(&TownsOverworld::startInAmbrosia);
}

void TownsOverworld::startInAmbrosia(int) {
	message("whirlpool.started");
}

void TownsOverworld::visitShrine(int index) {
	if (index == kNoAnswer) {
		message("common.pass");
		return;
	}

	_actor = index;
	sound().playEffect(Shared::kEffectWhirl);
	sound().playTune(kTuneShrine);
	showPicture("ANK.TIF");
	for (int i = 1; i <= 5; ++i)
		message(Common::String::format("shrine.entering%d", i).c_str());
	waitForKey(&TownsOverworld::welcomeToShrine);
}

void TownsOverworld::welcomeToShrine(int) {
	message("shrine.welcome");
	message(SHRINE_KEYS[getShrine(_x)]);
	waitForKey(&TownsOverworld::askForOffering);
}

void TownsOverworld::askForOffering(int) {
	for (int i = 1; i <= 4; ++i)
		message(Common::String::format("shrine.voice%d", i).c_str());
	printText("shrine.how_much");
	askNumber(&TownsOverworld::offerGold, 4);
}

void TownsOverworld::offerGold(int amount) {
	Data::TownsCharacter &c = party().member(_actor);

	_picture.clear();
	if (amount <= 0) {
		sound().playEffect(Shared::kEffectFuzz);
		message("shrine.no_gold");
	} else if (!c.pay(amount)) {
		sound().playEffect(Shared::kEffectFuzz);
		message("shrine.cheated");
	} else {
		c.raiseAttribute((Data::TownsAttribute)getShrine(_x), amount / GOLD_PER_POINT);
		message("shrine.accepted");
		sound().playEffect(Shared::kEffectCast);
		flashPlayer(_actor);
		startFlash(kFlashGate);
	}
	playPlaceTune();
}

void TownsOverworld::yellBy(int index) {
	if (index == kNoAnswer) {
		message("common.pass");
		return;
	}
	_actor = index;
	printText("yell.word");
	askWord(&TownsOverworld::yell);
}

void TownsOverworld::yell(int length) {
	if (length == kNoAnswer) {
		message("common.pass");
		return;
	}
	if (_entry == "EVOCARE" && passSnake())
		return;

	const char *key = "yell.no_effect";
	for (const YellAnswer &item : YELL_ANSWERS) {
		if (_entry == item._word)
			key = item._key;
	}
	message(key);
}

bool TownsOverworld::passSnake() {
	if (!isInWorld() || !party().member(_actor)._marks[Data::TMARK_SNAKE] || _x != SNAKE_X ||
			(_y != SNAKE_NORTH_Y && _y != SNAKE_SOUTH_Y))
		return false;

	sound().playEffect(Shared::kEffectSwell);
	if (party()._vehicle != Data::TMONSTER_SHIP) {
		message("yell.onboard");
		return true;
	}

	_y = _y == SNAKE_NORTH_Y ? SNAKE_SOUTH_Y : SNAKE_NORTH_Y;
	updateSprite();
	startFlash(kFlashGate);
	return true;
}

void TownsOverworld::searchCard() {
	if (_dungeon.isActive() || _map.getTerrain(_x, _y) != Data::TTILE_SHRINE) {
		message("other.no_effect");
		return;
	}

	party().member(_actor)._cards[SHRINE_CARDS[getShrine(_x)]] = 1;
	sound().playEffect(Shared::kEffectWhirl);
	message("other.found_card");
}

void TownsOverworld::insertCard(int direction) {
	const int x = Data::TownsMap::wrap(_x + (direction == kEast) - (direction == kWest));
	const int y = Data::TownsMap::wrap(_y + (direction == kSouth) - (direction == kNorth));

	if (_dungeon.isActive() || getObject(x, y) != Data::TMONSTER_EXODUS) {
		message("other.no_effect");
		return;
	}

	message("other.statue1");
	message("other.statue2");
	message("other.statue3");
	printText("other.card_question");
	askLetter(&TownsOverworld::chooseCard, CARD_LETTERS, Shared::kEffectFuzz);
}

void TownsOverworld::chooseCard(int number) {
	_messageBox->advanceLine();
	if (number < 0 || number >= ARRAYSIZE(CARDS)) {
		message("common.pass");
		return;
	}

	Data::TownsCharacter &c = party().member(_actor);
	int &card = c._cards[CARDS[number]._card];

	_messageBox->setFontColor(SCENE_TEXT_COLOR);
	message(CARDS[number]._nameKey);
	_messageBox->setFontColor(TEXT_COLOR);
	if (card == 0) {
		sound().playEffect(Shared::kEffectBump);
		message("other.no_card");
		return;
	}

	card = 0;
	if (number != _cardCount) {
		// The wrong one kills
		sound().playEffect(Shared::kEffectHit);
		c.damage(c._hits + 1);
		drawPlayer(_actor);
		flashPlayer(_actor);
		updateSprite();
		return;
	}

	sound().playEffect(Shared::kEffectSwell);
	sound().playEffect(Shared::kEffectSwell);
	sound().playEffect(Shared::kEffectHit);
	world().breakStatue(number);
	if (++_cardCount == ARRAYSIZE(CARDS))
		startDestruction();
}

void TownsOverworld::shootFromFloor() {
	const int column = getRandomNumber(kViewTiles - 1);
	const int row = getRandomNumber(kViewTiles - 1);
	const int x = _x + column - kViewCenter;
	const int y = _y + row - kViewCenter;

	if (column == kViewCenter && row == kViewCenter) {
		hitByShot();
	} else if (_map.getTile(x, y) == Data::TTILE_TILE && !world().findMonster(x, y)) {
		for (int i = 0; i < FLOOR_SHOT_FRAMES; ++i)
			addEffect(column, row, FLOOR_SHOT_SPRITE + i);
	}
}

void TownsOverworld::startDestruction() {
	_effects.clear();
	_sceneFrame = 0;
	_lavaStep = 0;
	_storyText = 0;

	sound().stopTune();
	_map.breakWall();
	for (int i = 0; i < 3; ++i)
		sound().playEffect(Shared::kEffectHit);
	message("ending.wall");
	waitForKey(&TownsOverworld::walkToLight);
}

void TownsOverworld::walkToLight(int) {
	_scene = kSceneWalk;
	_state = kStateScene;
}

void TownsOverworld::tellDestruction(int) {
	if (_storyText + 1 == LAVA_TEXT && _lavaStep == 0) {
		_scene = kSceneLava;
		_state = kStateScene;
		return;
	}
	if (_storyText == DESTRUCTION_TEXTS) {
		for (int i = 0; i < 3; ++i)
			sound().playEffect(Shared::kEffectSpell);
		_isDark = true;
		startFlash(kFlashFade);
		_scene = kSceneEnd;
		_state = kStateScene;
		return;
	}

	if (++_storyText == DIM_LIGHT_TEXT)
		world().dimLight();
	message(Common::String::format("ending.destruction%d", _storyText).c_str());
	waitForKey(&TownsOverworld::tellDestruction);
}

void TownsOverworld::continueScene() {
	if (++_sceneFrame % SCENE_FRAMES != 0)
		return;

	switch (_scene) {
	case kSceneWalk:
		// Through whatever is in the way
		if (_x != LIGHT_X)
			_x += _x < LIGHT_X ? 1 : -1;
		else if (_y > LIGHT_Y)
			--_y;
		else
			tellDestruction(0);
		break;
	case kSceneLava:
		if (_lavaStep == Data::TownsMap::kLavaSteps) {
			tellDestruction(0);
			break;
		}
		_map.spreadLava(_lavaStep++);
		sound().playEffect(Shared::kEffectSpell);
		sound().playEffect(Shared::kEffectHit);
		break;
	case kSceneEnd:
		if (_flash == kFlashNone)
			replaceView("TownsEnding");
		break;
	}
}

} // namespace Views
} // namespace Ultima3
} // namespace Ultima
