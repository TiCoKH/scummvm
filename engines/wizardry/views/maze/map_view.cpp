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
	kLegendOffset = 6   ///< rows below the top of the frame
};

struct LegendEntry {
	int icon;
	const char *text;
};

const LegendEntry LEGEND[] = {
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

} // End of anonymous namespace

void MapView::drawTiles(TextWindow &window) {
	const MazeState &state = _G(mazeState);

	_G(tiles).clear();
	window.clear();
	window.PRINTSTR(1, 0, Common::String::format("MAP OF LEVEL %d", state.level));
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

	drawer.drawLevel(left + 1, top + 1, level, levelNumber, explored, party);

	const int legendRow = frameRow + kLegendOffset;
	const uint noWalls[4] = { kOpen, kOpen, kOpen, kOpen };
	const uint doors[4] = { kOpen, kDoor, kOpen, kDoor };
	for (uint i = 0; i < ARRAYSIZE(LEGEND); ++i) {
		const int icon = LEGEND[i].icon;
		drawer.drawSquare(kPanelCol, legendRow + i, icon == AutomapDrawer::kIconNone ? doors : noWalls,
			icon, icon == AutomapDrawer::kIconParty ? kEast : kNorth);
	}

	window.showImage(image, 0, 0, true);

	window.PRINTSTR(kPanelCol, frameRow + 1, Common::String::format("%2d EAST", party.x));
	window.PRINTSTR(kPanelCol, frameRow + 2, Common::String::format("%2d NORTH", party.y));
	window.PRINTSTR(kPanelCol, frameRow + 3, Common::String::format("FACING %c", "NESW"[party.facing & 3]));
	for (uint i = 0; i < ARRAYSIZE(LEGEND); ++i)
		window.PRINTSTR(kPanelCol + 2, legendRow + i, LEGEND[i].text);
}

} // End of namespace InMaze
} // End of namespace Wizardry
