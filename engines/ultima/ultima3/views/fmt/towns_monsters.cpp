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

#include "ultima/ultima3/ultima3.h"

namespace Ultima {
namespace Ultima3 {
namespace Views {

static const int SHOT_RANGE = 3;
static const int SHOT_SPRITE = 0x85;
static const int EXPLOSION_FRAMES = 6;
static const int BURST_FRAMES = 3;

// Chance in percent that the cannon misses
static const int MISS_PIRATE = 50;
static const int MISS_OTHERS = 75;

static const int BOMB_DAMAGE_MASK = 0x77;
static const int BOMB_DAMAGE = 8;

void TownsOverworld::board() {
	if (party()._vehicle != Data::TMONSTER_PARTY) {
		message("board.board");
		sound().playEffect(Shared::kEffectWhat);
		message("board.exit_first");
		return;
	}

	Data::TownsMonster *monster = isInWorld() ? world().findMonster(_x, _y) : nullptr;
	const int type = monster ? monster->_type : (int)Data::TMONSTER_NONE;
	if (type != Data::TMONSTER_HORSE && type != Data::TMONSTER_SHIP) {
		message("board.board");
		sound().playEffect(Shared::kEffectWhat);
		message("board.what");
		return;
	}

	message(type == Data::TMONSTER_HORSE ? "board.mount_horse" : "board.board_frigate");
	monster->_type = Data::TMONSTER_NONE;
	party()._vehicle = type;
	updateSprite();
}

void TownsOverworld::leaveVehicle() {
	const int vehicle = party()._vehicle;
	const int terrain = _map.getTerrain(_x, _y);

	message("board.exit");
	if (vehicle == Data::TMONSTER_PARTY) {
		sound().playEffect(Shared::kEffectWhat);
		message("board.nothing_boarded");
	} else if (!isInWorld() ||
			terrain != (vehicle == Data::TMONSTER_HORSE ? Data::TTILE_GRASS : Data::TTILE_WATER)) {
		sound().playEffect(Shared::kEffectFuzz);
		message("board.not_here");
	} else {
		world().leaveVehicle(vehicle, _x, _y);
		party()._vehicle = Data::TMONSTER_PARTY;
		updateSprite();
	}
}

void TownsOverworld::fire() {
	_messageBox->applyFont();
	print(*_messageBox, "fire.fire");
	if (party()._vehicle == Data::TMONSTER_SHIP) {
		askDirection(&TownsOverworld::fireCannon);
		return;
	}

	sound().playEffect(Shared::kEffectWhat);
	_messageBox->advanceLine();
	message("fire.what");
	message("fire.not_onboard");
}

void TownsOverworld::fireCannon(int direction) {
	const int deltaX = (direction == kEast) - (direction == kWest);
	const int deltaY = (direction == kSouth) - (direction == kNorth);
	Data::TownsMonster *monster = nullptr;
	int distance = 0;

	sound().playEffect(Shared::kEffectFire);
	while (distance < SHOT_RANGE && !monster) {
		++distance;
		const int x = Data::TownsMap::wrap(_x + deltaX * distance);
		const int y = Data::TownsMap::wrap(_y + deltaY * distance);
		addEffect(kViewCenter + deltaX * distance, kViewCenter + deltaY * distance, SHOT_SPRITE);
		if (world().isWhirlpool(x, y))
			return;

		// The Great Snake can't be hit
		monster = world().findMonster(x, y);
		if (monster && (monster->_type == Data::TMONSTER_SNAKE_1 ||
				monster->_type == Data::TMONSTER_SNAKE_2))
			monster = nullptr;
	}

	const bool isHit = monster && getRandomNumber(100) >=
		(monster->_type == Data::TMONSTER_PIRATE ? MISS_PIRATE : MISS_OTHERS);
	for (int i = 0; i < (isHit ? EXPLOSION_FRAMES : BURST_FRAMES); ++i)
		addEffect(kViewCenter + deltaX * distance, kViewCenter + deltaY * distance,
			SHOT_SPRITE + i);

	if (isHit) {
		sound().playEffect(Shared::kEffectHit);
		_messageBox->applyFont();
		print(*_messageBox, Data::TownsWorld::getTileKey(monster->_type));
		message("fire.destroyed");
		monster->_type = Data::TMONSTER_NONE;
	} else {
		message("fire.miss");
	}
}

void TownsOverworld::addEffect(int column, int row, int sprite) {
	const Effect effect = { column, row, sprite };
	_effects.push_back(effect);
}

void TownsOverworld::moveMonsters() {
	for (Data::TownsMonster &monster : world()._monsters) {
		if (!monster.isMoving())
			continue;

		// The shot starts where the monster was seen last
		int column;
		int row;
		const bool isInView = getViewPosition(monster._x, monster._y, column, row);
		if (!world().moveMonster(_map, monster, _x, _y)) {
			fight(monster);
			return;
		}
		if (monster.isPirateOrDragon() && isInView)
			monsterShoot(column, row);
		if (!party().leader().isAlive())
			return;
	}
}

void TownsOverworld::fight(Data::TownsMonster &monster) {
	// There is no combat yet, the party always wins
	message("combat.conflict");
	world().leaveRemains(_map, monster, party()._vehicle == Data::TMONSTER_SHIP);
}

void TownsOverworld::monsterShoot(int column, int row) {
	if (getRandomNumber(9) <= 4)
		return;

	// It flies straight or diagonally, so it can miss
	const int stepX = (column < kViewCenter) - (column > kViewCenter);
	const int stepY = (row < kViewCenter) - (row > kViewCenter);

	sound().playEffect(Shared::kEffectFire);
	addEffect(column, row, SHOT_SPRITE);
	for (int i = 0; i < SHOT_RANGE; ++i) {
		column += stepX;
		row += stepY;
		addEffect(column, row, SHOT_SPRITE);

		const byte tile = _map.getTile(_x + column - kViewCenter, _y + row - kViewCenter);
		if (tile == Data::TTILE_MOUNTAIN || tile == Data::TTILE_WALL)
			return;
		if (column == kViewCenter && row == kViewCenter) {
			hitByShot();
			return;
		}
	}

	for (int i = 0; i < BURST_FRAMES; ++i)
		addEffect(column, row, SHOT_SPRITE + i);
}

void TownsOverworld::hitByShot() {
	for (int i = 1; i < EXPLOSION_FRAMES; ++i)
		addEffect(kViewCenter, kViewCenter, SHOT_SPRITE + i);

	for (int i = 0; i < Data::TOWNS_PARTY_SIZE; ++i) {
		Data::TownsCharacter &c = party().member(i);
		if (!c.isAlive())
			continue;

		sound().playEffect(Shared::kEffectHit);
		c.damage(getRandomNumber(255) & BOMB_DAMAGE_MASK);
		c.damage(BOMB_DAMAGE);
		drawPlayer(i);
		flashPlayer(i);
	}
	updateSprite();
}

} // namespace Views
} // namespace Ultima3
} // namespace Ultima
