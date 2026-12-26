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

namespace Ultima {
namespace Ultima2 {
namespace Views {

// Sprites of the shots and what they end with
static const int CANNON_BALL = 0x7c;
static const int CANNON_BALL_FRAMES = 6;
static const int FIRE_SHOT = 0x7e;
static const int SPELL_SHOT = 0x84;
static const int BURST_FRAMES = 3;		// After the sprite of the shot
static const int HIT_SPRITE = 0x87;

static const int SHOT_RANGE = 3;
static const int CANNON_MISS_PIRATES = 50;
static const int CANNON_MISS_OTHERS = 75;

static const int MAX_TORCHES = 999;
static const int MAX_GOLD = 9999;
static const int MAX_EXPERIENCE = 9999;
static const int RICH = 1000;			// Gets less gold from the monsters

static const int MAX_PARALYZED_TURNS = 5;
static const int MISSILE_DAMAGE = 10;
static const int CANNON_DAMAGE = 16;
static const int DRAGON_DAMAGE = 50;
static const int MINAX_DAMAGE = 100;
static const int MINAX_RANGE = 3;

static const uint32 VICTORY_MILLIS = 2000;

// Slots for new monsters. The others are only filled at the start.
static const int ERA_SPAWNS = 12;
static const int PLANET_SPAWNS = 6;
static const int SPAWN_TRIES = 9;

static const char *const WEAPON_LIST_KEYS[] = {
	"ready.weapons1", "ready.weapons2", "ready.weapons3", "ready.weapons4"
};

static const char *const ARMOUR_LIST_KEYS[] = {
	"ready.armours1", "ready.armours2", "ready.armours3", "ready.armours4"
};

static int getStep(int from, int to) {
	return from == to ? 0 : (from < to ? 1 : -1);
}

void TownsOverworld::attack() {
	const Data::TownsCharacter &c = player();
	if (c._armsParalyzed > 0) {
		message("attack.attack");
		sound().playEffect(Shared::kEffectFuzz);
		message("attack.arm_paralized");
		return;
	}

	printText("attack.attack_with");
	printText(Data::TownsItems::getWeaponKey(c._readyWeapon));
	printText("attack.attack_end");
	if (getObject(c._x, c._y) == Data::TOBJECT_PIRATES) {
		// The player stands on their ship
		_messageBox->advanceLine();
		strike(0, 0);
	} else {
		askDirection(kUseAttack);
	}
}

void TownsOverworld::strike(int deltaX, int deltaY) {
	const Data::TownsCharacter &c = player();
	Data::TownsMonster *monster = worlds().findMonster(mapNumber(),
		Data::TownsMap::wrap(c._x + deltaX), Data::TownsMap::wrap(c._y + deltaY));
	if (!monster) {
		sound().playEffect(Shared::kEffectFuzz);
		message("attack.no_one_there");
		return;
	}

	sound().playEffect(Data::TownsItems::getSoundEffect(c._readyWeapon));
	addEffect(kViewCenter + deltaX, kViewCenter + deltaY, HIT_SPRITE);
	if (getRandomNumber(128) <= c._agility + 20) {
		damageMonster(*monster);
	} else {
		sound().playEffect(Shared::kEffectBump);
		message("attack.miss");
	}
}

void TownsOverworld::damageMonster(Data::TownsMonster &monster) {
	const Data::TownsCharacter &c = player();
	const int damage = getRandomNumber(c._agility) +
		(c._readyWeapon * 8 + c._strength) / 4;

	printText("attack.damage");
	printNumber(*_messageBox, damage, 4);
	message("attack.damage_end");
	monster._hits -= damage;
	if (c.getCheatMode() != Data::TCHEAT_NONE) {
		if (monster._hits < 1) {
			message("attack.critical_hit");
		} else {
			printNumber(*_messageBox, monster._hits, 4);
			message("attack.hits_left");
		}
	}
	if (monster._hits < 1)
		defeatMonster(monster);
	else if (monster._type == Data::TMONSTER_MINAX)
		moveMinax(monster);
}

void TownsOverworld::defeatMonster(Data::TownsMonster &monster) {
	const int type = monster._type;
	const int hits = Data::TownsMonsters::getInfo(type)->_hits;
	Data::TownsCharacter &c = player();

	for (int i = 0; i < 3; ++i)
		sound().playEffect(Shared::kEffectHit);
	if (type == Data::TMONSTER_MINAX) {
		message("attack.you_defeated_minax");
		win();
		return;
	}
	printText("attack.you_defeated");
	printText(Data::TownsMonsters::getNameKey(monster._tile));
	message("attack.defeated_end");
	giveReward(type);

	const int gold = getRandomNumber(8) + (c._gold < RICH ? hits / 4 + 8 : hits / 6 + 2);
	printText("attack.gold");
	printNumber(*_messageBox, gold, 3);
	message("attack.gold_end");
	addGold(gold);

	const int experience = getRandomNumber(3) + hits / 10 + 1;
	printText("attack.exp");
	printNumber(*_messageBox, experience, 3);
	message("attack.got");
	addExperience(experience);

	removeMonster(monster, type == Data::TMONSTER_PIRATES ?
		Data::TOBJECT_FRIGATE_1 : Data::TOBJECT_NONE);

	alarmMonsters();
}

void TownsOverworld::alarmMonsters() {
	// In most places these are the guards
	const int ALARMED = 8;
	Data::TownsMonster *monsters = worlds().monsters(mapNumber());
	for (int i = 0; i < ALARMED; ++i) {
		if (monsters[i]._type != Data::TMONSTER_NONE)
			monsters[i]._state = Data::TSTATE_ATTACKS;
	}
}

void TownsOverworld::moveMinax(Data::TownsMonster &minax) {
	sound().playEffect(Shared::kEffectSwell);
	startFlash(kFlashSpell);
	worlds().setObject(mapNumber(), minax._x, minax._y, Data::TOBJECT_NONE);
	SWAP(minax._x, minax._y);
	worlds().setObject(mapNumber(), minax._x, minax._y, minax._tile);
	minax._state = Data::TSTATE_STANDS;
	message("attack.shes_gone");
}

void TownsOverworld::minaxAttack(const Data::TownsMonster &minax) {
	const Data::TownsCharacter &c = player();
	if (ABS(minax._x - c._x) > MINAX_RANGE || ABS(minax._y - c._y) > MINAX_RANGE)
		return;

	sound().playEffect(Shared::kEffectCast);
	startFlash(kFlashSpell);
	message("enemy.minax_cries_die_fool");
	sound().playEffect(Shared::kEffectHit);
	damagePlayer(MINAX_DAMAGE);
}

void TownsOverworld::win() {
	for (int i = 0; i < 3; ++i)
		sound().playEffect(Shared::kEffectHit);
	startFlash(kFlashVictory);
	_state = kStateVictory;
	_nextStepTime = g_system->getMillis() + VICTORY_MILLIS;
}

void TownsOverworld::giveReward(int type) {
	Data::TownsCharacter &c = player();

	switch (type) {
	case Data::TMONSTER_GUARD:
		message("attack.you_got_keys");
		addItems(c._keys, 2);
		break;
	case Data::TMONSTER_FIGHTER:
		if (getRandomNumber(15) < 4) {
			message("attack.you_got_a_helm");
			addItems(c._items[Data::TITEM_HELM], 1);
		} else {
			const int torches = getRandomNumber(3) + 1;
			printNumber(*_messageBox, torches, 3);
			message("attack.torches");
			addItems(c._torches, torches, MAX_TORCHES);
		}
		break;
	case Data::TMONSTER_WIZARD:
		if (getRandomNumber(9) < 5) {
			message("attack.magic_wand");
			addItems(c._items[Data::TITEM_WAND], 1);
		} else {
			message("attack.magic_staff");
			addItems(c._items[Data::TITEM_STAFF], 1);
		}
		break;
	case Data::TMONSTER_THIEF:
		if (getRandomNumber(15) < 4) {
			message("attack.you_got_tools");
			addItems(c._tools, 1);
		} else {
			const int item = getRandomNumber(Data::TITEM_GREEN_IDOL);
			// Nothing for the number of the ring
			if (item != Data::TITEM_RING) {
				addItems(c._items[item], getRandomNumber(2) + 2);
				printText(Data::TownsItems::getItemKey(item));
				message("attack.got");
			}
		}
		break;
	default:
		break;
	}
}

void TownsOverworld::removeMonster(Data::TownsMonster &monster, int object) {
	worlds().setObject(mapNumber(), monster._x, monster._y, object);
	monster = Data::TownsMonster();
}

void TownsOverworld::addGold(int amount) {
	int &gold = player()._gold;
	const bool isTooMuch = gold + amount > MAX_GOLD;
	addItems(gold, amount, MAX_GOLD);
	if (isTooMuch) {
		sound().playEffect(Shared::kEffectFuzz);
		message("turn.too_much_gold");
	}
}

void TownsOverworld::addItems(int &count, int amount, int limit) {
	count = MIN(count + amount, limit);
}

void TownsOverworld::addExperience(int amount) {
	addItems(player()._experience, amount, MAX_EXPERIENCE);
}

void TownsOverworld::fire() {
	printText("command.fire");
	if (player()._shape == Data::TVEHICLE_FRIGATE) {
		askDirection(kUseFire);
		return;
	}
	_messageBox->advanceLine();
	sound().playEffect(Shared::kEffectWhat);
	message("command.what");
	message("command.not_onboard");
}

void TownsOverworld::fireCannon(int deltaX, int deltaY) {
	const Data::TownsCharacter &c = player();
	int distance = 0;
	Data::TownsMonster *monster = nullptr;

	sound().playEffect(Shared::kEffectFire);
	while (distance < SHOT_RANGE && !monster) {
		++distance;
		const int x = Data::TownsMap::wrap(c._x + deltaX * distance);
		const int y = Data::TownsMap::wrap(c._y + deltaY * distance);
		addEffect(kViewCenter + deltaX * distance, kViewCenter + deltaY * distance, CANNON_BALL);
		if (_map.getTerrain(x, y) == Data::TTILE_MOUNTAIN)
			break;
		monster = worlds().findMonster(mapNumber(), x, y);
	}

	const int missChance = monster && monster->_type == Data::TMONSTER_PIRATES ?
		CANNON_MISS_PIRATES : CANNON_MISS_OTHERS;
	const bool isHit = monster && getRandomNumber(100) >= missChance;
	const int frames = isHit ? CANNON_BALL_FRAMES : BURST_FRAMES;
	for (int i = 0; i < frames; ++i)
		addEffect(kViewCenter + deltaX * distance, kViewCenter + deltaY * distance,
			CANNON_BALL + i);

	if (isHit) {
		sound().playEffect(Shared::kEffectHit);
		printText(Data::TownsMonsters::getInfo(monster->_type)->_typeKey);
		message("command.killed");
		removeMonster(*monster);
	} else {
		message("command.miss");
	}
}

void TownsOverworld::addEffect(int x, int y, int sprite) {
	const Effect effect = { x, y, sprite };
	_effects.push_back(effect);
}

void TownsOverworld::openReadyList(State state) {
	const bool isWeapon = state == kStateReadyWeapon;
	message(isWeapon ? "ready.ready_a_weapon" : "ready.wear_an_armour");
	for (const char *key : isWeapon ? WEAPON_LIST_KEYS : ARMOUR_LIST_KEYS)
		message(key);
	printText(isWeapon ? "ready.which_weapon" : "ready.which_armour");
	_state = state;
}

void TownsOverworld::handleReadyKey(const KeypressMessage &msg) {
	Data::TownsCharacter &c = player();
	const bool isWeapon = _state == kStateReadyWeapon;
	const int count = isWeapon ? Data::TOWNS_WEAPON_COUNT : Data::TOWNS_ARMOUR_COUNT;
	const int item = msg.keycode - Common::KEYCODE_a;

	if (msg.keycode == Common::KEYCODE_ESCAPE) {
		message("ready.pass");
	} else if (item < 0 || item >= count) {
		if (msg.ascii != 0)
			sound().playEffect(Shared::kEffectWhat);
		return;
	} else {
		const int owned = isWeapon ? c._weapons[item] : c._armour[item];
		message(isWeapon ? Data::TownsItems::getWeaponKey(item) :
			Data::TownsItems::getArmourKey(item));

		if ((isWeapon ? c._agility : c._strength) < Data::TownsItems::getRequirement(item)) {
			sound().playEffect(Shared::kEffectFuzz);
			message(isWeapon ? "ready.not_agile" : "ready.not_strong");
		} else if (item != 0 && owned <= 0) {
			sound().playEffect(Shared::kEffectBump);
			message("ready.not_owned");
		} else {
			(isWeapon ? c._readyWeapon : c._readyArmour) = item;
			message("ready.ready");
		}
	}

	_state = kStateCommand;
	endTurn();
}

void TownsOverworld::moveMonsters() {
	const Data::TownsCharacter &c = player();
	const bool isPlace = _map.place() != nullptr;
	Data::TownsMonster *monsters = worlds().monsters(mapNumber());

	for (int i = 0; i < Data::TOWNS_MAX_PEOPLE; ++i) {
		Data::TownsMonster &monster = monsters[i];
		if (monster._type == Data::TMONSTER_NONE)
			continue;

		if (isPlace && monster._type == Data::TMONSTER_MINAX)
			minaxAttack(monster);

		const bool attacks = monster._state == Data::TSTATE_ATTACKS;
		int x, y;
		if (isPlace && monster._state == Data::TSTATE_STANDS)
			continue;
		if (isPlace && monster._state == Data::TSTATE_WANDERS) {
			if (getRandomNumber(9) <= 4)
				continue;
			x = monster._x + getRandomNumber(98) % 3 - 1;
			y = monster._y + getRandomNumber(98) % 3 - 1;
			if (_map.isEdge(x, y))
				continue;
		} else {
			x = monster._x + getStep(monster._x, c._x);
			y = monster._y + getStep(monster._y, c._y);
			if (x == c._x && y == c._y) {
				// The others wait for their turn
				if (attacks || !isPlace)
					monsterAttack(monster);
				return;
			}
		}

		const int steps[][2] = { { x, y }, { x, monster._y }, { monster._x, y } };
		const int *step = nullptr;
		for (int s = 0; s < ARRAYSIZE(steps) && !step; ++s) {
			if (canMonsterMove(monster, steps[s][0], steps[s][1]))
				step = steps[s];
		}

		// It always tries to shoot when it can't move
		if (attacks && (!step || getRandomNumber(9) <= 2) && monsterShoot(monster))
			continue;
		if (!step || c.getCheatMode() == Data::TCHEAT_DUNGEON_MASTER)
			continue;

		worlds().setObject(mapNumber(), monster._x, monster._y, Data::TOBJECT_NONE);
		monster._x = step[0];
		monster._y = step[1];
		worlds().setObject(mapNumber(), monster._x, monster._y, monster._tile);
	}
}

bool TownsOverworld::canMonsterMove(const Data::TownsMonster &monster, int x, int y) const {
	const Data::TownsCharacter &c = player();
	if ((x == c._x && y == c._y) || getObject(x, y) != Data::TOBJECT_NONE)
		return false;

	const byte tile = _map.getTerrain(x, y);
	if (monster._type == Data::TMONSTER_SEA_SERPENT || monster._type == Data::TMONSTER_PIRATES)
		return tile == Data::TTILE_WATER;
	return tile == Data::TTILE_GRASS || tile == Data::TTILE_BUSH ||
		tile == Data::TTILE_WOODS || tile == Data::TTILE_FLOOR || tile == Data::TTILE_FLOOR_2;
}

void TownsOverworld::spawnMonster() {
	const Data::TownsCharacter &c = player();
	const int count = _map.world() < Data::TownsWorld::kEras ? ERA_SPAWNS : PLANET_SPAWNS;
	Data::TownsMonster *monsters = worlds().monsters(mapNumber());

	if (getRandomNumber(0x87) >= 0x80)
		return;

	for (int i = 0; i < count; ++i) {
		Data::TownsMonster &monster = monsters[i];
		if (monster._type != Data::TMONSTER_NONE)
			continue;

		const Data::TownsSpawn &spawn = Data::TownsMonsters::getSpawn(getRandomNumber(100));
		bool isFound = false;
		int x = 0;
		int y = 0;
		for (int tries = 0; tries < SPAWN_TRIES && !isFound; ++tries) {
			x = getRandomNumber(Data::TOWNS_MAP_SIZE - 1);
			y = getRandomNumber(Data::TOWNS_MAP_SIZE - 1);
			isFound = getObject(x, y) == Data::TOBJECT_NONE &&
				_map.getTerrain(x, y) == spawn._terrain;
		}
		if (!isFound || x == c._x || y == c._y)
			continue;

		monster._type = spawn._type;
		monster._x = x;
		monster._y = y;
		monster._hits = Data::TownsMonsters::getInfo(spawn._type)->_hits;
		monster._state = Data::TSTATE_ATTACKS;
		monster._tile = spawn._tile;
		worlds().setObject(mapNumber(), x, y, monster._tile);
		return;
	}
}

void TownsOverworld::monsterAttack(const Data::TownsMonster &monster) {
	const Data::TownsCharacter &c = player();
	sound().playEffect(Shared::kEffectMonster);
	if (monster._type == Data::TMONSTER_THIEF)
		stealItem();
	message("enemy.attacked");

	if (getRandomNumber(32) < c._agility / 10 + 1 ||
			getRandomNumber(255) % Data::TOWNS_ARMOUR_COUNT < c._readyArmour) {
		message("enemy.you_parried");
		return;
	}

	addEffect(kViewCenter, kViewCenter, HIT_SPRITE);
	int damage = getRandomNumber(4) + monster._hits / 6 + 1;
	// The monsters are stronger in the castle of Minax
	if (_map.place() && _map.world() == Data::TWORLD_LEGENDS)
		damage *= 2;
	damagePlayer(damage);
	printNumber(*_messageBox, damage, 4);
	message("enemy.points_damaged");
}

void TownsOverworld::stealItem() {
	if (getRandomNumber(255) >= 16)
		return;
	int &count = player()._items[getRandomNumber(Data::TOWNS_ITEM_COUNT - 1)];
	if (count > 0) {
		--count;
		message("enemy.a_thief_stole_something");
	}
}

bool TownsOverworld::monsterShoot(const Data::TownsMonster &monster) {
	const Data::TownsCharacter &c = player();
	int shot;

	switch (monster._type) {
	case Data::TMONSTER_PIRATES:
	case Data::TMONSTER_DRAGON:
		shot = FIRE_SHOT;
		break;
	case Data::TMONSTER_WIZARD:
	case Data::TMONSTER_DEVIL:
	case Data::TMONSTER_DAEMON:
	case Data::TMONSTER_BALRON:
		shot = SPELL_SHOT;
		break;
	default:
		return false;
	}
	if (getRandomNumber(9) <= 4 || ABS(monster._x - c._x) > SHOT_RANGE ||
			ABS(monster._y - c._y) > SHOT_RANGE)
		return false;

	sound().playEffect(shot == FIRE_SHOT ? Shared::kEffectFire : Shared::kEffectCast);
	// It flies straight or diagonally, so it can miss
	const int stepX = getStep(monster._x, c._x);
	const int stepY = getStep(monster._y, c._y);
	int x = monster._x;
	int y = monster._y;
	addEffect(kViewCenter + x - c._x, kViewCenter + y - c._y, shot);
	for (int i = 0; i < SHOT_RANGE; ++i) {
		x += stepX;
		y += stepY;
		addEffect(kViewCenter + x - c._x, kViewCenter + y - c._y, shot);

		const byte tile = _map.getTerrain(x, y);
		if (tile == Data::TTILE_MOUNTAIN || tile == Data::TTILE_WALL)
			return true;
		if (x == c._x && y == c._y) {
			hitByShot(monster._type);
			return true;
		}
	}

	const int burst = monster._type == Data::TMONSTER_PIRATES ? FIRE_SHOT : SPELL_SHOT;
	for (int i = 1; i <= BURST_FRAMES; ++i)
		addEffect(kViewCenter + x - c._x, kViewCenter + y - c._y, burst + i);
	return true;
}

void TownsOverworld::hitByShot(int type) {
	Data::TownsCharacter &c = player();

	switch (type) {
	case Data::TMONSTER_WIZARD:
		message("enemy.magic_missile");
		damagePlayer(MISSILE_DAMAGE);
		break;
	case Data::TMONSTER_DEVIL:
		if (!resistSpell("enemy.arms_paralized", Data::TITEM_CLOAK, "enemy.saved_by_magical_cloak"))
			c._armsParalyzed = getRandomNumber(MAX_PARALYZED_TURNS) + 1;
		break;
	case Data::TMONSTER_DAEMON:
		if (!resistSpell("enemy.legs_paralized", Data::TITEM_BOOTS, "enemy.saved_by_magical_boots"))
			c._legsParalyzed = getRandomNumber(MAX_PARALYZED_TURNS) + 1;
		break;
	case Data::TMONSTER_BALRON:
		if (!resistSpell("enemy.sleep_spell", Data::TITEM_GREEN_IDOL, "enemy.saved_by_idol"))
			c._sleeping = getRandomNumber(MAX_PARALYZED_TURNS) + 2;
		break;
	case Data::TMONSTER_PIRATES:
		message("enemy.pirates_cannon");
		damagePlayer(CANNON_DAMAGE);
		break;
	case Data::TMONSTER_DRAGON:
		message("enemy.dragons_fire");
		damagePlayer(DRAGON_DAMAGE);
		break;
	default:
		break;
	}
}

bool TownsOverworld::resistSpell(const char *spellKey, int item, const char *savedKey) {
	int &count = player()._items[item];
	startFlash(kFlashSpell);
	message(spellKey);
	if (getRandomNumber(256) < 16 || count <= 0)
		return false;
	--count;
	message(savedKey);
	return true;
}

} // namespace Views
} // namespace Ultima2
} // namespace Ultima
