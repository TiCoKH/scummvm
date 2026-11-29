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

#ifndef GOLDBOX_CURSE_CURSE_VIEW3D_H
#define GOLDBOX_CURSE_CURSE_VIEW3D_H

#include "goldbox/ecl/runtime_layout.h"
#include "goldbox/gfx/pic.h"
#include "goldbox/gfx/surface.h"

namespace Goldbox {
namespace ECL {
class AddressSpace;
}

namespace Curse {

/**
 * View3D.DrawBackdrop and MapView's sky color (EGA): the sky or ceiling
 * band, a black band and a dark gray floor, the sun and the north sky under
 * an open light cyan sky, then the horizon picture over the floor.
 */
class Backdrop {
public:
	~Backdrop();

	/**
	 * Draw into the 3D viewport.
	 * @param dir The party's facing, 0-3 (north, east, south, west)
	 */
	void draw(Surface &s, const ECL::AddressSpace &mem,
		const ECL::EclLayoutAccess &layout, uint8 dir);

private:
	void loadPictures();
	void freePictures();

	Goldbox::Gfx::Pic *_northSky = nullptr;
	Goldbox::Gfx::Pic *_sun = nullptr;
	Goldbox::Gfx::Pic *_horizon = nullptr;
	bool _loaded = false;
};

} // namespace Curse
} // namespace Goldbox

#endif // GOLDBOX_CURSE_CURSE_VIEW3D_H
