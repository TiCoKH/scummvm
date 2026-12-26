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

#include "ultima/ultima1/gfx/fmt/towns_dungeon_view.h"

namespace Ultima {
namespace Ultima1 {
namespace Gfx {

using namespace Data;

bool TownsDungeonView::load() {
	_view.setChestsLikeUltima1();
	return _view.load();
}

void TownsDungeonView::draw(byte *dest, int pitch, const TownsDungeon &dungeon) const {
	const int ROWS = Shared::TownsDungeonScene::kRows;
	const int COLUMNS = Shared::TownsDungeonScene::kColumns;

	// The tiles have the same numbers there
	Shared::TownsDungeonScene scene;
	for (int row = 0; row < ROWS; ++row) {
		for (int column = 0; column < COLUMNS; ++column)
			scene._tiles[row][column] = dungeon.getTile(ROWS - 1 - row, column - COLUMNS / 2);
	}

	scene._monsterDistance = findMonster(dungeon);
	if (scene._monsterDistance != 0)
		scene._monsterType = dungeon.getMonster(scene._monsterDistance)->_type;
	_view.draw(dest, pitch, scene);
}

int TownsDungeonView::findMonster(const TownsDungeon &dungeon) {
	if (dungeon.getTile(0, 0) == TDUNGEON_SECRET_DOOR)
		return 0;

	for (int distance = 1; distance <= kMonsterDistances; ++distance) {
		const byte tile = dungeon.getTile(distance, 0);
		if (tile == TDUNGEON_WALL || tile == TDUNGEON_SECRET_DOOR || tile == TDUNGEON_DOOR)
			return 0;
		if (dungeon.getMonster(distance))
			return distance;
	}
	return 0;
}

} // namespace Gfx
} // namespace Ultima1
} // namespace Ultima
