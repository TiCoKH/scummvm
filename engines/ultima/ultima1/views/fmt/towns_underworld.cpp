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

// Dungeons and magic, part of the overworld view
#include "ultima/ultima1/views/fmt/towns_overworld.h"

#include "common/util.h"
#include "ultima/ultima1/data/data.h"
#include "ultima/ultima1/gfx/fmt/fmtowns_resources.h"

namespace Ultima {
namespace Ultima1 {
namespace Views {

static const int MAX_VALUE = 9999;
// Not the numbers of the DOS version
static const int CLASS_CLERIC = 1;
static const int CLASS_THIEF = 3;

// In squares, 0 for the weapons that only help with magic
static const byte WEAPON_RANGES[] = { 1, 1, 1, 1, 0, 1, 1, 3, 0, 0, 0, 1, 3, 1, 3, 3 };

void TownsOverworld::enterDungeon() {
	const Data::TownsCharacter &c = player();

	// The turn ends when the player leaves
	_dungeon.enter(c._mapX, c._mapY, c._randomSeed);
	_levelBox = createBox(152, 25, 68, 20, 7, 0, 15, 14, 9);
	_hitsReward = 0;
	_idleFrames = 0;
	drawDungeonStatus();
	drawMap();
	present();
}

void TownsOverworld::leaveDungeon() {
	_dungeon.leave();
	_locationBox->applyFont();
	_locationBox->advanceLine();

	// The box is over the border of the screen
	_levelBox->hide(13);
	delete _levelBox;
	_levelBox = nullptr;
}

void TownsOverworld::moveInDungeon(int deltaX, int deltaY) {
	if (deltaX != 0) {
		_dungeon.turn(deltaX > 0 ? 1 : 3);
		message(deltaX > 0 ? "movement.right_turn" : "movement.left_turn");
	} else if (deltaY > 0) {
		_dungeon.turn(2);
		message("movement.back_turn");
	} else {
		message("movement.forward");

		switch (_dungeon.getTile(1, 0)) {
		case Data::TDUNGEON_DOOR:
			message("movement.opened_door");
			break;
		case Data::TDUNGEON_WALL:
			message("movement.wall_blocks");
			break;
		case Data::TDUNGEON_SECRET_DOOR:
			message("movement.found_corridor");
			break;
		case Data::TDUNGEON_FORCE_FIELD:
			message("dungeon.force_field");
			break;
		default:
			break;
		}

		const int item = _dungeon.getItem(1, 0);
		if (_dungeon.getMonster(1))
			message("movement.path_blocked");
		else if (item == Data::TITEM_CHEST)
			message("dungeon.chest");
		else if (item == Data::TITEM_COFFIN)
			message("dungeon.coffin");
		_dungeon.stepForward();
	}
	endTurn();
}

void TownsOverworld::climbLadder() {
	message("dungeon.klimb");
	if (!_dungeon.isActive()) {
		message("dungeon.klimb_question");
		endTurn();
		return;
	}

	const byte tile = _dungeon.getTile(0, 0);
	if (tile == Data::TDUNGEON_LADDER_DOWN) {
		message("dungeon.down_to_level");
		_dungeon.climb();
		message("dungeon.go_downstairs");
	} else if (tile == Data::TDUNGEON_LADDER_UP) {
		message("dungeon.up_to_level");
		_dungeon.climb();
		if (_dungeon.isActive()) {
			message("dungeon.go_upstairs");
		} else {
			rewardExplorer();
			leaveDungeon();
			message("dungeon.you_exited_dungeon");
		}
	} else {
		message("dungeon.klimb_what");
		message("dungeon.no_ladders");
		_messageBox->advanceLine();
	}
	endTurn();
}

void TownsOverworld::rewardExplorer() {
	Data::TownsCharacter &c = player();
	const int hits = MIN(_hitsReward, MAX_VALUE - c._hits);
	if (hits == 0)
		return;

	message("items.thou_dost_gain");
	printNumber(*_messageBox, hits, 4);
	message("items.hit_points");
	c._hits += hits;
	drawResources();
}

void TownsOverworld::attack() {
	const Data::TownsCharacter &c = player();
	if (!_dungeon.isActive()) {
		// Not implemented yet
		message("ui.huh");
		endTurn();
		return;
	}

	message("combat.attack_with");
	print(*_messageBox,
		Common::String::format("weapon_names.weapon%d", c._readyWeapon).c_str());
	message("combat.attack_end");

	const int range = WEAPON_RANGES[c._readyWeapon];
	Data::TownsMonster *monster = _dungeon.findTarget(range);
	if (range == 0) {
		message("combat.attack_question");
	} else if (!monster) {
		message("combat.nothing");
	} else {
		const int damage = getRandomNumber(2, c._readyWeapon * 8 + c._strength);
		if (getRandomNumber(1, 100) <= c._agility + 50 && _dungeon.canHit(*monster))
			hitMonster(*monster, damage);
		else
			message("combat.missed");
	}
	endTurn();
}

void TownsOverworld::hitMonster(Data::TownsMonster &monster, int damage) {
	message("combat.hit", 14);
	if (damage >= monster._hits) {
		killMonster(monster, "combat.killed");
		return;
	}

	printNumber(*_messageBox, damage, 3);
	message("combat.damage");
	monster._hits -= damage;
}

void TownsOverworld::killMonster(Data::TownsMonster &monster, const char *messageKey) {
	Data::TownsCharacter &c = player();
	const int level = _dungeon.level();

	printMonsterName(monster._type);
	message(messageKey);
	const int castle = monster.questCastle();
	if (castle >= 0 && c.completeQuest(castle))
		message("king.quest_completed", 11);

	findCoins(getRandomNumber(2, level * 3 + 10 + monster._type));
	const int experience = getRandomNumber(2, level * level + 10);
	c._experience += experience;
	_hitsReward += experience * 2;
	drawResources();
	_dungeon.killMonster(monster);
}

void TownsOverworld::openCoffin() {
	if (!_dungeon.isActive()) {
		message("items.open");
		endTurn();
		return;
	}

	message("items.open_coffin");
	if (_dungeon.getItem(0, 0) != Data::TITEM_COFFIN) {
		message("items.none_here");
		endTurn();
		return;
	}

	// The monster needs some room ahead, and the coffin stays when it comes out
	const byte tile = _dungeon.getTile(1, 0);
	const bool isBlocked = tile == Data::TDUNGEON_WALL ||
		tile == Data::TDUNGEON_SECRET_DOOR || _dungeon.getMonster(1);
	if (getRandomNumber(1, 255) >= 104 || isBlocked)
		emptyContainer();
	else if (!_dungeon.releaseMonster())
		message("combat.missed");
	endTurn();
}

void TownsOverworld::unlock() {
	_messageBox->applyFont();
	print(*_messageBox, "items.unlock");

	if (_dungeon.isActive()) {
		unlockChest();
	} else if (_location.isActive()) {
		// The doors of the castles aren't implemented yet
		_messageBox->advanceLine();
		message("items.unlock_what");
	} else {
		message("items.unlock_question");
	}
	endTurn();
}

void TownsOverworld::unlockChest() {
	Data::TownsCharacter &c = player();
	message("items.unlock_chest");
	if (_dungeon.getItem(0, 0) != Data::TITEM_CHEST) {
		message("items.none_here");
	} else if (c._agility < getRandomNumber(1, 75) && c._class != CLASS_THIEF) {
		message("items.set_off_trap");
		c._hits -= _dungeon.level();
		drawResources();
	} else {
		emptyContainer();
	}
}

void TownsOverworld::emptyContainer() {
	const int level = _dungeon.level();
	_dungeon.removeItem();
	findCoins(getRandomNumber(3, level * level + 9));
}

void TownsOverworld::findCoins(int amount) {
	Data::TownsCharacter &c = player();
	optionalMessage("items.thou_dost_find");
	if (c._gold + amount > MAX_VALUE) {
		amount = MAX_VALUE - c._gold;
		message("trade.too_much_money");
	}
	if (amount == 0)
		return;

	// Never enough for a gold coin, which is worth 1000. The original leaves
	// out the hundreds.
	if (amount % 10 != 0) {
		printNumber(*_messageBox, amount % 10, 3);
		message("trade.copper");
	}
	if (amount / 10 != 0) {
		printNumber(*_messageBox, amount / 10, 3);
		message("trade.silver");
	}
	optionalMessage("trade.coins_found");
	c._gold += amount;
	drawResources();
}

void TownsOverworld::cast() {
	Data::TownsCharacter &c = player();
	if (_location.isActive()) {
		message("spells.cast_nothing");
		message("spells.no_effect");
		endTurn();
		return;
	}

	message("spells.cast");
	message(Common::String::format("spells.long%d", c._readySpell).c_str());
	if (c._readySpell == Data::SPELL_PRAYER) {
		pray();
	} else if (c._spells[c._readySpell] < 1) {
		message("spells.used_up_spell");
	} else {
		--c._spells[c._readySpell];
		if (_dungeon.isActive()) {
			message(Common::String::format("spells.phrase%d", c._readySpell).c_str());
			castInDungeon(c._readySpell);
		} else if (c._readySpell == Data::SPELL_MAGIC_MISSILE || c._readySpell == Data::SPELL_KILL) {
			message("spells.cast_direction");
			_state = kStateCastDirection;
			present();
			return;
		} else {
			message("spells.dungeon_spell_only");
		}
	}
	endTurn();
}

void TownsOverworld::handleCastDirection(const KeypressMessage &msg) {
	Data::TownsCharacter &c = player();
	const char *directionKey = nullptr;
	switch (msg.keycode) {
	case Common::KEYCODE_LEFT:
	case Common::KEYCODE_KP4:
		directionKey = "movement.west";
		break;
	case Common::KEYCODE_RIGHT:
	case Common::KEYCODE_KP6:
		directionKey = "movement.east";
		break;
	case Common::KEYCODE_UP:
	case Common::KEYCODE_KP8:
		directionKey = "movement.north";
		break;
	case Common::KEYCODE_DOWN:
	case Common::KEYCODE_KP2:
		directionKey = "movement.south";
		break;
	default:
		if (msg.ascii == 0)
			return;
		break;
	}

	if (directionKey) {
		message(directionKey);
		message(c._readySpell == Data::SPELL_MAGIC_MISSILE ?
			"spells.missile_phrase" : "spells.kill_phrase");
		if (c._class == CLASS_CLERIC || getRandomNumber(1, 100) < c._wisdom + 50) {
			// There are no monsters to hit outside of the dungeons yet
			_messageBox->advanceLine();
			message("combat.miss");
		} else {
			message("spells.failed");
		}
	} else {
		message("spells.nothing");
		++c._spells[c._readySpell];
	}
	_state = kStateWalk;
	endTurn();
}

void TownsOverworld::pray() {
	const int ENOUGH = 15;

	Data::TownsCharacter &c = player();
	_messageBox->advanceLine();
	message("spells.phrase0");

	if (_dungeon.isActive()) {
		const int spell = getRandomNumber(Data::SPELL_OPEN, Data::SPELL_KILL);
		castInDungeon(spell == Data::SPELL_STEAL ? (int)Data::SPELL_LADDER_DOWN : spell);
	} else if (c._hits < ENOUGH) {
		c._hits = ENOUGH;
		message("spells.shazam");
		drawResources();
	} else if (c._food < ENOUGH) {
		c._food = ENOUGH;
		message("spells.shazam");
		drawResources();
	} else {
		// Can also remove a monster, but there are none outside yet
		message("spells.no_effect");
	}
}

void TownsOverworld::castInDungeon(int spell) {
	if (!useDungeonSpell(spell))
		message("spells.failed");
}

bool TownsOverworld::useDungeonSpell(int spell) {
	Data::TownsMonster *monster;

	switch (spell) {
	case Data::SPELL_OPEN:
	case Data::SPELL_UNLOCK:
		if (_dungeon.getItem(0, 0) != (spell == Data::SPELL_OPEN ?
				Data::TITEM_COFFIN : Data::TITEM_CHEST))
			return false;
		_messageBox->applyFont();
		print(*_messageBox, spell == Data::SPELL_OPEN ? "items.coffin" : "items.chest");
		message("items.opened");
		emptyContainer();
		return true;

	case Data::SPELL_MAGIC_MISSILE:
		monster = _dungeon.findTarget(5);
		if (!monster)
			return false;
		if (_dungeon.canHit(*monster))
			hitMonster(*monster, getMagicPower());
		else
			message("combat.missed");
		return true;

	case Data::SPELL_LADDER_DOWN:
	case Data::SPELL_LADDER_UP:
		if (!_dungeon.createLadder(spell == Data::SPELL_LADDER_DOWN ?
				Data::TDUNGEON_LADDER_DOWN : Data::TDUNGEON_LADDER_UP))
			return false;
		message("spells.ladder_created");
		return true;

	case Data::SPELL_BLINK:
		if (!_dungeon.teleport())
			return false;
		message("spells.teleported");
		return true;

	case Data::SPELL_CREATE:
		if (!_dungeon.createField())
			return false;
		message("spells.field_created");
		return true;

	case Data::SPELL_DESTROY:
		if (!_dungeon.destroyField())
			return false;
		message("spells.field_destroyed");
		return true;

	case Data::SPELL_KILL:
		monster = _dungeon.getMonster(1);
		if (!monster)
			return false;
		if (_dungeon.canHit(*monster))
			killMonster(*monster, "combat.destroyed");
		else
			message("combat.missed");
		return true;

	default:
		// Steal does nothing here, in the original too
		return true;
	}
}

int TownsOverworld::getMagicPower() {
	const Data::TownsCharacter &c = player();
	const int power = getRandomNumber(1, c._intelligence);

	switch (c._readyWeapon) {
	case Data::WEAPON_AMULET:
		return power * 3 / 2;
	case Data::WEAPON_WAND:
		return power * 2;
	case Data::WEAPON_STAFF:
	case Data::WEAPON_TRIANGLE:
		return power * 3;
	default:
		return power;
	}
}

void TownsOverworld::printMonsterName(int type) {
	_messageBox->applyFont();
	print(*_messageBox, Common::String::format("dungeon.monster%d", type).c_str());
}

void TownsOverworld::moveMonsters() {
	const Data::TownsCharacter &c = player();
	for (Data::TownsMonster &monster : _dungeon.monsters()) {
		if (!_dungeon.isNextTo(monster))
			_dungeon.moveMonster(monster);
		else if (_dungeon.canAttack(monster))
			monsterAttack(monster._type);

		if (c._hits < 1 || c._food < 1)
			break;
	}
}

void TownsOverworld::monsterAttack(int type) {
	Data::TownsCharacter &c = player();
	message("combat.attacked_by");
	printMonsterName(type);
	message("combat.attacked_by_end");

	if (getRandomNumber(1, 255) <= c._readyArmour * 8 + c._stamina / 2 + 56) {
		message("combat.missed");
		return;
	}

	int damage = type * type + _dungeon.level();
	if (damage > 255)
		damage = getRandomNumber(type + 1, 255);

	if (type == Data::TMONSTER_GELATINOUS_CUBE && c._readyArmour != 0) {
		message("combat.armor_destroyed");
		--c._armour[c._readyArmour];
		c._readyArmour = 0;
		drawAttributes();
		return;
	}
	if (type == Data::TMONSTER_GREMLIN) {
		message("npc.gremlin_stole");
		c._food /= 2;
		drawResources();
		return;
	}
	if (type == Data::TMONSTER_MIND_WHIPPER && getRandomNumber(1, 255) < 128) {
		message("combat.mental_attack");
		c._intelligence = c._intelligence / 2 + 5;
		drawAttributes();
		return;
	}
	if (type == Data::TMONSTER_THIEF)
		stealWeapon();

	message("combat.hit", 14);
	printNumber(*_messageBox, damage, 3);
	message("combat.damage_taken");
	c._hits -= damage;
	drawResources();
}

void TownsOverworld::stealWeapon() {
	// Longer names don't fit on the same line
	const uint kShortName = 11;

	Data::TownsCharacter &c = player();
	for (int i = 1; i < ARRAYSIZE(c._weapons); ++i) {
		if (c._weapons[i] == 0 || i == c._readyWeapon)
			continue;

		const Common::String key = Common::String::format("weapon_names.long%d", i);
		_messageBox->applyFont();
		print(*_messageBox, "npc.thief_stole");
		_messageBox->printMappedAscii(" ");
		if (_resources->text(key.c_str()).size() > kShortName)
			_messageBox->advanceLine();
		_messageBox->applyFont();
		print(*_messageBox, key.c_str());
		message("npc.thief_stole_end");
		--c._weapons[i];
		drawAttributes();
		return;
	}
}

void TownsOverworld::drawDungeonStatus() {
	// In the order of TownsDirection
	static const char *const DIRECTION_KEYS[] = {
		"dungeon.north", "dungeon.east", "dungeon.south", "dungeon.west"
	};

	_levelBox->applyFont();
	_levelBox->setCursor(0, 0);
	print(*_levelBox, "dungeon.dungeon_level");
	printNumber(*_levelBox, _dungeon.level(), 2);

	printAt(*_locationBox, 4, 0, "world.head");
	printAt(*_locationBox, 14, 0, DIRECTION_KEYS[_dungeon.direction()]);
}

} // namespace Views
} // namespace Ultima1
} // namespace Ultima
