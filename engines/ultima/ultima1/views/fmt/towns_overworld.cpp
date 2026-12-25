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

#include "ultima/ultima1/views/fmt/towns_overworld.h"

#include "common/system.h"
#include "common/translation.h"
#include "ultima/ultima1/ultima1.h"
#include "ultima/ultima1/data/map.h"
#include "ultima/ultima1/gfx/fmt/darkness_layout.h"
#include "ultima/ultima1/gfx/fmt/fmtowns_resources.h"
#include "ultima/ultima1/gfx/fmt/towns_screen.h"
#include "ultima/ultima1/gfx/fmt/towns_sjis_rasterizer.h"

namespace Ultima {
namespace Ultima1 {
namespace Views {

// The original runs as fast as it can draw, so this is an estimate
static const uint32 FRAME_MILLIS = 100;
// Passes by itself when no key is pressed for this long
static const uint IDLE_FRAMES = 1500;
static const uint PLAYER_FRAMES = 3;
static const int MAX_VALUE = 9999;

// Position of the map on page 1
static const int VIEW_X = 64;
static const int VIEW_Y = 96;

// Turns until one food is used up, for each vehicle
static const int FOOD_TURNS[] = { 2, 3, 3, 4, 5, 6, 11, 0 };

// In the order of TownsMoveResult
static const char *const MOVE_KEYS[] = {
	"movement.no_water", "movement.no_mountains", "movement.no_woods_aircar",
	"movement.frigate_on_land", "movement.raft_on_land", "movement.blocked_by",
	"movement.vehicle_stuck"
};

Data::TownsCharacter &TownsOverworld::player() {
	return g_engine->_townsCharacter;
}

int TownsOverworld::playerSprite() const {
	if (player()._vehicle != Data::TVEHICLE_FOOT)
		return Data::TownsWorld::getVehicleSprite(player()._vehicle) + (_facingWest ? 2 : 0);
	return player()._class * 2;
}

void TownsOverworld::drawStatusColumn() {
	Gfx::setupStatusColumn(*_statusBox, *_attributeBox, *_messageBox, screen(), *_rasterizer);
	drawStatusLabels();
	drawResources();
	drawAttributes();
}

void TownsOverworld::drawStatusLabels() {
	printName(*_statusBox, 2, 0, player()._name);
	printAt(*_statusBox, 2, 1, "stats.hp_ex_label");
	printAt(*_statusBox, 2, 2, "stats.fd_cn_label");

	printAt(*_attributeBox, 0, 1, "stats.strength");
	printAt(*_attributeBox, 0, 2, "stats.agility");
	printAt(*_attributeBox, 0, 3, "stats.stamina");
	printAt(*_attributeBox, 0, 4, "stats.charisma");
	printAt(*_attributeBox, 0, 5, "stats.wisdom");
	printAt(*_attributeBox, 0, 6, "stats.intelligence");
	printAt(*_attributeBox, 0, 8, "weapons.weap_label");
	printAt(*_attributeBox, 0, 9, "weapons.armr_label");
}

void TownsOverworld::drawResources() {
	Data::TownsCharacter &c = player();
	c._hits = CLIP(c._hits, 0, MAX_VALUE);
	c._food = CLIP(c._food, 0, MAX_VALUE);
	c._experience = CLIP(c._experience, 0, MAX_VALUE);
	c._gold = CLIP(c._gold, 0, MAX_VALUE);

	_statusBox->setFontColor(c._hits == 0 ? 14 : (c._hits < 50 ? 11 : 15));
	_statusBox->applyFont();
	_statusBox->setCursor(7, 1);
	printNumber(*_statusBox, c._hits, 4);
	_statusBox->setCursor(7, 2);
	printNumber(*_statusBox, c._food, 4);
	_statusBox->setCursor(22, 1);
	printNumber(*_statusBox, c._experience, 4);
	_statusBox->setCursor(22, 2);
	printNumber(*_statusBox, c._gold, 4);
	_statusBox->setFontColor(15);
}

void TownsOverworld::drawAttributes() {
	const Data::TownsCharacter &c = player();
	const int attributes[] = {
		c._strength, c._agility, c._stamina, c._charisma, c._wisdom, c._intelligence
	};

	_attributeBox->setFontColor(12);
	_attributeBox->applyFont();
	for (int i = 0; i < ARRAYSIZE(attributes); ++i) {
		_attributeBox->setCursor(24, 1 + i);
		printNumber(*_attributeBox, attributes[i], 3);
	}

	_attributeBox->fillArea(12, 8, 31, 9);
	_attributeBox->setFontColor(11);
	printAt(*_attributeBox, 12, 8,
		Common::String::format("weapon_names.weapon%d", c._readyWeapon).c_str());
	printAt(*_attributeBox, 12, 9,
		Common::String::format("armour_names.armour%d", c._readyArmour).c_str());
	_attributeBox->setFontColor(15);
}

void TownsOverworld::drawMap() {
	if (_dungeon.isActive())
		_dungeonView.draw(&_viewPixels[0], kViewSize, _dungeon);
	else
		drawTiles();

	screen().setWritePage(1);
	screen().putPixelBlock(&_viewPixels[0], _viewPixels.size(), VIEW_X, VIEW_Y,
		kViewSize, kViewSize, 8);
	screen().setWritePage(0);
}

void TownsOverworld::drawTiles() {
	const int left = player()._mapX - kViewTiles / 2;
	const int top = player()._mapY - kViewTiles / 2;

	for (int y = 0; y < kViewTiles; ++y) {
		for (int x = 0; x < kViewTiles; ++x) {
			byte *dest = &_viewPixels[(y * kViewSize + x) * Gfx::TownsTiles::kTileSize];
			_tiles.drawTile(dest, kViewSize, _location.isActive() ?
				_location.getTile(left + x, top + y) :
				_world.getTerrain(left + x, top + y));
		}
	}

	if (_location.isActive()) {
		for (const Data::TownsPerson &person : _location.people())
			drawSpriteAt(person._x, person._y, person._sprite);
	} else {
		for (const Data::TownsEntity &entity : _world.entities())
			drawSpriteAt(entity._x, entity._y, entity._sprite);
	}
	drawSpriteAt(player()._mapX, player()._mapY, playerSprite());
	if (!_effects.empty())
		drawSpriteAt(_effects[0]._x, _effects[0]._y, _effects[0]._sprite);
}

bool TownsOverworld::toView(int mapX, int mapY, int &x, int &y) {
	x = Data::TownsWorld::wrapX(mapX - player()._mapX + kViewTiles / 2);
	y = Data::TownsWorld::wrapY(mapY - player()._mapY + kViewTiles / 2);
	return x < kViewTiles && y < kViewTiles;
}

void TownsOverworld::drawSpriteAt(int mapX, int mapY, int sprite) {
	int x, y;
	if (toView(mapX, mapY, x, y))
		_tiles.drawSprite(&_viewPixels[(y * kViewSize + x) * Gfx::TownsTiles::kTileSize],
			kViewSize, sprite);
}

void TownsOverworld::animateSpriteAt(int mapX, int mapY, int sprite) {
	int x, y;
	if (toView(mapX, mapY, x, y) && getRandomNumber(0, 6) == 0)
		_tiles.swapSprite(sprite);
}

void TownsOverworld::message(const char *key, uint16 color) {
	_messageBox->setFontColor(color);
	_messageBox->applyFont();
	print(*_messageBox, key);
	_messageBox->advanceLine();
	_messageBox->setFontColor(15);
}

void TownsOverworld::optionalMessage(const char *key) {
	if (!_resources->text(key).empty())
		message(key);
}

void TownsOverworld::animate() {
	++_frame;
	if (!_effects.empty())
		_effects.remove_at(0);
	_tiles.animate();
	if (_frame % PLAYER_FRAMES == 0)
		_tiles.swapSprite(playerSprite());

	if (_location.isActive()) {
		for (const Data::TownsPerson &person : _location.people())
			animateSpriteAt(person._x, person._y, person._sprite);
	} else {
		for (const Data::TownsEntity &entity : _world.entities())
			animateSpriteAt(entity._x, entity._y, entity._sprite);
	}

	drawMap();
	drawCursor(*_messageBox);
	present();
}

void TownsOverworld::pass() {
	message("space.pass");
	endTurn();
}

void TownsOverworld::move(int deltaX, int deltaY, const char *directionKey) {
	if (_dungeon.isActive()) {
		moveInDungeon(deltaX, deltaY);
		return;
	}
	if (_location.isActive()) {
		moveInLocation(deltaX, deltaY, directionKey);
		return;
	}

	Data::TownsCharacter &c = player();
	const Data::TownsMoveResult result = _world.checkMove(
		c._mapX + deltaX, c._mapY + deltaY, c._vehicle);

	if (result == Data::TMOVE_OK) {
		const int continent = Data::TownsWorld::getContinent(c._mapX, c._mapY);
		c._mapX = Data::TownsWorld::wrapX(c._mapX + deltaX);
		c._mapY = Data::TownsWorld::wrapY(c._mapY + deltaY);
		if (deltaX != 0)
			_facingWest = deltaX < 0;
		if (Data::TownsWorld::getContinent(c._mapX, c._mapY) != continent)
			_world.removeMonsters(continent);
		_messageBox->applyFont();
		print(*_messageBox, directionKey);
		message("movement.moved");
	} else {
		sound().playEffect(kEffectBump);
		if (result == Data::TMOVE_MONSTER)
			showBlockingMonster(c._mapX + deltaX, c._mapY + deltaY);
		else if (result != Data::TMOVE_SILENT)
			message(MOVE_KEYS[result]);
	}
	endTurn();
}

void TownsOverworld::moveInLocation(int deltaX, int deltaY, const char *directionKey) {
	Data::TownsCharacter &c = player();
	const int x = c._mapX + deltaX;
	const int y = c._mapY + deltaY;
	bool isBlocked = true;

	if (Data::TownsWorld::isWater(_location.getTile(x, y))) {
		message("movement.no_water");
	} else if (_location.isInCastle() &&
			(_location.isOutside(x, y) || _location.getObstacle(x, y) != Data::TOBSTACLE_WALL) &&
			_location.isPersonNear(Data::TPERSON_PRINCESS, c._mapX, c._mapY)) {
		rescuePrincess();
		return;
	} else if (_location.getObstacle(x, y) == Data::TOBSTACLE_PERSON) {
		message("movement.blocked");
	} else if (_location.isOutside(x, y) ||
			_location.getObstacle(x, y) == Data::TOBSTACLE_NONE) {
		isBlocked = false;
		c._mapX = x;
		c._mapY = y;
		_messageBox->applyFont();
		print(*_messageBox, directionKey);
		message("movement.moved");
		if (_location.isOutside(x, y))
			returnToWorld();
	}
	if (isBlocked)
		sound().playEffect(kEffectBump);
	endTurn();
}

void TownsOverworld::board() {
	Data::TownsCharacter &c = player();
	if (!isOutdoors()) {
		message("transport.board_what");
		sound().playEffect(kEffectWhat);
		endTurn();
		return;
	}
	if (c._vehicle != Data::TVEHICLE_FOOT) {
		message("transport.exit_craft");
		sound().playEffect(kEffectWhat);
		endTurn();
		return;
	}
	if (!_world.boardVehicle(c)) {
		message("transport.nothing_to_board");
		sound().playEffect(kEffectWhat);
		endTurn();
		return;
	}

	_facingWest = false;
	message(c._vehicle <= Data::TVEHICLE_CART ? "transport.mount" : "transport.board");
	print(*_messageBox, Common::String::format("transport.vehicle%d", c._vehicle).c_str());
	message("transport.boarded");

	if (c._vehicle == Data::TVEHICLE_TIME_MACHINE) {
		useTimeMachine();
		return;
	}
	if (c._vehicle == Data::TVEHICLE_SHUTTLE)
		showDialog(_("Space travel is not implemented yet for the FM Towns version."));
	endTurn();
}

void TownsOverworld::useTimeMachine() {
	bool hasGems = true;
	for (int gem : player()._gems)
		hasGems = hasGems && gem != 0;
	if (hasGems) {
		showDialog(_("Time travel is not implemented yet for the FM Towns version."));
		endTurn();
		return;
	}

	_noticeBox = createBox(370, 111, 263, 182, 31, 10, 15, 15, 10);
	printAt(*_noticeBox, 0, 2, "transport.cannot_operate");
	_state = kStateNotice;
	drawMap();
	present();
}

void TownsOverworld::closeNotice() {
	delete _noticeBox;
	_noticeBox = nullptr;
	_refused = false;
	_shopNameTime = 0;
	_locationBox->applyFont();
	_locationBox->advanceLine();
	drawStatusColumn();
	_state = kStateWalk;
	endTurn();
}

void TownsOverworld::leaveVehicle() {
	const char *problem = nullptr;
	if (!isOutdoors())
		problem = "transport.exit_question";
	else if (player()._vehicle == Data::TVEHICLE_FOOT)
		problem = "transport.exit_what";
	else if (!_world.leaveVehicle(player()))
		problem = "transport.cannot_leave";

	message(problem ? problem : "transport.exit");
	if (problem)
		sound().playEffect(kEffectWhat);
	endTurn();
}

void TownsOverworld::enterLocation() {
	Data::TownsCharacter &c = player();
	const int number = Data::TownsLocation::find(c._mapX, c._mapY);
	const bool isDungeon = Data::TownsLocation::isDungeon(number);
	const Data::TownsLandmark landmark = Data::TownsLocation::getLandmark(number);
	const bool isCity = landmark == Data::TLANDMARK_NONE && !isDungeon &&
		!Data::TownsLocation::isCastle(number);

	if (!isOutdoors() || number == 0) {
		message("world.enter");
		sound().playEffect(kEffectWhat);
		endTurn();
		return;
	}
	if (c._vehicle != Data::TVEHICLE_FOOT) {
		message("transport.exit_craft");
		sound().playEffect(kEffectWhat);
		endTurn();
		return;
	}

	message("world.entering");
	if (isCity)
		message("world.the_city_of");
	_messageBox->applyFont();
	print(*_messageBox, Common::String::format("world.location%d", number).c_str());
	if (isCity)
		print(*_messageBox, "world.city_entered");
	else if (isDungeon)
		print(*_messageBox, "dungeon.entered");
	_messageBox->advanceLine();

	if (isDungeon) {
		enterDungeon();
		return;
	}

	if (landmark != Data::TLANDMARK_NONE) {
		visitLandmark(landmark);
		return;
	}

	if (!_location.enter(number)) {
		showDialog(_("Could not load the FM Towns map."));
		endTurn();
		return;
	}

	// The turn ends when the player leaves
	_worldX = c._mapX;
	_worldY = c._mapY;
	c._mapX = _location.startX();
	c._mapY = _location.startY();
	if (_location.isInCastle())
		_lastCastle = _location.castleIndex();
	sound().playTune(_location.isInCastle() ? kTuneCastle : kTuneCity);
	_alesDrunk = 0;
	_idleFrames = 0;
	drawMap();
	present();
}

void TownsOverworld::returnToWorld() {
	_location.leave();
	player()._mapX = _worldX;
	player()._mapY = _worldY;
	sound().playTune(kTuneWorld);
}

void TownsOverworld::rescuePrincess() {
	const int REWARD = 500;
	const int ENOUGH_VESSELS = 20;
	const int ENOUGH_EXPERIENCE = 7000;

	Data::TownsCharacter &c = player();
	_readyForTimeTravel = c._enemyVessels >= ENOUGH_VESSELS &&
		c._experience >= ENOUGH_EXPERIENCE;
	c._gold += REWARD;
	c._hits += REWARD;
	c._experience += REWARD;
	drawResources();

	showPrincessPage("princess.saved%d");
	printAt(*_noticeBox, 0, 4, "princess.saved2");
	print(*_noticeBox,
		Common::String::format("princess.name%d", _location.castleIndex()).c_str());
	print(*_noticeBox, "princess.name_end");
	present();
}

void TownsOverworld::showPrincessPage(const char *format) {
	const int LINES = 8;

	openTradeBox();
	for (int i = 0; i < LINES; ++i)
		printAt(*_noticeBox, 0, 2 + i, Common::String::format(format, i).c_str());
	_state = kStatePrincess;
	present();
}

void TownsOverworld::closePrincessPage() {
	if (_readyForTimeTravel) {
		_readyForTimeTravel = false;
		_world.deliverTimeMachine();
		showPrincessPage("princess.ready%d");
		return;
	}

	returnToWorld();
	closeNotice();
}

void TownsOverworld::visitLandmark(Data::TownsLandmark landmark) {
	Data::TownsCharacter &c = player();

	openMapBox(11);
	printAt(*_noticeBox, 0, 2, Common::String::format("landmark.text%d", landmark).c_str());

	// The odd landmarks are the quests of the odd castles, in reverse order
	if (landmark % 2 && c.completeQuest(Data::TLANDMARK_GRAVE_OF_THE_LOST_SOUL - landmark))
		message("king.quest_completed", 11);

	// Another landmark must be visited before the same one works again
	const bool isNew = landmark != c._landmark;
	if (isNew)
		c._landmark = landmark;
	if (landmark != Data::TLANDMARK_EASTERN_SIGN_POST && !(isNew && useLandmark(landmark)))
		printAt(*_noticeBox, 2, 16, "landmark.no_effect");

	_state = kStateLandmark;
	drawMap();
	present();
}

void TownsOverworld::openMapBox(uint16 fontColor) {
	// Raised edge: left, top, right, bottom and color
	static const int16 EDGES[][5] = {
		{ 14, 67, 356, 68, 9 }, { 14, 67, 15, 377, 9 },
		{ 13, 379, 359, 379, 13 }, { 14, 380, 359, 380, 13 },
		{ 358, 66, 358, 380, 13 }, { 359, 67, 359, 380, 13 },
		{ 12, 377, 357, 378, 15 }, { 356, 65, 357, 378, 15 }
	};

	delete _noticeBox;
	_noticeBox = createBox(12, 65, 348, 316, 41, 18, fontColor, 15, 10);
	for (const int16 *edge : EDGES)
		screen().drawColoredRectangle(edge[0], edge[1], edge[2], edge[3], edge[4]);
}

bool TownsOverworld::useLandmark(Data::TownsLandmark landmark) {
	struct Effect {
		int Data::TownsCharacter::*_attribute;
		const char *_name;
	};
	// In the order of TownsLandmark
	static const Effect EFFECTS[] = {
		{ &Data::TownsCharacter::_agility, "landmark.agility" },
		{ &Data::TownsCharacter::_intelligence, "landmark.intelligence" },
		{ nullptr, nullptr },
		{ &Data::TownsCharacter::_wisdom, "landmark.wisdom" },
		{ &Data::TownsCharacter::_stamina, "landmark.stamina" },
		{ &Data::TownsCharacter::_charisma, "landmark.charisma" },
		{ nullptr, nullptr },
		{ &Data::TownsCharacter::_stamina, "landmark.stamina" }
	};
	Data::TownsCharacter &c = player();

	if (landmark == Data::TLANDMARK_PILLARS_OF_THE_ARGONAUTS) {
		const int weapon = c.findMissingWeapon();
		if (weapon == 0)
			return false;

		++c._weapons[weapon];
		printAt(*_noticeBox, 2, 15, "landmark.you_find");
		printAt(*_noticeBox, 2, 16,
			Common::String::format("weapon_names.long%d", weapon).c_str());
		print(*_noticeBox, "landmark.found");
		return true;
	}

	const Effect &effect = EFFECTS[landmark];
	if (!effect._name)
		return false;
	const int points = c.raiseAttribute(effect._attribute);
	if (points == 0)
		return false;

	printAt(*_noticeBox, 2, 15, "landmark.gain");
	_noticeBox->setCursor(2, 16);
	printNumber(*_noticeBox, points, 2);
	print(*_noticeBox, "landmark.points");
	print(*_noticeBox, effect._name);
	print(*_noticeBox, "landmark.gained");
	return true;
}

void TownsOverworld::closeLandmark() {
	// Color 0 shows the map again
	_noticeBox->hide(0);
	delete _noticeBox;
	_noticeBox = nullptr;

	skipMessageLine();
	drawAttributes();
	_state = kStateWalk;
	endTurn();
}

void TownsOverworld::showBlockingMonster(int x, int y) {
	const int LONGEST_NAME = Data::TTILE_LAST_MONSTER;
	const int tile = _world.getTile(x, y);

	_messageBox->applyFont();
	print(*_messageBox, "movement.blocked_by");
	print(*_messageBox, "movement.blocked_by_space");
	if (tile == LONGEST_NAME)
		_messageBox->advanceLine();
	printEntityName(tile);
	message("movement.blocked_by_end");
}

void TownsOverworld::movePeople() {
	const int GUARD_SIGHT = 12;

	const Data::TownsCharacter &c = player();
	if (!_location.isHostile()) {
		for (Data::TownsPerson &person : _location.people()) {
			if (person._type == Data::TPERSON_JESTER)
				entertain(person);
			else if (person._type == Data::TPERSON_WENCH || person._type == Data::TPERSON_PRINCESS)
				wander(person);
		}
		return;
	}

	int attackers = 0;
	for (Data::TownsPerson &person : _location.people()) {
		if (person._type == Data::TPERSON_PRINCESS) {
			approach(person, getRandomNumber(1, 100) < 50);
		} else if (person._type == Data::TPERSON_GUARD) {
			if (isNextToPlayer(person))
				++attackers;
			else if (ABS(person._x - c._mapX) + ABS(person._y - c._mapY) <= GUARD_SIGHT)
				approach(person, false);
		}
	}
	for (; attackers > 0 && c._hits > 0; --attackers)
		guardAttack();
}

bool TownsOverworld::wander(Data::TownsPerson &person) {
	const int x = person._x + getRandomNumber(-1, 1);
	const int y = person._y + getRandomNumber(-1, 1);
	if (x == player()._mapX && y == player()._mapY)
		return true;

	if (_location.getObstacle(x, y) == Data::TOBSTACLE_NONE) {
		person._x = x;
		person._y = y;
	}
	return false;
}

void TownsOverworld::entertain(Data::TownsPerson &person) {
	Data::TownsCharacter &c = player();
	const bool inCastle = _location.isInCastle();

	if (wander(person)) {
		for (int i = ARRAYSIZE(c._weapons) - 1; i > 0; --i) {
			if (c._weapons[i] == 0 || i == c._readyWeapon)
				continue;

			// The player doesn't always notice it
			--c._weapons[i];
			if (getRandomNumber(1, 255) < c._agility + 128)
				message(inCastle ? "npc.jester_stole" : "npc.bard_stole");
			return;
		}
	}

	if (getRandomNumber(1, 255) >= 5)
		return;
	if (inCastle) {
		message("npc.jester_sings");
		message("npc.jester_song");
		message("npc.jester_song2");
	} else {
		message("npc.bard_sings");
		message("npc.bard_song");
	}
}

void TownsOverworld::endTurn() {
	Data::TownsCharacter &c = player();
	_idleFrames = 0;
	// Time stands still in the dungeons
	if (!_dungeon.isActive())
		++c._turnCount;

	if (_location.isActive()) {
		movePeople();
	} else if (_dungeon.isActive()) {
		moveMonsters();
	} else {
		moveWorldMonsters();
		if (_foodCounter >= FOOD_TURNS[c._vehicle]) {
			_foodCounter = 0;
			--c._food;
			drawResources();
		}
		++_foodCounter;
	}

	if (c._hits < 1 || c._food < 1)
		die();

	if (_dungeon.isActive())
		drawDungeonStatus();
	drawMap();
	present();
}

void TownsOverworld::die() {
	Data::TownsCharacter &c = player();
	if (_dungeon.isActive())
		leaveDungeon();
	if (_location.isActive())
		returnToWorld();
	sound().playEffect(kEffectHit);
	message("mondain.thou_art_dead");
	message("mondain.attempting_resurrection");

	// The original counts these up, and by at least 11
	c._hits = 99;
	c._food = 99;
	c._gold = MAX(c._gold / 2, 11);
	c._experience = MAX(c._experience, 11);
	for (int i = 1; i < ARRAYSIZE(c._weapons); ++i)
		c._weapons[i] /= 2;
	c._readyWeapon = 0;
	c._readyArmour = 0;
	c._readySpell = 0;
	c._vehicle = Data::TVEHICLE_FOOT;
	for (int i = 0; i < 4; ++i)
		_world.removeMonsters(i);

	findStartingPlace();
	drawResources();
	drawAttributes();
	message("mondain.returned");
	sound().playEffect(kEffectCast);
	sound().playTune(kTuneWorld);
}

void TownsOverworld::findStartingPlace() {
	const int MAX_TRIES = 10000;
	Data::TownsCharacter &c = player();
	const int continent = Data::TownsWorld::getContinent(c._mapX, c._mapY);

	for (int i = 0; i < MAX_TRIES; ++i) {
		int x = c._mapX + getRandomNumber(-10, 10);
		int y = c._mapY + getRandomNumber(-10, 10);
		if (x < 2 || x >= Data::OVERWORLD_WIDTH - 2)
			x = c._mapX;
		if (y < 2 || y >= Data::OVERWORLD_HEIGHT - 2)
			y = c._mapY;

		const int tile = _world.getTile(x, y);
		if (Data::TownsWorld::getContinent(x, y) == continent &&
				(tile == Data::TTILE_GRASS || tile == Data::TTILE_WOODS)) {
			c._mapX = x;
			c._mapY = y;
			return;
		}
	}
}

void TownsOverworld::ready() {
	message("weapons.ready");
	message("weapons.ready_kind");
	_state = kStateReadyKind;
	present();
}

void TownsOverworld::handleReadyKind(const KeypressMessage &msg) {
	if (msg.ascii == 0)
		return;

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
		_state = kStateWalk;
		endTurn();
		return;
	}

