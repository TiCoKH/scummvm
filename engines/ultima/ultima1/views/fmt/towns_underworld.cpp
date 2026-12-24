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

// Dungeon part of the overworld view
#include "ultima/ultima1/views/fmt/towns_overworld.h"

namespace Ultima {
namespace Ultima1 {
namespace Views {

void TownsOverworld::enterDungeon() {
	const Data::TownsCharacter &c = player();

	// The turn ends when the player leaves
	_dungeon.enter(c._mapX, c._mapY, c._randomSeed);
	_levelBox = createBox(152, 25, 68, 20, 7, 0, 15, 14, 9);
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
		if (item == Data::TITEM_CHEST)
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
