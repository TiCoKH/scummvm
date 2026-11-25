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

#ifndef GOLDBOX_POOLRAD_OVERLAND_MAP_H
#define GOLDBOX_POOLRAD_OVERLAND_MAP_H

#include "common/array.h"
#include "common/ptr.h"
#include "goldbox/core/coords.h"
#include "goldbox/gfx/pic.h"
#include "goldbox/gfx/surface.h"
#include "goldbox/poolrad/wilderness_atlas.h"

namespace Goldbox {
namespace Poolrad {

/** Draws the wilderness: a 5x5 window of overworld icons and the party. */
class OverlandMap {
public:
	/** Draw map type 2-4 (west, central, east) around the party's position. */
	void draw(Surface &s, uint8 mapType, const TilePos &pos,
		const WildernessAtlas &atlas);

private:
	// origin: top left atlas cell of the window, not yet clamped.
	void drawIcons(Surface &s, int originX, int originY,
		const WildernessAtlas &atlas);
	void drawMarker(Surface &s, int originX, int originY, int partyX, int partyY);
	void loadIcons();

	uint8 _markerFrame = 0;
	// SQRPACI blocks 1 and 2, 128 frames each, loaded at the first draw.
	Common::Array<Common::SharedPtr<::Goldbox::Gfx::Pic> > _icons;
};

} // namespace Poolrad
} // namespace Goldbox

#endif // GOLDBOX_POOLRAD_OVERLAND_MAP_H
