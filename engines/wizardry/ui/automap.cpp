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

#include "wizardry/ui/automap.h"

namespace Wizardry {

// 6x6 icons, bit 7 the leftmost pixel. The party faces north.
static const byte kIcons[AutomapDrawer::kIconCount][6] = {
	{ 0x30, 0x78, 0xfc, 0x30, 0x30, 0x30 },   // party
	{ 0x0c, 0x0c, 0x3c, 0x3c, 0xfc, 0xfc },   // stairs up
	{ 0xc0, 0xc0, 0xf0, 0xf0, 0xfc, 0xfc },   // stairs down
	{ 0x78, 0x84, 0xb4, 0xb4, 0x84, 0x78 },   // pit
	{ 0x30, 0x30, 0xfc, 0x78, 0x30, 0xfc },   // chute
	{ 0x74, 0x8c, 0x9c, 0xe4, 0xc4, 0xb8 },   // spinner
	{ 0x88, 0x20, 0x88, 0x20, 0x88, 0x20 },   // darkness
	{ 0x30, 0x48, 0xb4, 0xb4, 0x48, 0x30 },   // teleporter
	{ 0x84, 0x48, 0x30, 0x30, 0x48, 0x84 },   // damage
	{ 0x30, 0x78, 0x30, 0x30, 0x78, 0x30 },   // elevator
	{ 0xfc, 0xfc, 0xfc, 0xfc, 0xfc, 0xfc },   // rock
	{ 0x78, 0x8c, 0x94, 0xa4, 0xc4, 0x78 },   // spells fizzle
	{ 0x30, 0x30, 0x30, 0x30, 0x00, 0x30 },   // special
	{ 0x78, 0xfc, 0xb4, 0xfc, 0x78, 0x50 }    // fixed encounter
};

void AutomapDrawer::plot(int col, int row, int x, int y) {
	const int sx = _image.tileW / 8, sy = _image.tileH / 8;
	if (sx < 1 || sy < 1 || col < 0 || row < 0 || col >= _image.cols || row >= _image.rows)
		return;

	for (int dy = 0; dy < sy; ++dy) {
		byte *p = _image.getBasePtr(col * _image.tileW + x * sx, row * _image.tileH + y * sy + dy);
		for (int dx = 0; dx < sx; ++dx)
			p[dx] = _ink;
	}
}

void AutomapDrawer::drawSquare(int col, int row, const uint walls[4], int icon, int facing) {
	plot(col, row, 0, 0);
	plot(col, row, 7, 0);
	plot(col, row, 0, 7);
	plot(col, row, 7, 7);

	// A door is a wall with two gaps; a hidden door shows as a wall
	for (int side = kNorth; side <= kWest; ++side) {
		if (walls[side] == kOpen)
			continue;
		for (int i = 0; i < 8; ++i) {
			if (walls[side] == kDoor && (i == 2 || i == 5))
				continue;
			switch (side) {
			case kNorth:
				plot(col, row, i, 0);
				break;
			case kEast:
				plot(col, row, 7, i);
				break;
			case kSouth:
				plot(col, row, i, 7);
				break;
			default:
				plot(col, row, 0, i);
				break;
			}
		}
	}

	if (icon < 0 || icon >= kIconCount)
		return;
	for (int y = 0; y < 6; ++y) {
		for (int x = 0; x < 6; ++x) {
			// Turned clockwise once for each step of the facing
			int sx = x, sy = y;
			for (int turn = 0; turn < (facing & 3); ++turn) {
				const int t = sx;
				sx = sy;
				sy = 5 - t;
			}
			if (kIcons[icon][sy] & (0x80 >> sx))
				plot(col, row, x + 1, y + 1);
		}
	}
}

void AutomapDrawer::drawFrameTile(int col, int row, bool up, bool down, bool left, bool right) {
	for (int i = 0; i < 8; ++i) {
		if ((left && i <= 3) || (right && i >= 3))
			plot(col, row, i, 3);
		if ((up && i <= 3) || (down && i >= 3))
			plot(col, row, 3, i);
	}
}

void AutomapDrawer::drawLevel(int col, int row, const MazeLevel &level, int levelNumber,
		const ExploredMap *explored, const MazeState &party) {
	for (int y = 0; y < MazeLevel::kSize; ++y) {
		for (int x = 0; x < MazeLevel::kSize; ++x) {
			if (explored && !explored->isKnown(levelNumber, x, y))
				continue;

			uint walls[4];
			for (int side = kNorth; side <= kWest; ++side)
				walls[side] = level.wall(x, y, side);

			const bool here = (x == party.x && y == party.y && levelNumber == party.level);
			drawSquare(col + x, row + MazeLevel::kSize - 1 - y, walls,
				here ? kIconParty : iconFor(level, levelNumber, x, y, party), here ? party.facing : kNorth);
		}
	}
}

int AutomapDrawer::iconFor(const MazeLevel &level, int levelNumber, int x, int y, const MazeState &party) {
	const uint index = level.squareIndex(x, y);

	switch (level.squareType(index)) {
	case kSquareStairs:
		return party.isAbove(level.aux(0, index), levelNumber) ? kIconStairsUp : kIconStairsDown;
	case kSquarePit:
		return kIconPit;
	case kSquareChute:
		return kIconChute;
	case kSquareSpinner:
		return kIconSpinner;
	case kSquareDark:
		return kIconDark;
	case kSquareTransfer:
		return kIconTransfer;
	case kSquareDamage:
		return kIconDamage;
	case kSquareElevator:
		return kIconElevator;
	case kSquareRock:
		return kIconRock;
	case kSquareFizzle:
		return kIconFizzle;
	case kSquareSpecial:
		return kIconSpecial;
	case kSquareEncounter:
		return kIconEncounter;
	default:
		return kIconNone;
	}
}

} // End of namespace Wizardry
