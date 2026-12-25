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

// Attacks, and combat outside of the dungeons, part of the overworld view
#include "ultima/ultima1/views/fmt/towns_overworld.h"

#include "common/util.h"
#include "ultima/ultima1/gfx/fmt/fmtowns_resources.h"

namespace Ultima {
namespace Ultima1 {
namespace Views {

// Sprites of the effects
static const int MONSTER_SHOT = 69;
static const int PLAYER_SHOT = 70;
static const int EXPLOSION = 71;

// In squares, 0 for the weapons that only help with magic
static const byte WEAPON_RANGES[] = { 1, 1, 1, 1, 0, 1, 1, 3, 0, 0, 0, 1, 3, 1, 3, 3 };

void TownsOverworld::attack() {
	const Data::TownsCharacter &c = player();
	message("combat.attack_with");
	print(*_messageBox,
		Common::String::format("weapon_names.weapon%d", c._readyWeapon).c_str());
	message("combat.attack_end");

	const int range = WEAPON_RANGES[c._readyWeapon];
	if (range == 0) {
		message("combat.attack_question");
		sound().playEffect(kEffectWhat);
		endTurn();
		return;
	}
	if (!_dungeon.isActive()) {
		_messageBox->applyFont();
		print(*_messageBox, "combat.direction");
		askDirection(kUseAttack);
		return;
	}

	sound().playEffect(kEffectSpell);
	Data::TownsMonster *monster = _dungeon.findTarget(range);
	if (!monster) {
		message("combat.nothing");
	} else {
		const int damage = getRandomNumber(2, MAX(c._readyWeapon * 8 + c._strength, 2));
		if (getRandomNumber(1, 100) <= c._agility + 50 && _dungeon.canHit(*monster))
			hitMonster(*monster, damage);
		else
			message("combat.missed");
	}
	endTurn();
}

void TownsOverworld::askDirection(DirectionUse use) {
	_directionUse = use;
	_state = kStateDirection;
	present();
}

void TownsOverworld::handleDirection(const KeypressMessage &msg) {
	Data::TownsCharacter &c = player();
	const char *directionKey = nullptr;
	int deltaX = 0;
	int deltaY = 0;

	switch (msg.keycode) {
	case Common::KEYCODE_LEFT:
	case Common::KEYCODE_KP4:
		directionKey = "movement.west";
		deltaX = -1;
		break;
	case Common::KEYCODE_RIGHT:
	case Common::KEYCODE_KP6:
		directionKey = "movement.east";
		deltaX = 1;
		break;
	case Common::KEYCODE_UP:
	case Common::KEYCODE_KP8:
		directionKey = "movement.north";
		deltaY = -1;
		break;
	case Common::KEYCODE_DOWN:
	case Common::KEYCODE_KP2:
		directionKey = "movement.south";
		deltaY = 1;
		break;
	default:
		if (msg.ascii == 0)
			return;
		break;
	}

	_state = kStateWalk;
	_effects.clear();
	if (!directionKey) {
		message(_directionUse == kUseCast ? "spells.nothing" : "combat.no_direction");
		if (_directionUse == kUseCast)
			++c._spells[c._readySpell];
		endTurn();
		return;
	}

	message(directionKey);
	switch (_directionUse) {
	case kUseAttack:
		strike(deltaX, deltaY, WEAPON_RANGES[c._readyWeapon],
			getRandomNumber(2, MAX(c._readyWeapon * 8 + c._strength, 2)), c._agility + 50);
		break;
	case kUseFire:
		strike(deltaX, deltaY, 3, getRandomNumber(1, c._vehicle * 10) + 30, 80);
		break;
	default:
		castAhead(deltaX, deltaY);
		break;
	}
	endTurn();
}

void TownsOverworld::fire() {
	const int vehicle = player()._vehicle;
	if (!isOutdoors()) {
		message("combat.fire_question");
		sound().playEffect(kEffectWhat);
		endTurn();
		return;
	}

	message("combat.fire");
	if (vehicle != Data::TVEHICLE_FRIGATE && vehicle != Data::TVEHICLE_AIRCAR) {
		message("combat.fire_what");
		sound().playEffect(kEffectWhat);
		endTurn();
		return;
	}

	_messageBox->applyFont();
	print(*_messageBox, vehicle == Data::TVEHICLE_FRIGATE ? "combat.cannons" : "combat.lasers");
	askDirection(kUseFire);
}

void TownsOverworld::strike(int deltaX, int deltaY, int range, int damage, int chance) {
	if (_location.isActive()) {
		strikePerson(deltaX, deltaY, range, damage, chance);
		return;
	}

	Data::TownsCharacter &c = player();
	Data::TownsEntity *target = nullptr;
	int x = c._mapX;
	int y = c._mapY;
	for (int i = 0; i < range && !target; ++i) {
		x = Data::TownsWorld::wrapX(x + deltaX);
		y = Data::TownsWorld::wrapY(y + deltaY);
		addEffect(x, y, PLAYER_SHOT);
		target = _world.findEntity(x, y);
		if (!target && _world.getTerrain(x, y) == Data::TTILE_MOUNTAINS)
			break;
	}
	if (!target) {
		message("combat.miss");
		return;
	}

	const int tile = target->_tile;
	if (getRandomNumber(1, 100) > chance) {
		message("combat.missed_the");
		// The original leaves out the name. The Japanese text is complete.
		if (!_resources->text("combat.hit_the").empty()) {
			printEntityName(tile);
			_messageBox->advanceLine();
		}
		return;
	}

	addEffect(x, y, EXPLOSION);
	target->_hits -= damage;
	const bool isKilled = target->_hits < 1;
	optionalMessage(isKilled ? "combat.killed_the" : "combat.hit_the");
	printEntityName(tile);
	if (!isKilled) {
		message("combat.hit_the_end");
		printNumber(*_messageBox, damage, 3);
		message("combat.damage_done");
		sound().playEffect(c._vehicle == Data::TVEHICLE_FRIGATE ? kEffectFire : kEffectMonster);
		return;
	}

	message("combat.killed_the_end");
	sound().playEffect(kEffectHit);
	const int power = Data::TownsWorld::getPower(tile);
	_world.removeEntity(x, y);
	c._experience += getRandomNumber(2, power * 5);
	giveCoins(getRandomNumber(1, power * 4) + 10);
	drawResources();
}

void TownsOverworld::strikePerson(int deltaX, int deltaY, int range, int damage, int chance) {
	Data::TownsCharacter &c = player();
	Data::TownsPerson *person = nullptr;
	sound().playEffect(kEffectSpell);
	for (int i = 1; i <= range && !person; ++i)
		person = _location.findPerson(c._mapX + deltaX * i, c._mapY + deltaY * i);
	if (!person || getRandomNumber(1, 100) > chance) {
		message("npc.missed");
		return;
	}

	message("npc.hit");
	printPersonName(*person);
	message("npc.hit_end");
	sound().playEffect(kEffectHit);
	_location.setHostile();

	if (damage < person->_hits) {
		if (!_location.isLordBritish(*person))
			person->_hits -= damage;
		printNumber(*_messageBox, damage, 3);
		message("combat.damage");
		return;
	}

	message("npc.killed");
	if (person->_type != Data::TPERSON_PRINCESS)
		c._experience += person->_type == Data::TPERSON_GUARD ? 15 : 1;
	if (person->_type == Data::TPERSON_JESTER && _location.isInCastle()) {
		message("items.found_key");
		_location.findKey(getRandomNumber(0, 1));
	}
	_location.removePerson(person->_x, person->_y);
	drawResources();
}

void TownsOverworld::printPersonName(const Data::TownsPerson &person) {
	const char *key;
	switch (person._type) {
	case Data::TPERSON_GUARD:
		key = "npc.guard";
		break;
	case Data::TPERSON_JESTER:
		key = _location.isInCastle() ? "npc.jester" : "npc.bard";
		break;
	case Data::TPERSON_KING:
		key = "npc.king";
		break;
	case Data::TPERSON_MERCHANT:
		key = "npc.merchant";
		break;
	case Data::TPERSON_PRINCESS:
		key = "npc.princess";
		break;
	default:
		key = player()._sex == 0 ? "npc.wench" : "npc.lecher";
		break;
	}
	_messageBox->applyFont();
	print(*_messageBox, key);
}

void TownsOverworld::printEntityName(int tile) {
	_messageBox->applyFont();
	if (Data::TownsWorld::isMonster(tile))
		print(*_messageBox, Common::String::format("world.monster%d",
			tile - Data::TTILE_FIRST_MONSTER).c_str());
	else
		print(*_messageBox, Common::String::format("transport.vehicle%d",
			tile - Data::TTILE_FIRST_VEHICLE + Data::TVEHICLE_HORSE).c_str());
}

void TownsOverworld::moveWorldMonsters() {
	const Data::TownsCharacter &c = player();
	_world.spawnMonster(c);

	const Common::Array<Data::TownsEntity> &entities = _world.entities();
	Common::Array<uint> attackers;
	for (uint i = 0; i < entities.size(); ++i) {
		if (!Data::TownsWorld::isMonster(entities[i]._tile))
			continue;
		if (Data::TownsWorld::getReach(entities[i], c._mapX, c._mapY) != 0)
			attackers.push_back(i);
		else
			_world.moveMonster(i, c);
	}

	for (int i = (int)attackers.size() - 1; i >= 0 && c._hits > 0; --i)
		attackedByWorldMonster(entities[attackers[i]]);
}

void TownsOverworld::attackedByWorldMonster(const Data::TownsEntity &monster) {
	Data::TownsCharacter &c = player();
	const int reach = Data::TownsWorld::getReach(monster, c._mapX, c._mapY);
	const int stepX = c._mapX > monster._x ? 1 : (c._mapX < monster._x ? -1 : 0);
	const int stepY = c._mapY > monster._y ? 1 : (c._mapY < monster._y ? -1 : 0);

	printEntityName(monster._tile);
	message("combat.attacks");
	sound().playEffect(kEffectMonster);

	// The steps don't change direction, so some shots go past the player
	int x = monster._x;
	int y = monster._y;
	bool isReached = false;
	for (int i = 0; i < reach && !isReached; ++i) {
		x += stepX;
		y += stepY;
		addEffect(x, y, MONSTER_SHOT);
		isReached = x == c._mapX && y == c._mapY;
		if (!isReached && _world.getTile(x, y) == Data::TTILE_MOUNTAINS)
			break;
	}
	if (getRandomNumber(1, 255) >= 200 - c._stamina / 2 - c._readyArmour * 8 || !isReached) {
		message("combat.missed");
		return;
	}

	addEffect(x, y, EXPLOSION);
	const int damage = getRandomNumber(1, Data::TownsWorld::getPower(monster._tile) * 2 + 1);
	sound().playEffect(kEffectHit);
	message("combat.hit", 14);
	printNumber(*_messageBox, damage, 3);
	message("combat.damage_suffered");
	c._hits -= damage;
	drawResources();
}

void TownsOverworld::addEffect(int x, int y, int sprite) {
	const Effect effect = { x, y, sprite };
	_effects.push_back(effect);
}

bool TownsOverworld::approach(Data::TownsPerson &person, bool vertical) {
	const Data::TownsCharacter &c = player();
	const int stepX = c._mapX > person._x ? 1 : (c._mapX < person._x ? -1 : 0);
	const int stepY = c._mapY > person._y ? 1 : (c._mapY < person._y ? -1 : 0);

	if (vertical)
		return stepPerson(person, 0, stepY) || stepPerson(person, stepX, 0);
	return stepPerson(person, stepX, 0) || stepPerson(person, 0, stepY);
}

bool TownsOverworld::stepPerson(Data::TownsPerson &person, int deltaX, int deltaY) {
	const int x = person._x + deltaX;
	const int y = person._y + deltaY;
	if ((x == player()._mapX && y == player()._mapY) ||
			_location.getObstacle(x, y) != Data::TOBSTACLE_NONE)
		return false;

	person._x = x;
	person._y = y;
	return true;
}

bool TownsOverworld::isNextToPlayer(const Data::TownsPerson &person) const {
	return ABS(person._x - player()._mapX) <= 1 && ABS(person._y - player()._mapY) <= 1;
}

void TownsOverworld::guardAttack() {
	Data::TownsCharacter &c = player();
	message("npc.attacked_by_guard");
	sound().playEffect(kEffectSpell);
	if (getRandomNumber(1, 255) < c._readyArmour * 8 + c._stamina / 2 + 56) {
		message("npc.missed");
		return;
	}

	const int damage = getRandomNumber(2, c._hits / 128 + 15);
	printNumber(*_messageBox, damage, 3);
	message("combat.damage_by_guard");
	sound().playEffect(kEffectHit);
	c._hits -= damage;
	drawResources();
}

} // namespace Views
} // namespace Ultima1
} // namespace Ultima
