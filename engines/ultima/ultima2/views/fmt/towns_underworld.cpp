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

#include "common/algorithm.h"
#include "common/util.h"
#include "ultima/ultima2/towns_music.h"

namespace Ultima {
namespace Ultima2 {
namespace Views {

using Data::TownsDungeon;
using Data::TownsDungeonSquare;

static const int FRAME_COLOR = 13;
static const int LIGHT_TURNS = 48;
static const int TRAP_CHANCE = 256;
static const int TRAP_DAMAGE = 100;
static const int MONSTER_SIGHT = 6;

// Chests. The levels alternate between weapons and armour.
static const int CHEST_CHANCE = 4;			// Out of 16
static const int CHEST_ITEMS = 3;

static int getSign(int value) {
	return value == 0 ? 0 : (value < 0 ? -1 : 1);
}

void TownsOverworld::enterDungeon(const Data::TownsPlace &place) {
	Data::TownsCharacter &c = player();
	message(place._kind == Data::TMAP_TOWER ? "command.enter_tower" : "command.enter_dungeon");

	c._armsParalyzed = 0;
	c._legsParalyzed = 0;
	c._mapKind = place._kind;
	c._worldX = c._x;
	c._worldY = c._y;
	_light = 0;
	_timeStopped = 0;
	_effects.clear();

	_dungeon.enter(place, _map.getDungeonMap(place._map));
	_headingBox = createBox(95, 401, 180, 20, 20, 0, 15, 15, 10);
	_levelBox = createBox(152, 25, 68, 20, 7, 0, 11, 14, 9);
	sound().playTune(kTuneDungeon);
}

void TownsOverworld::leaveDungeon() {
	_messageBox->advanceLine();
	message(_dungeon.isTower() ? "dungeon.you_exited_the_tower" :
		"dungeon.you_exited_the_dungeon");
	player()._torch = _light;
	closeDungeon();
	returnToWorld();
}

void TownsOverworld::closeDungeon() {
	if (!_dungeon.isActive())
		return;

	_dungeon.leave();
	_light = 0;
	_headingBox->hide(FRAME_COLOR);
	_levelBox->hide(FRAME_COLOR);
	delete _headingBox;
	delete _levelBox;
	_headingBox = nullptr;
	_levelBox = nullptr;
}

void TownsOverworld::drawDungeon() {
	const int ROWS = Shared::TownsDungeonScene::kRows;
	const int COLUMNS = Shared::TownsDungeonScene::kColumns;

	if (_light == 0 && player().getCheatMode() != Data::TCHEAT_DUNGEON_MASTER) {
		Common::fill(_viewPixels.begin(), _viewPixels.end(), 0);
		return;
	}

	Shared::TownsDungeonScene scene;
	for (int row = 0; row < ROWS; ++row) {
		for (int column = 0; column < COLUMNS; ++column)
			scene._tiles[row][column] = _dungeon.getTile(ROWS - 1 - row, column - COLUMNS / 2);
	}
	scene._monsterDistance = _dungeon.findVisibleMonster();
	if (scene._monsterDistance != 0)
		scene._monsterType = _dungeon.squareAhead(scene._monsterDistance)._monster;
	_dungeonView.draw(&_viewPixels[0], kViewSize, scene);
}

void TownsOverworld::drawDungeonStatus() {
	// In the order of TownsDirection
	static const char *const DIRECTION_KEYS[] = {
		"dungeon.north", "dungeon.east", "dungeon.south", "dungeon.west"
	};
	const bool isShort = _dungeon.level() < 10;

	printAt(*_headingBox, 0, 0, "dungeon.head");
	printAt(*_headingBox, 10, 0, DIRECTION_KEYS[_dungeon.direction()]);

	_levelBox->applyFont();
	_levelBox->fillArea(0, 0, 6, 0);
	printAt(*_levelBox, 0, 0, isShort ? "dungeon.level_wide" : "dungeon.level");
	printNumber(*_levelBox, _dungeon.level(), isShort ? 1 : 2);
}

void TownsOverworld::handleDungeonCommand(const KeypressMessage &msg) {
	switch (msg.keycode) {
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
	case Common::KEYCODE_p:
	case Common::KEYCODE_RETURN:
	case Common::KEYCODE_KP_ENTER:
	case Common::KEYCODE_ESCAPE:
		message("move.pass");
		break;
	case Common::KEYCODE_a:
		attackInDungeon();
		break;
	case Common::KEYCODE_c:
		cast();
		break;
	case Common::KEYCODE_d:
		climb(false);
		break;
	case Common::KEYCODE_g:
		getChest();
		break;
	case Common::KEYCODE_i:
		igniteTorch();
		break;
	case Common::KEYCODE_k:
		climb(true);
		break;
	case Common::KEYCODE_m:
		openSpellList();
		break;
	case Common::KEYCODE_n:
		negateTime();
		break;
	case Common::KEYCODE_r:
		openReadyList(kStateReadyWeapon);
		break;
	case Common::KEYCODE_v:
		viewMap();
		break;
	case Common::KEYCODE_w:
		openReadyList(kStateReadyArmour);
		break;
	case Common::KEYCODE_y:
		openYell();
		break;
	case Common::KEYCODE_z:
		openZtats();
		break;
	case Common::KEYCODE_SLASH:
	case Common::KEYCODE_KP_DIVIDE:
		// Takes no time
		openValuePage((_valuePage + 1) % kPageCount);
		return;
	default:
		if (msg.ascii == 0)
			return;
		sound().playEffect(Shared::kEffectFuzz);
		message("dungeon.not_dungeon_cmd");
		break;
	}

	_isMove = false;
	if (_state == kStateCommand)
		endTurn();
}

void TownsOverworld::turnInDungeon(int quarters, const char *key) {
	_dungeon.turn(quarters);
	message(key);
}

void TownsOverworld::stepInDungeon() {
	message("dungeon.forward");

	const TownsDungeonSquare &square = _dungeon.squareAhead(1);
	if (square._monster != Data::TDMONSTER_NONE) {
		sound().playEffect(Shared::kEffectBump);
		message("dungeon.the_enemy_blocks_you");
		return;
	}
	switch (square._tile) {
	case Shared::TDUNGEON_WALL:
		sound().playEffect(Shared::kEffectBump);
		message("dungeon.wall_blocks_your_way");
		return;
	case Shared::TDUNGEON_DOOR:
		sound().playEffect(Shared::kEffectDoor);
		message("dungeon.opened_the_door");
		break;
	case Shared::TDUNGEON_SECRET_DOOR:
		sound().playEffect(Shared::kEffectDoor);
		message("dungeon.you_found_a_corridor_in");
		break;
	default:
		break;
	}

	_dungeon.stepForward(1);
	if (getRandomNumber(TRAP_CHANCE - 1) == 0)
		useTrap();
}

void TownsOverworld::useTrap() {
	Data::TownsCharacter &c = player();
	sound().playEffect(Shared::kEffectHit);
	message("dungeon.argh_a_trap");
	_light = 0;
	if (c._tools > 0) {
		message("dungeon.escaped_by_use_of_tools");
		--c._tools;
	} else {
		damagePlayer(TRAP_DAMAGE);
	}
}

void TownsOverworld::climb(bool isUp) {
	const int content = TownsDungeon::getContent(_dungeon.squareAhead(0));
	const int ladder = isUp ? Shared::TDUNGEON_LADDER_UP : Shared::TDUNGEON_LADDER_DOWN;

	message(isUp ? "dungeon.klimb" : "dungeon.descend");
	if (content != ladder && content != Shared::TDUNGEON_LADDER_BOTH) {
		sound().playEffect(Shared::kEffectFuzz);
		message("dungeon.not_here");
		return;
	}

	const int level = _dungeon.level() + (isUp == _dungeon.isTower() ? 1 : -1);
	if (level < 1) {
		leaveDungeon();
		return;
	}
	_dungeon.changeLevel(level);
	message(isUp ? "dungeon.go_upstairs" : "dungeon.go_downstairs");
}

void TownsOverworld::igniteTorch() {
	Data::TownsCharacter &c = player();
	message("command.ignite_a_torch");
	if (!_dungeon.isActive()) {
		message("command.not_here");
	} else if (c._torches < 1) {
		sound().playEffect(Shared::kEffectBump);
		message("command.oops_too_few_torches");
	} else {
		--c._torches;
		_light = LIGHT_TURNS;
	}
}

void TownsOverworld::getChest() {
	Data::TownsCharacter &c = player();
	TownsDungeonSquare &square = _dungeon.squareAhead(0);

	printText("get.get");
	if (square._tile != Shared::TDUNGEON_CHEST) {
		sound().playEffect(Shared::kEffectFuzz);
		message("get.chest_question");
		return;
	}
	square._tile = Shared::TDUNGEON_FLOOR;
	message("get.chest");
	message("get.it_contains");

	const int level = _dungeon.level();
	if (level == TownsDungeon::kLevels) {
		if (getRandomNumber(9) < 2) {
			sound().playEffect(Shared::kEffectFuzz);
			message("get.empty_chest");
		} else {
			message("get.you_found_a_trilithium");
			addItems(c._items[Data::TITEM_TRI_LITHIUM], 1);
		}
	} else if (getRandomNumber(15) < CHEST_CHANCE) {
		takeEquipment(level % 2 == 1);
	} else if (getRandomNumber(15) < CHEST_CHANCE) {
		const int item = getRandomNumber(Data::TITEM_GREEN_IDOL);
		// Nothing for the number of the ring
		if (item == Data::TITEM_RING) {
			sound().playEffect(Shared::kEffectFuzz);
			message("get.empty");
		} else {
			printText(Data::TownsItems::getItemKey(item));
			message("get.got");
			addItems(c._items[item], CHEST_ITEMS);
		}
	} else {
		const int gold = level * 8 + getRandomNumber(level * 2) + 48;
		printText("get.oh");
		printNumber(*_messageBox, gold, 3);
		message("get.gold");
		addGold(gold);
	}
}

void TownsOverworld::openSpellList() {
	static const char *const LIST_KEYS[] = {
		"ready.magic", "ready.spells1", "ready.spells2", "ready.spells3", "ready.spells4"
	};
	for (const char *key : LIST_KEYS)
		message(key);
	printText("ready.which_spell");
	_state = kStateReadySpell;
}

void TownsOverworld::handleSpellKey(const KeypressMessage &msg) {
	Data::TownsCharacter &c = player();
	const int spell = msg.keycode - Common::KEYCODE_a;

	if (msg.keycode == Common::KEYCODE_ESCAPE) {
		message("ready.pass");
	} else if (spell < 0 || spell >= Data::TOWNS_SPELL_COUNT) {
		if (msg.ascii != 0)
			sound().playEffect(Shared::kEffectWhat);
		return;
	} else {
		message(Data::TownsItems::getSpellKey(spell));
		if (spell != Data::TSPELL_NONE && c._spells[spell] <= 0) {
			sound().playEffect(Shared::kEffectBump);
			message("ready.no_more_left");
		} else {
			c._readySpell = spell;
			message("ready.ok");
		}
	}
	runAction(nullptr);
}

void TownsOverworld::cast() {
	Data::TownsCharacter &c = player();
	const int spell = c._readySpell;
	int &staffs = c._items[Data::TITEM_STAFF];
	int &wands = c._items[Data::TITEM_WAND];

	printText("spell_cast.cast_spell");
	if (spell == Data::TSPELL_NONE) {
		_messageBox->advanceLine();
		message("spell_cast.miss_not_ready_set_m");
		return;
	}
	message(Data::TownsItems::getSpellKey(spell));
	if (staffs <= 0 && wands <= 0) {
		sound().playEffect(Shared::kEffectFuzz);
		message("spell_cast.need_wand_or_staff");
		return;
	}
	if (c._spells[spell] <= 0) {
		sound().playEffect(Shared::kEffectBump);
		message("spell_cast.no_spell");
		return;
	}

	--c._spells[spell];
	sound().playEffect(Shared::kEffectCast);
	if (!_dungeon.isActive()) {
		sound().playEffect(Shared::kEffectFuzz);
		message("spell_cast.no_effect_here");
		return;
	}
	useSpell(spell);

	if (getRandomNumber(32) == 0) {
		const bool isStaff = getRandomNumber(9) < 5;
		int &count = isStaff ? staffs : wands;
		if (count > 0) {
			--count;
			sound().playEffect(Shared::kEffectBump);
			message(isStaff ? "spell_cast.staff_destroyed" : "spell_cast.wand_destroyed");
		}
	}
}

void TownsOverworld::useSpell(int spell) {
	switch (spell) {
	case Data::TSPELL_LIGHT:
		_light = LIGHT_TURNS;
		break;
	case Data::TSPELL_DOWN_LADDER:
		changeLevelBySpell(_dungeon.isTower() ? -1 : 1);
		break;
	case Data::TSPELL_UP_LADDER:
		changeLevelBySpell(_dungeon.isTower() ? 1 : -1);
		break;
	case Data::TSPELL_PASS_WALL:
		passWall();
		break;
	case Data::TSPELL_SURFACE:
		sound().playEffect(Shared::kEffectCast);
		leaveDungeon();
		break;
	case Data::TSPELL_PRAYER:
		if (getRandomNumber(9) < 5) {
			sound().playEffect(Shared::kEffectFuzz);
			message("spell_cast.failed");
		} else {
			castAtMonster(Data::TSPELL_KILL);
		}
		break;
	case Data::TSPELL_BLINK:
		_dungeon.teleport();
		message("spell_cast.where");
		break;
	default:
		castAtMonster(spell);
		break;
	}
}

void TownsOverworld::changeLevelBySpell(int delta) {
	const int level = _dungeon.level() + delta;
	sound().playEffect(Shared::kEffectCast);
	if (level < 1) {
		leaveDungeon();
	} else if (level > TownsDungeon::kLevels) {
		message("spell_cast.failed");
	} else {
		_dungeon.changeLevel(level);
		_dungeon.teleport();
		message("spell_cast.where");
	}
}

void TownsOverworld::passWall() {
	const int DISTANCE = 2;
	if (TownsDungeon::getContent(_dungeon.squareAhead(DISTANCE)) == Shared::TDUNGEON_FLOOR) {
		_dungeon.stepForward(DISTANCE);
	} else {
		sound().playEffect(Shared::kEffectFuzz);
		message("spell_cast.failed");
	}
}

void TownsOverworld::castAtMonster(int spell) {
	const bool isMissile = spell == Data::TSPELL_MAGIC_MISSILE;
	if (_dungeon.findTarget(1) == 0) {
		sound().playEffect(Shared::kEffectFuzz);
		message(isMissile ? "spell_cast.missile_not_here" : "spell_cast.kill_not_here");
		return;
	}
	message(isMissile ? "spell_cast.light_bow" : "spell_cast.the_air_froze");
	hitDungeonMonster(Shared::kEffectSpell, 100,
		isMissile ? player()._experience / 50 + 30 : -1, 1);
}

void TownsOverworld::attackInDungeon() {
	const int MIN_DAMAGE = 2;
	Data::TownsCharacter &c = player();

	printText("dungeon_combat.attack_with");
	printText(Data::TownsItems::getWeaponKey(c._readyWeapon));
	message("dungeon_combat.attack_end");

	sound().playEffect(Shared::kEffectSpell);
	const int distance = _dungeon.findTarget(Data::TownsItems::getRange(c._readyWeapon));
	if (distance == 0) {
		message("dungeon_combat.not_here");
		sound().playEffect(Shared::kEffectFuzz);
	} else {
		// The original has the same sound for all weapons here
		const int maxDamage = MAX(c._readyWeapon * 8 + c._strength, MIN_DAMAGE);
		hitDungeonMonster(Shared::kEffectSpell, c._agility + 30,
			getRandomNumber(maxDamage - MIN_DAMAGE) + MIN_DAMAGE, distance);
	}

	if (getRandomNumber(512) == 0 && c._readyWeapon != Data::TWEAPON_HANDS) {
		sound().playEffect(Shared::kEffectBump);
		message("dungeon_combat.ouch_your_weapon_destroyed");
		--c._weapons[c._readyWeapon];
		c._readyWeapon = Data::TWEAPON_HANDS;
	}
}

void TownsOverworld::hitDungeonMonster(Shared::TownsEffect effect, int chance, int damage,
		int distance) {
	TownsDungeonSquare &square = _dungeon.squareAhead(distance);
	// One can't fight from one door to the next
	const bool isBlocked = square._tile == Shared::TDUNGEON_DOOR &&
		_dungeon.getTile(0, 0) == Shared::TDUNGEON_DOOR;

	sound().playEffect(effect);
	if ((isBlocked || chance < getRandomNumber(99) + 1) &&
			player().getCheatMode() != Data::TCHEAT_DUNGEON_MASTER) {
		message("dungeon_combat.missed_monster");
		sound().playEffect(Shared::kEffectFuzz);
		return;
	}

	message("dungeon_combat.hit_monster");
	sound().playEffect(Shared::kEffectHit);
	if (damage >= 0 && damage < square._hits) {
		sound().playEffect(Shared::kEffectHit);
		printNumber(*_messageBox, damage, 5);
		message("dungeon_combat.hits");
		square._hits -= damage;
	} else {
		defeatDungeonMonster(square);
	}
}

void TownsOverworld::defeatDungeonMonster(TownsDungeonSquare &square) {
	Data::TownsCharacter &c = player();
	const int type = square._monster;
	const int level = _dungeon.level();

	printDungeonMonster(type);
	message("dungeon_combat.killed");
	if (type == Data::TDMONSTER_THIEF && getRandomNumber(128) < 32) {
		int item = getRandomNumber(Data::TITEM_TRI_LITHIUM);
		if (item == Data::TITEM_RING || item == Data::TITEM_TRI_LITHIUM) {
			// Something for the next vehicle instead
			if (_lastVehicle == Data::TVEHICLE_PLANE)
				item = getRandomNumber(9) < 5 ? Data::TITEM_SKULL_KEY : Data::TITEM_BRASS_BUTTON;
			else if (_lastVehicle == Data::TVEHICLE_ROCKET)
				item = Data::TITEM_ANKH;
			else
				item = Data::TITEM_BLUE_TASSLE;
		}
		printText(Data::TownsItems::getItemKey(item));
		message("dungeon_combat.picked_up");
		addItems(c._items[item], 1);
	}

	const int gold = getRandomNumber(type) + level * 4 + 16;
	const int experience = getRandomNumber(level + 2, level * 2 + 10);
	printText("dungeon_combat.exp");
	printNumber(*_messageBox, experience, 3);
	addExperience(experience);
	printText("dungeon_combat.gold");
	printNumber(*_messageBox, gold, 3);
	_messageBox->advanceLine();
	addGold(gold);

	_dungeon.killMonster(square);
}

void TownsOverworld::moveDungeonMonsters() {
	const Data::TownsCharacter &c = player();
	// The original doesn't reset this for each monster. Those straight north
	// or south of the player only come closer if the one before didn't move.
	bool hasMoved = false;

	for (int x = 1; x < TownsDungeon::kSize; ++x) {
		for (int y = 1; y < TownsDungeon::kSize; ++y) {
			const TownsDungeonSquare &square = _dungeon.square(x, y);
			if (square._monster != Data::TDMONSTER_NONE && !square._hasMoved) {
				const int deltaX = _dungeon.x() - x;
				const int deltaY = _dungeon.y() - y;
				const int distance = ABS(deltaX) + ABS(deltaY);
				if (distance == 1) {
					dungeonMonsterAttack(square);
				} else if (distance <= MONSTER_SIGHT) {
					if (deltaX != 0)
						hasMoved = _dungeon.moveMonster(x, y, getSign(deltaX), 0);
					if (!hasMoved && deltaY != 0)
						hasMoved = _dungeon.moveMonster(x, y, 0, getSign(deltaY));
				}
			}
			// The hungry are nearly left alone
			if (c._hits < 1 || c._food < 1)
				break;
		}
	}

	for (int x = 1; x < TownsDungeon::kSize; ++x) {
		for (int y = 1; y < TownsDungeon::kSize; ++y)
			_dungeon.square(x, y)._hasMoved = false;
	}
}

void TownsOverworld::dungeonMonsterAttack(const TownsDungeonSquare &square) {
	Data::TownsCharacter &c = player();
	const int type = square._monster;
	const int level = _dungeon.level();
	const byte tile = _dungeon.getTile(0, 0);
	if (square._tile == Shared::TDUNGEON_DOOR &&
			(tile == Shared::TDUNGEON_DOOR || tile == Shared::TDUNGEON_SECRET_DOOR))
		return;

	sound().playEffect(Shared::kEffectMonster);
	printDungeonMonster(type);
	message("dungeon_combat.attacked");
	const int defence = c._readyArmour * 8 + c._stamina / 2 + 40 - level;
	if (getRandomNumber(254) + 1 <= defence ||
			c.getCheatMode() == Data::TCHEAT_DUNGEON_MASTER) {
		message("dungeon_combat.miss");
		return;
	}

	const int damage = getRandomNumber(8) + (level + type) * 2;
	const int chance = getRandomNumber(254) + 1;
	if (type == Data::TDMONSTER_GELATINOUS_CUBE &&
			c._readyArmour != Data::TARMOUR_SKIN && chance < 32) {
		sound().playEffect(Shared::kEffectBump);
		message("dungeon_combat.ouch_your_armour_destroyed");
		--c._armour[c._readyArmour];
		c._readyArmour = Data::TARMOUR_SKIN;
		return;
	}
	if (type == Data::TDMONSTER_GREMLIN) {
		message("dungeon_combat.gremlins_stoled_something");
		c._food /= 2;
		return;
	}
	if (type == Data::TDMONSTER_MIND_WHIPPER && chance < 128) {
		message("dungeon_combat.mind_attack");
		c._intelligence = c._intelligence / 2 + 5;
		return;
	}

	if (type == Data::TDMONSTER_THIEF) {
		for (int weapon = 1; weapon < Data::TOWNS_WEAPON_COUNT; ++weapon) {
			if (c._weapons[weapon] == 0 || c._readyWeapon == weapon)
				continue;
			printText(Data::TownsItems::getWeaponKey(weapon));
			message("dungeon_combat.cut_by_thief");
			--c._weapons[weapon];
			break;
		}
	}

	// Poison never works in the original, as only the paralyzed can get it
	sound().playEffect(Shared::kEffectBump);
	message("dungeon_combat.hit_you");
	printNumber(*_messageBox, damage, 5);
	message("dungeon_combat.damaged");
	damagePlayer(damage);
}

void TownsOverworld::printDungeonMonster(int type) {
	message(Data::TownsMonsters::getDungeonNameKey(type));
}

} // namespace Views
} // namespace Ultima2
} // namespace Ultima
