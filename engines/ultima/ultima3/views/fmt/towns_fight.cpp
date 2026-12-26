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
#include "ultima/ultima3/towns_music.h"
#include "ultima/ultima3/ultima3.h"

namespace Ultima {
namespace Ultima3 {
namespace Views {

static const int SHOT_SPRITE = 0x8b;	// And the explosion after it
static const int EXPLOSION_FRAMES = 6;
static const int PARRY_FRAMES = 2;
static const int MARK_SPRITE = 0x91;
static const int MARK_FRAMES = 3;

static const uint16 ACTIVE_BORDER = 14;

static const int GLOW_EXPERIENCE = 1500;
static const int GLOW_DAMAGE = 40;
static const int THROW_DEXTERITY = 50;

// More damage by monsters
static const int DUNGEON_DAMAGE = 4;
static const int TOWN_DAMAGE = 8;
static const int EXODUS_DAMAGE = 12;
static const int AMBROSIA_DAMAGE = 128;

// Directions go clockwise from the north
static const char *const GO_KEYS[] = {
	"combat.go_north", "combat.go_east", "combat.go_south", "combat.go_west"
};

static int getDeltaX(int direction) {
	return (direction == 1) - (direction == 3);
}

static int getDeltaY(int direction) {
	return (direction == 2) - (direction == 0);
}

void TownsOverworld::attack(int direction) {
	Data::TownsMonster *monster = world().findMonster(
		Data::TownsMap::wrap(_x + getDeltaX(direction)),
		Data::TownsMap::wrap(_y + getDeltaY(direction)));
	if (monster)
		fight(*monster, false);
	else
		message("attack.no_one_there");
}

bool TownsOverworld::fight(Data::TownsMonster &monster, bool isAttacked) {
	// Chests, ships, snakes and the like
	if (!Data::TownsMonsters::getInfo(monster._type))
		return false;

	_enemy = &monster - world()._monsters;
	_isAttacked = isAttacked;

	// The king doesn't mind being attacked himself
	const int mode = monster._mode;
	world().callGuards(true);
	monster._mode = mode;

	startBattle(monster._type, Data::TownsCombat::getArena(monster._type, _map.getTile(_x, _y),
		party()._vehicle == Data::TMONSTER_SHIP, false),
		_map.place() == Data::TPLACE_CASTLE_OF_EXODUS || monster._type == Data::TMONSTER_GUARD);
	return true;
}

void TownsOverworld::startBattle(int type, Data::TownsArena arena, bool isFull) {
	_killCount = 0;
	_steps.clear();
	_battle.start(type, arena, isFull, party());

	sound().playEffect(Shared::kEffectMonster);
	sound().playTune(kTuneCombat);
	message("combat.conflict");
	printText("combat.name_mark");
	print(*_messageBox, Data::TownsWorld::getTileKey(type));
	message("combat.name_mark");

	// It begins with a new round
	_fighter = Data::TownsBattle::kFighters - 1;
	_state = kStateBattle;
}

void TownsOverworld::drawArena() {
	Common::fill(_viewPixels.begin(), _viewPixels.end(), 0);
	for (int y = 0; y < kViewTiles; ++y) {
		for (int x = 0; x < kViewTiles; ++x)
			_tiles.drawTile(&_viewPixels[(y * kViewSize + x) * Gfx::TownsTiles::kTileSize],
				kViewSize, _battle.getTile(x, y), false);
	}

	for (int i = 0; i < Data::TownsBattle::kFighters; ++i) {
		const Data::TownsFighter &fighter = _battle.fighter(i);
		if (fighter.isThere())
			drawFighter(fighter._x, fighter._y,
				fighter._sprite + (fighter._isSecondPicture ? 1 : 0));
		if (i == _fighter && _state != kStateBattle)
			drawFighter(fighter._x, fighter._y, MARK_SPRITE + _markFrame % MARK_FRAMES);
	}
	if (!_effects.empty())
		drawFighter(_effects[0]._x, _effects[0]._y, _effects[0]._sprite);
	showView();
}

void TownsOverworld::drawFighter(int x, int y, int sprite) {
	if (Data::TownsBattle::isInside(x, y))
		_tiles.drawSprite(&_viewPixels[(y * kViewSize + x) * Gfx::TownsTiles::kTileSize],
			kViewSize, sprite, false);
}

void TownsOverworld::handleBattleKey(const KeypressMessage &msg) {
	switch (msg.keycode) {
	case Common::KEYCODE_LEFT:
	case Common::KEYCODE_KP4:
		moveInBattle(kWest);
		break;
	case Common::KEYCODE_RIGHT:
	case Common::KEYCODE_KP6:
		moveInBattle(kEast);
		break;
	case Common::KEYCODE_UP:
	case Common::KEYCODE_KP8:
		moveInBattle(kNorth);
		break;
	case Common::KEYCODE_DOWN:
	case Common::KEYCODE_KP2:
		moveInBattle(kSouth);
		break;
	case Common::KEYCODE_RETURN:
	case Common::KEYCODE_KP_ENTER:
	case Common::KEYCODE_ESCAPE:
	case Common::KEYCODE_SPACE:
		message("common.pass");
		break;
	case Common::KEYCODE_a:
		attackInBattle();
		break;
	case Common::KEYCODE_c:
		message("combat.cast_spell");
		castBy(_fighter);
		break;
	case Common::KEYCODE_n:
		message("combat.negate_time");
		stopTime(_fighter);
		break;
	case Common::KEYCODE_r:
		message("combat.ready_a_weapon");
		chooseWeapon(_fighter);
		break;
	case Common::KEYCODE_w:
		message("combat.wear_an_armour");
		chooseArmour(_fighter);
		break;
	case Common::KEYCODE_z:
		message("combat.ztats");
		openZtats(_fighter);
		break;
	default:
		// The same member goes on
		if (msg.ascii != 0) {
			sound().playEffect(Shared::kEffectFuzz);
			message("combat.not_usable");
			prompt();
			present();
		}
		return;
	}

	if (_state == kStateCommand)
		finishTurn();
	else
		present();
}

void TownsOverworld::moveInBattle(int direction) {
	message(GO_KEYS[direction]);
	switch (_battle.moveMember(_fighter, getDeltaX(direction), getDeltaY(direction))) {
	case Data::TFIGHTER_ESCAPED:
		message("combat.escaped");
		break;
	case Data::TFIGHTER_NO_WAY:
		sound().playEffect(Shared::kEffectFuzz);
		message("combat.illegal_move");
		break;
	case Data::TFIGHTER_BLOCKED:
		sound().playEffect(Shared::kEffectBump);
		message("combat.enemy_blocks");
		break;
	default:
		break;
	}
}

void TownsOverworld::attackInBattle() {
	Data::TownsCharacter &c = party().member(_fighter);

	printText("combat.attack_with");
	print(*_messageBox, Data::TownsItems::getWeaponKey(c._readyWeapon));
	message("combat.attack_end");
	if (c._readyWeapon != Data::TWEAPON_HAMA || c._profession != Data::TPROFESSION_FIGHTER ||
			c._experience <= GLOW_EXPERIENCE) {
		askDirection(&TownsOverworld::useWeapon);
		return;
	}

	// This sword hits them all, but also hurts the one who has it
	message("combat.sword_glows");
	sound().playEffect(Shared::kEffectHit);
	_battle._canDispel = false;
	c.damage(GLOW_DAMAGE);
	if (!c.isAlive())
		_battle.remove(_fighter);
	drawPlayer(_fighter);
	flashPlayer(_fighter);
	hitMonsters(-1);
}

void TownsOverworld::useWeapon(int direction) {
	const Data::TownsCharacter &c = party().member(_fighter);
	const int deltaX = getDeltaX(direction);
	const int deltaY = getDeltaY(direction);
	int x = _battle.fighter(_fighter)._x + deltaX;
	int y = _battle.fighter(_fighter)._y + deltaY;
	int weapon = c._readyWeapon;

	if (weapon == Data::TWEAPON_HAMA)
		weapon = Data::TWEAPON_SWORD_2;
	sound().playEffect(Data::TownsItems::getSoundEffect(weapon));
	if (weapon == Data::TWEAPON_NINJYA) {
		if (c._dexterity < THROW_DEXTERITY) {
			sound().playEffect(Shared::kEffectFuzz);
			message("combat.miss_dagger");
			loseWeapon();
			return;
		}
		weapon = Data::TWEAPON_BOW_4;
	}

	if (!Data::TownsItems::isMissileWeapon(weapon)) {
		const int monster = _battle.findMonster(x, y);
		if (monster != Data::TownsBattle::kNobody) {
			addStep(kStepAttack, monster, weapon);
			return;
		}
		if (weapon != Data::TWEAPON_DAGGER) {
			sound().playEffect(Shared::kEffectFuzz);
			message("combat.miss_no_one");
			return;
		}
		loseWeapon();
	}

	while (Data::TownsBattle::isInside(x, y)) {
		addEffect(x, y, SHOT_SPRITE);
		const int monster = _battle.findMonster(x, y);
		if (monster != Data::TownsBattle::kNobody) {
			addStep(kStepAttack, monster, weapon);
			return;
		}
		// Like in the original it ends at any border, also when it flies along
		if (x == 0 || x == kViewTiles - 1 || y == 0 || y == kViewTiles - 1)
			break;
		x += deltaX;
		y += deltaY;
	}
	addStep(kStepMiss);
}

void TownsOverworld::loseWeapon() {
	Data::TownsCharacter &c = party().member(_fighter);
	--c._weapons[c._readyWeapon];
	c._readyWeapon = Data::TWEAPON_HAND;
}

void TownsOverworld::addStep(BattleStepKind kind, int fighter, int power) {
	const BattleStep step = { kind, fighter, power, false };
	_steps.push_back(step);
}

void TownsOverworld::addExplosion(int fighter) {
	const Data::TownsFighter &f = _battle.fighter(fighter);
	for (int i = 0; i < EXPLOSION_FRAMES; ++i)
		addEffect(f._x, f._y, SHOT_SPRITE + i);
}

void TownsOverworld::continueBattle() {
	if (_steps.empty()) {
		nextFighter();
		return;
	}

	const BattleStep step = _steps[0];
	const bool hasExplosion = step._kind == kStepHitMonster || step._kind == kStepHurtMember;
	if (hasExplosion && !step._isShown) {
		sound().playEffect(Shared::kEffectHit);
		addExplosion(step._fighter);
		if (step._kind == kStepHurtMember)
			flashPlayer(step._fighter);
		_steps[0]._isShown = true;
		return;
	}

	_steps.remove_at(0);
	switch (step._kind) {
	case kStepAttack:
		hitWithWeapon(step._fighter, step._power);
		break;
	case kStepHitMonster:
		hitMonster(step._fighter, step._power);
		break;
	case kStepExperience:
		giveExperience();
		break;
	case kStepHurtMember:
		hurtMember(step._fighter);
		break;
	case kStepMiss:
		sound().playEffect(Shared::kEffectFuzz);
		message("combat.miss_shot");
		break;
	default:
		break;
	}
}

void TownsOverworld::nextFighter() {
	if (!_battle.hasMonsters() || !_battle.hasMembers()) {
		leaveBattle(!_battle.hasMonsters());
		return;
	}

	do {
		++_fighter;
		if (_fighter == Data::TOWNS_PARTY_SIZE && _timeStopped > 0) {
			--_timeStopped;
			_fighter = Data::TownsBattle::kFighters;
		}
	} while (_fighter < Data::TownsBattle::kFighters && !_battle.fighter(_fighter).isThere());

	if (_fighter >= Data::TownsBattle::kFighters) {
		_fighter = -1;
		passTime();
	} else if (_fighter >= Data::TOWNS_PARTY_SIZE) {
		moveFighter(_fighter);
	} else {
		_playerBoxes[_fighter]->drawBorder(ACTIVE_BORDER);
		_state = kStateCommand;
		prompt();
	}
}

void TownsOverworld::hitWithWeapon(int fighter, int weapon) {
	const Data::TownsCharacter &c = party().member(_fighter);

	if (_map.place() == Data::TPLACE_CASTLE_OF_EXODUS && c._readyWeapon != Data::TWEAPON_EXOTIC) {
		sound().playEffect(Shared::kEffectBump);
		message("combat.no_effect");
	} else if (!Data::TownsBattle::isHit(c)) {
		addStep(kStepMiss);
	} else {
		message("combat.hit");
		printMonsterName(fighter);
		addStep(kStepHitMonster, fighter, Data::TownsBattle::getDamage(c, weapon));
		addStep(kStepExperience);
	}
}

void TownsOverworld::hitMonster(int fighter, int power) {
	if (_battle.type() == Data::TMONSTER_BRITISH)
		return;

	if (power < 0) {
		message("combat.critical_hit");
	} else {
		_messageBox->applyFont();
		printNumber(*_messageBox, power, 4);
		message("combat.damage_end");
	}
	if (_battle.damageMonster(fighter, power))
		++_killCount;
}

void TownsOverworld::printMonsterName(int fighter) {
	const char *key = Data::TownsMonsters::getCombatNameKey(_battle.type(),
		_battle.fighter(fighter)._sprite);
	if (_battle.type() == Data::TMONSTER_THIEF) {
		if (getRandomNumber(8) == 0)
			key = "fighter.cutpurse";
		else if (getRandomNumber(8) == 0)
			key = "fighter.brigand";
	}
	if (key)
		message(key);
}

void TownsOverworld::giveExperience() {
	if (_killCount == 0)
		return;

	const int experience = _battle.getExperience(_killCount);
	_killCount = 0;
	sound().playEffect(Shared::kEffectWhirl);
	printText("combat.experience");
	printNumber(*_messageBox, experience, 2);
	message("combat.experience_end");
	party().member(_fighter).addExperience(experience);
	drawPlayer(_fighter);
}

void TownsOverworld::moveFighter(int fighter) {
	int x = _battle.fighter(fighter)._x;
	int y = _battle.fighter(fighter)._y;
	int target;
	int deltaX;
	int deltaY;

	switch (_battle.moveMonster(fighter, party(), target, deltaX, deltaY)) {
	case Data::TTURN_ATTACK:
		monsterAttack(target, false);
		break;
	case Data::TTURN_ATTACK_FROM_AFAR:
		monsterAttack(target, true);
		break;
	case Data::TTURN_SHOOT:
		sound().playEffect(Shared::kEffectFire);
		do {
			x += deltaX;
			y += deltaY;
			addEffect(x, y, SHOT_SPRITE);
		} while (!_battle.fighter(target).isAt(x, y));
		addStep(kStepHurtMember, target);
		break;
	default:
		break;
	}
}

void TownsOverworld::monsterAttack(int target, bool isFromAfar) {
	const int type = _battle.type();

	if (isFromAfar) {
		switch (type) {
		case Data::TMONSTER_SERPENT:
		case Data::TMONSTER_WIZARD:
		case Data::TMONSTER_MANE:
			sound().playEffect(Shared::kEffectCast);
			startFlash(kFlashHit);
			message("combat.feel_magic");
			break;
		case Data::TMONSTER_MON_WAR:
			poisonMember(target);
			return;
		case Data::TMONSTER_DRAGON:
			break;
		default:
			// The others can't do that
			return;
		}
	} else if (type == Data::TMONSTER_THIEF && getRandomNumber(9) < 5) {
		stealFromMember(target);
		return;
	} else if (type == Data::TMONSTER_PINCHER && getRandomNumber(9) < 5) {
		poisonMember(target);
		return;
	}

	sound().playEffect(Shared::kEffectMonster);
	for (int i = 0; i < PARRY_FRAMES; ++i)
		addEffect(_battle.fighter(target)._x, _battle.fighter(target)._y, SHOT_SPRITE + i);
	printMemberName(target);

	const int armour = party().member(target)._readyArmour;
	const bool isHelpless = _map.place() == Data::TPLACE_CASTLE_OF_EXODUS &&
		armour != Data::TARMOUR_EXOTIC;
	if (isHelpless || getRandomNumber(armour + 16) < 8)
		addStep(kStepHurtMember, target);
	else
		message("combat.you_parried");
}

void TownsOverworld::poisonMember(int index) {
	Data::TownsCharacter &c = party().member(index);

	sound().playEffect(Shared::kEffectCast);
	startFlash(kFlashHit);
	if (getRandomNumber(3) == 0 && c._status == Data::TSTATUS_GOOD) {
		printMemberName(index);
		message("combat.poisoned");
		c._status = Data::TSTATUS_POISONED;
		drawPlayer(index);
	}
}

void TownsOverworld::stealFromMember(int index) {
	Data::TownsCharacter &c = party().member(index);
	const bool isWeapon = getRandomNumber(9) < 5;
	const int item = getRandomNumber(isWeapon ? Data::TOWNS_WEAPON_COUNT - 1 :
		Data::TOWNS_ARMOUR_COUNT - 1);
	int &owned = isWeapon ? c._weapons[item] : c._armours[item];
	const bool isReady = item == (isWeapon ? c._readyWeapon : c._readyArmour);

	sound().playEffect(Shared::kEffectCast);
	startFlash(kFlashHit);
	// Not the hands or skin, nor the only one of what is in use
	if (item == 0 || owned < (isReady ? 2 : 1))
		return;

	--owned;
	printMemberName(index);
	message("combat.pilfered");
}

void TownsOverworld::hurtMember(int index) {
	Data::TownsCharacter &c = party().member(index);
	int damage = _battle.getMonsterDamage(c);
	if (_map.place() == Data::TPLACE_CASTLE_OF_EXODUS)
		damage += EXODUS_DAMAGE;
	else if (_map.place() == Data::TPLACE_AMBROSIA)
		damage += AMBROSIA_DAMAGE;
	else if (_dungeon.isActive())
		damage += DUNGEON_DAMAGE;
	else if (!isInWorld())
		damage += TOWN_DAMAGE;

	c.damage(damage);
	drawPlayer(index);
	flashPlayer(index);
	message("combat.hit_2");
	if (!c.isAlive()) {
		_battle.remove(index);
		message("combat.killed");
	}
}

void TownsOverworld::printMemberName(int index) {
	_messageBox->applyFont();
	_messageBox->printMappedAscii(party().member(index)._name.c_str());
	_messageBox->advanceLine();
	printText("combat.colon");
}

void TownsOverworld::leaveBattle(bool isWon) {
	_battle.clear();
	_steps.clear();
	if (!party().leader().isAlive()) {
		die();
		return;
	}

	if (isWon) {
		message("combat.victory");
		for (int i = 0; i < 3; ++i)
			sound().playEffect(Shared::kEffectHit);
	}
	if (_dungeon.isActive()) {
		if (isWon)
			_dungeon.setCell(Data::TCELL_CHEST);
	} else {
		Data::TownsMonster &enemy = world()._monsters[_enemy];
		if (isWon)
			world().leaveRemains(_map, enemy, party()._vehicle == Data::TMONSTER_SHIP);
		else if (enemy._type != Data::TMONSTER_BRITISH)
			enemy._type = Data::TMONSTER_NONE;
	}

	playPlaceTune();
	updateSprite();
	_state = kStateCommand;
	if (_isAttacked) {
		if (isInWorld())
			world().spawnMonsters(_map, _x, _y);
		prompt();
	} else {
		finishTurn();
	}
}

} // namespace Views
} // namespace Ultima3
} // namespace Ultima
