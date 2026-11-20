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

#ifndef GOLDBOX_POOLRAD_WILDERNESS_MAP_H
#define GOLDBOX_POOLRAD_WILDERNESS_MAP_H

#include "common/scummsys.h"
#include "goldbox/poolrad/wilderness_atlas.h"

namespace Goldbox {
namespace Poolrad {

/**
 * Wilderness drawing geometry, the special squares and the one-time
 * YarashComplete world-state operation. Pure: the view and engine feed the
 * atlas, the area words and the persistent world state through small seams.
 */
class WildernessMap {
public:
	/** 5x5 canonical map window (MAP_DrawAreaMapBlock). */
	static const int kWindowCells = 5;

	/** Each cell is a 24x24 tile == three 8-pixel character cells. */
	static const int kCellPixels = 24;
	static const int kCharCell = 8;
	static const int kCharCellsPerTile = 3; // 24 / 8

	/** Map-window clamp bounds for the viewport origin (x 0..39, y 0..31). */
	static const int kMapWindowXMin = 0;
	static const int kMapWindowXMax = 39;
	static const int kMapWindowYMin = 0;
	static const int kMapWindowYMax = 31;

	/** 44x36 atlas dimensions (mirror WildernessAtlas / combat constants). */
	static const int kAtlasCols = 44;
	static const int kAtlasRows = 36;

	/** Sentinel for an empty/baseline cell (one-based id 0). */
	static const uint8 kEmptyId = 0;

	/** Tile slot that means "no tile" (baseline/empty cell). */
	static const int kNoTileSlot = -1;

	// --------------------------------------------------------------------
	// Draw geometry (Req 39.1)
	// --------------------------------------------------------------------

	/**
	 * Clamp a prospective 5x5 map-window origin to x 0..39 / y 0..31. Returns
	 * true if either axis was clamped. The window origin and the marker cell
	 * are computed INDEPENDENTLY, so this clamp never shifts the marker.
	 */
	static bool clampViewportOrigin(int &originX, int &originY);

	/**
	 * Resolve a ONE-BASED atlas/override id to a decoded tile slot, SUBTRACTING
	 * ONE exactly once here. id 0 -> kNoTileSlot (baseline/empty, NOT slot -1
	 * used as a real index); id N>=1 -> slot N-1. The platform blitter MUST NOT
	 * subtract again.
	 */
	static int idToTileSlot(uint16 oneBasedId);

	/**
	 * Read-only grid-read seam, so the geometry can be tested against a fake
	 * grid without WildernessAtlas. Returns the one-based id at an atlas cell
	 * (0 == empty/out of range).
	 */
	class GridReader {
	public:
		virtual ~GridReader() {}
		virtual uint8 idAt(int atlasX, int atlasY) = 0;
		/**
		 * Index of the special square at a cell, or -1; @p icon receives its
		 * other one-based icon id.
		 */
		virtual int specialAt(int atlasX, int atlasY, uint16 &icon) = 0;
	};

	/** GridReader backed by the loaded WildernessAtlas. */
	class AtlasGridReader : public GridReader {
	public:
		explicit AtlasGridReader(const WildernessAtlas &atlas)
			: _atlas(atlas) {}
		uint8 idAt(int atlasX, int atlasY) override;
		int specialAt(int atlasX, int atlasY, uint16 &icon) override;

	private:
		const WildernessAtlas &_atlas;
	};

	/**
	 * One resolved window cell: its atlas coordinates, the final one-based id
	 * (after the site-override resolver) and the subtract-one-once tile slot.
	 */
	struct WindowCell {
		int atlasX;
		int atlasY;
		uint8 baseId;   // grid id before a special square's icon
		uint16 finalId; // id drawn (one-based, up to 256)
		int tileSlot;   // finalId - 1, or kNoTileSlot when finalId == 0
		bool inRange;   // atlas cell is within 0..43 / 0..35

		WindowCell()
			: atlasX(0), atlasY(0), baseId(0), finalId(0),
			  tileSlot(kNoTileSlot), inRange(false) {}
	};

