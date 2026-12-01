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

#ifndef GOLDBOX_GFX_BACKEND_AMIGA_GFX_FILE_H
#define GOLDBOX_GFX_BACKEND_AMIGA_GFX_FILE_H

#include "common/path.h"
#include "graphics/managed_surface.h"

namespace Goldbox {
namespace Gfx {

/**
 * Read the images firstId..firstId + count - 1 of a poolradamigagfx.dat
 * (built by devtools/create_goldbox/poolrad/create_amiga_gfx.py) into
 * images[0..count - 1].
 * @return false if the file is missing, malformed or lacks one of them
 */
bool loadAmigaGfxImages(const Common::Path &fileName, uint16 firstId,
	uint16 count, Graphics::ManagedSurface *images);

} // namespace Gfx
} // namespace Goldbox

#endif
