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
 * Assisted-by: Claude:claude-opus-4.6
 */

#include "goldbox/poolrad/wilderness_map.h"

namespace Goldbox {
namespace Poolrad {

// The special squares' conditions (area words, ScummVM VM addresses), in
// the order of the program's special square table. A square shows its other
// icon while any of its tests holds.
enum SpecialTestOp {
	kTestNever,
	kTestAlways,
	kTestNotEqual,
	kTestBitSet,
	kTestBitClear,
	kTestAbove,
	kTestEqual
};

struct SpecialTest {
	uint16 vmAddr;
	uint8 op;
	uint8 value;
};

static const int kSpecialTests = 3;

static const SpecialTest kSpecialSquareTests[WildernessAtlas::kSpecialCount][kSpecialTests] = {
	{ { 0, kTestNever, 0 }, { 0, kTestNever, 0 }, { 0, kTestNever, 0 } },
	{ { 0, kTestNever, 0 }, { 0, kTestNever, 0 }, { 0, kTestNever, 0 } },
	{ { 0x4A8C, kTestNotEqual, 0xFF }, { 0, kTestNever, 0 }, { 0, kTestNever, 0 } },
	{ { 0x4AD2, kTestNotEqual, 0 }, { 0x4A7C, kTestBitSet, 8 }, { 0x4A9F, kTestEqual, 0 } },
	{ { 0x4AA0, kTestBitClear, 2 }, { 0, kTestNever, 0 }, { 0, kTestNever, 0 } },
	{ { 0, kTestAlways, 0 }, { 0, kTestNever, 0 }, { 0, kTestNever, 0 } },
	{ { 0x4AA0, kTestBitClear, 1 }, { 0, kTestNever, 0 }, { 0, kTestNever, 0 } },
	{ { 0x4AB3, kTestAbove, 0xFD }, { 0, kTestNever, 0 }, { 0, kTestNever, 0 } },
	{ { 0x4AB3, kTestAbove, 0xFD }, { 0, kTestNever, 0 }, { 0, kTestNever, 0 } }
};

static bool testHolds(const SpecialTest &test, WildernessMap::AreaReader &area) {
	if (test.op == kTestNever)
		return false;
	if (test.op == kTestAlways)
		return true;
	const uint8 v = area.read8(test.vmAddr);
	switch (test.op) {
	case kTestNotEqual:
		return v != test.value;
	case kTestBitSet:
		return (v & test.value) != 0;
	case kTestBitClear:
		return (v & test.value) == 0;
	case kTestAbove:
		return v > test.value;
	case kTestEqual:
		return v == test.value;
	default:
		return false;
	}
}

// --- Grid-read seam -------------------------------------------------------

uint8 WildernessMap::AtlasGridReader::idAt(int atlasX, int atlasY) {
	return _atlas.terrainIdAt(atlasX, atlasY);
}

int WildernessMap::AtlasGridReader::specialAt(int atlasX, int atlasY,
		uint16 &icon) {
	return _atlas.specialAt(atlasX, atlasY, icon);
}

// --- Draw geometry (Req 39.1) ---------------------------------------------

bool WildernessMap::clampViewportOrigin(int &originX, int &originY) {
	bool clamped = false;
	if (originX < kMapWindowXMin) { originX = kMapWindowXMin; clamped = true; }
	if (originX > kMapWindowXMax) { originX = kMapWindowXMax; clamped = true; }
	if (originY < kMapWindowYMin) { originY = kMapWindowYMin; clamped = true; }
	if (originY > kMapWindowYMax) { originY = kMapWindowYMax; clamped = true; }
	return clamped;
}

int WildernessMap::idToTileSlot(uint16 oneBasedId) {
	// SUBTRACT ONE exactly ONCE here. id 0 == baseline/empty (NOT slot -1 used
	// as an index); id N>=1 == slot N-1. The blitter must NOT subtract again.
	if (oneBasedId == 0)
		return kNoTileSlot;
	return (int)oneBasedId - 1;
}

// --- Special squares -----------------------------------------------------

bool WildernessMap::specialShown(int index, AreaReader &area) {
	if (index < 0 || index >= WildernessAtlas::kSpecialCount)
		return false;
	for (int i = 0; i < kSpecialTests; ++i) {
		if (testHolds(kSpecialSquareTests[index][i], area))
			return true;
	}
	return false;
}

// --- Window builder ------------------------------------------------------

WildernessMap::Window WildernessMap::buildWindow(int originAtlasX,
		int originAtlasY, GridReader &grid, AreaReader &area) {
	Window window;

	// Clamp the window origin to x 0..39 / y 0..31 FIRST.
	int ox = originAtlasX;
	int oy = originAtlasY;
	clampViewportOrigin(ox, oy);

	for (int row = 0; row < kWindowCells; ++row) {
		for (int col = 0; col < kWindowCells; ++col) {
			WindowCell &cell = window.cells[row][col];
			const int ax = ox + col;
			const int ay = oy + row;
			cell.atlasX = ax;
			cell.atlasY = ay;
			cell.inRange = (ax >= 0 && ax < kAtlasCols &&
				ay >= 0 && ay < kAtlasRows);

			const uint8 baseId = cell.inRange ? grid.idAt(ax, ay) : kEmptyId;
			cell.baseId = baseId;
			cell.finalId = baseId;
			uint16 icon = 0;
			const int special = cell.inRange ? grid.specialAt(ax, ay, icon) : -1;
			if (special >= 0 && specialShown(special, area))
				cell.finalId = icon;
			cell.tileSlot = idToTileSlot(cell.finalId);
		}
	}
	return window;
}

// --- Marker (Req 39.4) -----------------------------------------------------

WildernessMap::MarkerCell WildernessMap::markerCell(int prospectiveOriginX,
		int prospectiveOriginY, int partyAtlasX, int partyAtlasY) {
	MarkerCell marker;

	// Clamp the ORIGIN only; the party cell is NOT clamped. The marker is the
	// party cell relative to the clamped origin, computed INDEPENDENTLY of the
	// origin clamp so it drifts toward the window edge at map borders.
	int ox = prospectiveOriginX;
	int oy = prospectiveOriginY;
	clampViewportOrigin(ox, oy);

	marker.col = partyAtlasX - ox;
	marker.row = partyAtlasY - oy;
	marker.visible = (marker.col >= 0 && marker.col < kWindowCells &&
		marker.row >= 0 && marker.row < kWindowCells);
	return marker;
}

// --- YarashComplete one-time world-state op (Req 39.4) ---------------------

bool WildernessMap::shouldRunYarashComplete(WorldState &world) {
	// Gate: mission == 254 AND the pyramid-left flag is still 0 (closed).
	return world.mission() == kMissionYarashComplete &&
		!world.yarashPyramidLeft();
}

bool WildernessMap::runYarashComplete(WorldState &world) {
	if (!shouldRunYarashComplete(world))
		return false; // wrong mission or already open: idempotent no-op

	// One-time world change: OPEN the river by flipping the persistent
	// pyramid-left flag. Guarded by that same persistent flag, so a redraw /
	// save-load re-entry hits the shouldRun guard above and does nothing.
	world.setYarashPyramidLeft(true);
	return true;
}

} // namespace Poolrad
} // namespace Goldbox