	/** Fully-resolved 5x5 window. */
	struct Window {
		WindowCell cells[kWindowCells][kWindowCells];

		Window() {}

		const WindowCell &at(int row, int col) const {
			return cells[row][col];
		}
	};

	// --------------------------------------------------------------------
	// Special squares
	// --------------------------------------------------------------------

	/** Area-word reader for the special squares' conditions. */
	class AreaReader {
	public:
		virtual ~AreaReader() {}
		virtual uint8 read8(uint16 vmAddr) = 0;
	};

	/**
	 * True when special square @p index shows its other icon: any of its
	 * area-word tests holds (a town's gate, the tents, the pyramid, ...).
	 */
	static bool specialShown(int index, AreaReader &area);

	// --------------------------------------------------------------------
	// Window builder
	// --------------------------------------------------------------------

	/**
	 * Build the resolved 5x5 window for a given atlas origin. The origin is
	 * clamped to x 0..39 / y 0..31 first; each cell is read from @p grid, a
	 * special square shown by @p area takes its other icon, then the
	 * subtract-one-once tile-slot rule applies.
	 */
	static Window buildWindow(int originAtlasX, int originAtlasY,
			GridReader &grid, AreaReader &area);

	// --------------------------------------------------------------------
	// Marker (Req 39.4)
	// --------------------------------------------------------------------

	/** Marker cell within the 5x5 window (col,row) plus validity. */
	struct MarkerCell {
		int col;      // 0..4 within the window
		int row;      // 0..4 within the window
		bool visible; // true when the party cell lies inside the window

		MarkerCell() : col(0), row(0), visible(false) {}
	};

	/**
	 * Compute the marker cell INDEPENDENTLY of the viewport-origin clamp: given
	 * the UNCLAMPED prospective origin and the party's atlas cell, the marker
	 * is party - clampedOrigin, where the origin is clamped exactly as
	 * clampViewportOrigin() does. Because the origin is clamped but the party
	 * cell is not, the marker drifts toward the window edge at map borders
	 * instead of staying pinned to the centre. Pure: no RNG/quest mutation.
	 */
	static MarkerCell markerCell(int prospectiveOriginX, int prospectiveOriginY,
			int partyAtlasX, int partyAtlasY);

	// --------------------------------------------------------------------
	// YarashComplete one-time world-state op (Req 39.4)
	// --------------------------------------------------------------------

	/**
	 * Persistent world state for the Yarash gate: the mission area word and
	 * the "land healed" area word that opens the river. Both are saved with
	 * the game, so the op stays idempotent across redraw and save/load.
	 */
	class WorldState {
	public:
		virtual ~WorldState() {}

		/** The mission area word (the central-region gate wants 254). */
		virtual uint8 mission() = 0;

		/** The land is healed: the stinking river is passable. */
		virtual bool yarashPyramidLeft() = 0;

		/** Set or clear the "land healed" area word. */
		virtual void setYarashPyramidLeft(bool open) = 0;
	};

	/** Mission value that marks the central-region YarashComplete gate. */
	static const uint8 kMissionYarashComplete = 254;

	/**
	 * True when the central-region YarashComplete gate condition holds:
	 * mission == 254 AND the pyramid-left flag is still 0 (closed). Read-only.
	 */
	static bool shouldRunYarashComplete(WorldState &world);

	/**
	 * The one-time YarashComplete world change: when the gate holds (mission
	 * 254 AND pyramid-left 0) it OPENS the river by setting the persistent
	 * pyramid-left flag, then returns true (ran). When the gate does not hold
	 * (wrong mission, or already open) it does NOTHING and returns false. Being
	 * guarded by the persistent flag makes it IDEMPOTENT: a second call after
	 * a redraw / save-load re-entry is a no-op. Mutates only the persistent
	 * world-state flag - no movement, quests or RNG.
	 */
	static bool runYarashComplete(WorldState &world);
};

} // namespace Poolrad
} // namespace Goldbox

#endif // GOLDBOX_POOLRAD_WILDERNESS_MAP_H
