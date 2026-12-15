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

#include "wizardry/views/maze/map_view.h"
#include "wizardry/data/globals.h"
#include "wizardry/ui/automap.h"

namespace Wizardry {
namespace InMaze {

namespace {

// The map with its frame at the left, the legend at the right
enum {
	kFrameCol = 0,
	kFrameSize = MazeLevel::kSize + 2,
	kPanelCol = 23,
	kLegendOffset = 7   ///< rows below the top of the frame
};

struct LegendEntry {
	int icon;
	const char *text;
};

const LegendEntry kLegend[] = {
	{ AutomapDrawer::kIconParty, "PARTY" },
	{ AutomapDrawer::kIconStairsUp, "STAIRS UP" },
	{ AutomapDrawer::kIconStairsDown, "STAIRS DOWN" },
	{ AutomapDrawer::kIconElevator, "ELEVATOR" },
	{ AutomapDrawer::kIconPit, "PIT" },
	{ AutomapDrawer::kIconChute, "CHUTE" },
	{ AutomapDrawer::kIconSpinner, "SPINNER" },
	{ AutomapDrawer::kIconTransfer, "TELEPORT" },
	{ AutomapDrawer::kIconDark, "DARKNESS" },
	{ AutomapDrawer::kIconDamage, "DAMAGE" },
	{ AutomapDrawer::kIconFizzle, "ANTI-MAGIC" },
	{ AutomapDrawer::kIconSpecial, "EVENT" },
	{ AutomapDrawer::kIconEncounter, "FIGHT" },
	{ AutomapDrawer::kIconNone, "DOOR" }
};

const LegendEntry kBlockLegend[] = {
	{ AutomapDrawer::kIconParty, "PARTY" },
	{ AutomapDrawer::kIconSpecial, "SPECIAL" },
	{ AutomapDrawer::kIconNone, "DOOR" }
};

void drawFrame(AutomapDrawer &drawer, int frameRow) {
	const int left = kFrameCol, right = kFrameCol + kFrameSize - 1;
	const int top = frameRow, bottom = frameRow + kFrameSize - 1;
	for (int col = left + 1; col < right; ++col) {
		drawer.drawFrameTile(col, top, false, false, true, true);
		drawer.drawFrameTile(col, bottom, false, false, true, true);
	}
	for (int row = top + 1; row < bottom; ++row) {
		drawer.drawFrameTile(left, row, true, true, false, false);
		drawer.drawFrameTile(right, row, true, true, false, false);
	}
	drawer.drawFrameTile(left, top, false, true, false, true);
	drawer.drawFrameTile(right, top, false, true, true, false);
	drawer.drawFrameTile(left, bottom, true, false, false, true);
	drawer.drawFrameTile(right, bottom, true, false, true, false);
}

void drawLegend(AutomapDrawer &drawer, const LegendEntry *legend, uint count, int legendRow) {
	const uint noWalls[4] = { kOpen, kOpen, kOpen, kOpen };
	const uint doors[4] = { kOpen, kDoor, kOpen, kDoor };
	for (uint i = 0; i < count; ++i) {
		const int icon = legend[i].icon;
		drawer.drawSquare(kPanelCol, legendRow + i, icon == AutomapDrawer::kIconNone ? doors : noWalls,
			icon, icon == AutomapDrawer::kIconParty ? kEast : kNorth);
	}
}

} // End of anonymous namespace

void MapView::drawTiles(TextWindow &window) {
	const MazeState &state = _G(mazeState);

	_G(tiles).clear();
	window.clear();
	drawMap(window, _G(mazeLevel), state.level, &_G(explored), state, 1);
	window.PRINTSTR(1, window.height() - 1, "PRESS ANY KEY");
}

bool MapView::msgKeypress(const KeypressMessage &msg) {
	close();
	return true;
}

bool MapView::msgMouseDown(const MouseDownMessage &msg) {
	close();
	return true;
}

void MapView::drawMap(TextWindow &window, const MazeLevel &level, int levelNumber,
		const ExploredMap *explored, const MazeState &party, int frameRow) {
	const TileRenderer &renderer = _G(renderer);

	TileImage image;
	image.create(window.width(), window.height(), renderer.dataTileWidth(), renderer.dataTileHeight());
	AutomapDrawer drawer(image, renderer.inkColour());

	drawFrame(drawer, frameRow);
	drawer.drawLevel(kFrameCol + 1, frameRow + 1, level, levelNumber, explored, party);

	const int legendRow = frameRow + kLegendOffset;
	drawLegend(drawer, kLegend, ARRAYSIZE(kLegend), legendRow);

	window.showImage(image, 0, 0, true);

	window.PRINTSTR(kPanelCol, frameRow + 1, Common::String::format("LEVEL %d", levelNumber));
	window.PRINTSTR(kPanelCol, frameRow + 3, Common::String::format("X %d / Y %d", party.x, party.y));
	window.PRINTSTR(kPanelCol, frameRow + 4, Common::String::format("FACING %c", "NESW"[party.facing & 3]));
	for (uint i = 0; i < ARRAYSIZE(kLegend); ++i)
		window.PRINTSTR(kPanelCol + 2, legendRow + i, kLegend[i].text);
}

void MapView::drawBlockMap(TextWindow &window, const BlockMaze &level, int levelNumber,
		const MazeState &party, int frameRow) {
	enum {
		kSquareRow = 6,   ///< below the top of the frame
		kMaxShown = 3     ///< special squares listed, three rows each
	};

	const TileRenderer &renderer = _G(renderer);

	TileImage image;
	image.create(window.width(), window.height(), renderer.dataTileWidth(), renderer.dataTileHeight());
	AutomapDrawer drawer(image, renderer.inkColour());
	drawFrame(drawer, frameRow);

	// The party in the middle, north at the top
	const int size = MazeLevel::kSize;
	const int left = party.x - size / 2, bottom = party.y - size / 2;
	for (int row = 0; row < size; ++row) {
		for (int col = 0; col < size; ++col) {
			const int x = left + col, y = bottom + size - 1 - row;
			uint block;
			int bx, by;
			if (!level.findBlock(x, y, block, bx, by))
				continue;

			uint walls[4];
			for (int side = kNorth; side <= kWest; ++side)
				walls[side] = level.wall(x, y, side);
			uint index;
			const bool here = (x == party.x && y == party.y);
			const int icon = here ? AutomapDrawer::kIconParty :
				level.squaresAt(x, y, &index, 1) ? AutomapDrawer::kIconSpecial : AutomapDrawer::kIconNone;
			drawer.drawSquare(kFrameCol + 1 + col, frameRow + 1 + row, walls, icon, here ? party.facing : kNorth);
		}
	}

	const int legendRow = frameRow + kFrameSize - 1 - ARRAYSIZE(kBlockLegend);
	drawLegend(drawer, kBlockLegend, ARRAYSIZE(kBlockLegend), legendRow);
	window.showImage(image, 0, 0, true);

	window.PRINTSTR(kPanelCol, frameRow + 1, Common::String::format("LEVEL %d", levelNumber));
	window.PRINTSTR(kPanelCol, frameRow + 2, Common::String::format("X %d / Y %d", party.x, party.y));
	window.PRINTSTR(kPanelCol, frameRow + 3, Common::String::format("FACING %c", "NESW"[party.facing & 3]));
	uint block;
	int bx, by;
	if (level.findBlock(party.x, party.y, block, bx, by))
		window.PRINTSTR(kPanelCol, frameRow + 4, Common::String::format("BLOCK %u: %d,%d", block, bx, by));
	else
		window.PRINTSTR(kPanelCol, frameRow + 4, "ROCK");

	// Each special square: its entry and type, its numbers, its flag
	uint indices[kMaxShown];
	const uint count = level.squaresAt(party.x, party.y, indices, kMaxShown);
	for (uint i = 0; i < count; ++i) {
		const BlockMaze::Square &s = level.square(indices[i]);
		const int row = frameRow + kSquareRow + i * 3;
		window.PRINTSTR(kPanelCol, row, Common::String::format("%u ", indices[i]) + BlockMaze::typeName(s.type));
		window.PRINTSTR(kPanelCol, row + 1, Common::String::format(" A%d B%u", s.a, s.b));
		int destLevel, destX, destY;
		uint destBlock;
		BlockMaze::decodePlace(s.c, destLevel, destBlock, destX, destY);
		if (s.type == BlockMaze::kSpecialPassage)
			window.PRINTSTR(kPanelCol, row + 2, Common::String::format(" TO %d:%u %d,%d", destLevel, destBlock, destX, destY));
		else if (s.type == BlockMaze::kSpecialSetWalls)
			window.PRINTSTR(kPanelCol, row + 2, Common::String::format(" AT %u %d,%d", destBlock, destX, destY));
		else
			window.PRINTSTR(kPanelCol, row + 2, Common::String::format(" C%d F%u", s.c, s.flag));
	}

	for (uint i = 0; i < ARRAYSIZE(kBlockLegend); ++i)
		window.PRINTSTR(kPanelCol + 2, legendRow + i, kBlockLegend[i].text);
}

} // End of namespace InMaze
} // End of namespace Wizardry