	listReadyItems();
	message("weapons.ready_item");
	_state = kStateReadyItem;
	present();
}

void TownsOverworld::listReadyItems() {
	_noticeBox = createBox(28, 81, 316, 284, 41, 17, 15, 15, 9);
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

void TownsOverworld::handleReadyItem(const KeypressMessage &msg) {
	if (msg.ascii == 0)
		return;

	// With any other key it stays the same
	const int item = msg.keycode - Common::KEYCODE_a;
	if (item >= 0 && item < _readyList._count && _readyList._amounts[item] != 0)
		*_readyList._ready = item;

	_messageBox->applyFont();
	print(*_messageBox,
		Common::String::format(_readyList._nameKey, *_readyList._ready).c_str());
	message("weapons.ready_done");
	closeReadyList();
}

void TownsOverworld::closeReadyList() {
	// Color 0 shows the map again
	_noticeBox->hide(0);
	delete _noticeBox;
	_noticeBox = nullptr;
	drawAttributes();
	_state = kStateWalk;
	endTurn();
}

void TownsOverworld::askSave() {
	message("ui.quit");
	if (!isOutdoors()) {
		message("ui.only_outdoors");
		sound().playEffect(kEffectWhat);
		endTurn();
		return;
	}

	message("ui.save_game", 11);
	message("ui.save_really");
	showInfo("ui.save_keys");
	_state = kStateAskSave;
	present();
}

void TownsOverworld::handleSaveKey(const KeypressMessage &msg) {
	const bool leave = msg.keycode == Common::KEYCODE_r;

	if (leave || msg.keycode == Common::KEYCODE_y) {
		message("ui.now_saving");
		present();
		if (saveCharacter()) {
			message("ui.saved");
			if (leave) {
				replaceView("TownsTitle");
				return;
			}
		} else {
			message("ui.aborted");
		}
	} else if (msg.keycode == Common::KEYCODE_n || msg.keycode == Common::KEYCODE_ESCAPE) {
		message("ui.aborted");
	} else {
		return;
	}

	_state = kStateWaitKey;
	present();
}

bool TownsOverworld::saveCharacter() {
	_world.storeVehicles(player());

	Data::TownsRoster roster;
	roster.load();
	roster[g_engine->_townsSlot] = player();
	if (roster.save())
		return true;

	showDialog(_("Could not save the roster."));
	return false;
}

void TownsOverworld::start() {
	if (!_world.load(player()) || !_tiles.load() || !_dungeonView.load()) {
		showDialog(_("Could not load the FM Towns map."));
		replaceView("TownsTitle");
		return;
	}

	// The game starts on foot, with a vehicle in use left where the player is
	player()._vehicle = Data::TVEHICLE_FOOT;
	_location.leave();
	_dungeon.leave();
	_shopNameTime = 0;
	_pages.clear();
	_effects.clear();
	_droppingPence = false;
	_inventory.clear();
	_lastCastle = -1;
	_viewPixels.resize(kViewSize * kViewSize);
	_frame = 0;
	_idleFrames = 0;
	_foodCounter = 1;

	openScreen();
	screen().drawMainScreenFrame(0, 24, 640, 400, 13);
	_statusBox = new Gfx::TextBox(screen(), *_rasterizer);
	_attributeBox = new Gfx::TextBox(screen(), *_rasterizer);
	_messageBox = new Gfx::TextBox(screen(), *_rasterizer);
	_locationBox = new Gfx::TextBox(screen(), *_rasterizer);
	Gfx::setupLocationBox(*_locationBox, screen(), *_rasterizer);
	drawStatusColumn();
	sound().playTune(kTuneWorld);
	if (player()._hits < 1 || player()._food < 1)
		die();

	_state = kStateWalk;
	drawMap();
	present();
}

void TownsOverworld::freeResources() {
	delete _statusBox;
	delete _attributeBox;
	delete _messageBox;
	delete _locationBox;
	delete _noticeBox;
	delete _levelBox;
	_statusBox = nullptr;
	_attributeBox = nullptr;
	_messageBox = nullptr;
	_locationBox = nullptr;
	_noticeBox = nullptr;
	_levelBox = nullptr;

	if (_state != kStateNone) {
		sound().clearPendingEffects();
		sound().stopTune();
	}
	_state = kStateNone;
	TownsGameView::freeResources();
}

TownsOverworld::TownsOverworld() : TownsGameView("TownsOverworld") {
}

TownsOverworld::~TownsOverworld() {
	TownsOverworld::freeResources();
}

bool TownsOverworld::msgKeypress(const KeypressMessage &msg) {
	switch (_state) {
	case kStateNone:
		return true;
	case kStateAskSave:
		handleSaveKey(msg);
		return true;
	case kStateWaitKey:
		clearInfo();
		if (_noticeBox) {
			closeNotice();
		} else {
			_state = kStateWalk;
			endTurn();
		}
		return true;
	case kStateNotice:
		if (!_pages.empty())
			showNextPage();
		else if (_refused)
			cancelTrade();
		else
			closeNotice();
		return true;
	case kStateLandmark:
		closeLandmark();
		return true;
	case kStateTradeKind:
		handleTradeKind(msg);
		return true;
	case kStateTradeItem:
		handleTradeItem(msg);
		return true;
	case kStateKingOffer:
		handleKingOffer(msg);
		return true;
	case kStateTradeAmount:
		handleTradeAmount(msg);
		return true;
	case kStatePubServed:
		serveAle();
		return true;
	case kStatePubDrunk:
		finishAle();
		return true;
	case kStateReadyKind:
		handleReadyKind(msg);
		return true;
	case kStateReadyItem:
		handleReadyItem(msg);
		return true;
	case kStateDropKind:
		handleDropKind(msg);
		return true;
	case kStateDropItem:
		handleDropItem(msg);
		return true;
	case kStateInventory:
		if (msg.ascii != 0)
			closeInventoryPage();
		return true;
	case kStateYell:
		handleYellKey(msg);
		return true;
	case kStateSoundTest:
		handleSoundTest(msg);
		return true;
	case kStatePrincess:
		closePrincessPage();
		return true;
	case kStateDirection:
		handleDirection(msg);
		return true;
	default:
		break;
	}

	_effects.clear();
	sound().clearPendingEffects();
	switch (msg.keycode) {
	case Common::KEYCODE_LEFT:
	case Common::KEYCODE_KP4:
		move(-1, 0, "movement.west");
		break;
	case Common::KEYCODE_RIGHT:
	case Common::KEYCODE_KP6:
		move(1, 0, "movement.east");
		break;
	case Common::KEYCODE_UP:
	case Common::KEYCODE_KP8:
		move(0, -1, "movement.north");
		break;
	case Common::KEYCODE_DOWN:
	case Common::KEYCODE_KP2:
		move(0, 1, "movement.south");
		break;
	case Common::KEYCODE_SPACE:
	case Common::KEYCODE_RETURN:
	case Common::KEYCODE_KP_ENTER:
	case Common::KEYCODE_ESCAPE:
		pass();
		break;
	case Common::KEYCODE_p:
		if (_location.isActive()) {
			message("ui.huh");
			sound().playEffect(kEffectWhat);
			endTurn();
		} else {
			pass();
		}
		break;
	case Common::KEYCODE_a:
		attack();
		break;
	case Common::KEYCODE_b:
		board();
		break;
	case Common::KEYCODE_c:
		cast();
		break;
	case Common::KEYCODE_d:
		drop();
		break;
	case Common::KEYCODE_e:
		enterLocation();
		break;
	case Common::KEYCODE_f:
		fire();
		break;
	case Common::KEYCODE_g:
		get();
		break;
	case Common::KEYCODE_i:
		inform();
		break;
	case Common::KEYCODE_k:
		climbLadder();
		break;
	case Common::KEYCODE_n:
		makeNoise();
		break;
	case Common::KEYCODE_o:
		openCoffin();
		break;
	case Common::KEYCODE_r:
		ready();
		break;
	case Common::KEYCODE_s:
		steal();
		break;
	case Common::KEYCODE_t:
		trade();
		break;
	case Common::KEYCODE_u:
		unlock();
		break;
	case Common::KEYCODE_x:
		leaveVehicle();
		break;
	case Common::KEYCODE_y:
		yell();
		break;
	case Common::KEYCODE_z:
		showInventory();
		break;
	case Common::KEYCODE_q:
		askSave();
		break;
	default:
		// Also for the commands that aren't implemented yet
		if (msg.ascii > 0 && msg.ascii < 128) {
			message("ui.huh");
			sound().playEffect(kEffectWhat);
			endTurn();
		}
		break;
	}
	return true;
}

bool TownsOverworld::tick() {
	const uint32 now = g_system->getMillis();
	if (_state != kStateNone && now >= _nextFrameTime) {
		_nextFrameTime = now + FRAME_MILLIS;
		if (_shopNameTime && now >= _shopNameTime)
			showShopName2();
		animate();
		if (_state == kStateWalk && ++_idleFrames >= IDLE_FRAMES)
			pass();
	}
	return TownsGameView::tick();
}

} // namespace Views
} // namespace Ultima1
} // namespace Ultima
