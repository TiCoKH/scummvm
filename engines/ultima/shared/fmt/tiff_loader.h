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


#ifndef ULTIMA_SHARED_FMT_TIFF_LOADER_H
#define ULTIMA_SHARED_FMT_TIFF_LOADER_H

#include "common/str.h"
#include "graphics/surface.h"
#include "ultima/shared/fmt/tiff.h"

namespace Ultima {
namespace Shared {

/**
 * Class for loading TIFF files.
 *
 */
class TIFFLoader {
	
protected:
	TIFFLoader() {} // Protected constructor to prevent instances

public:
	/**
	 * Decode an uncompressed, single-strip FM Towns TIFF image.
	 * Packed 32K-color images retain their native B5R5G5 format and
	 * superimpose bit (not alpha); use the surface format for RGB conversion.
	 * Indexed images contain palette indices and use the engine's active palette.
	 * @param[in] filepath          file name.
	 * @param[out] dest         if successful, surface will contain the image
	 *                          data (storage is allocated via create).
	 * @return false on open or decode failure, leaving dest unchanged
	 *
	 * @remark On success, the destination's previous image buffer is freed.
	 *         The caller owns the replacement buffer.
	 */

	static bool loadTIFFImage(const Common::String &filepath, Graphics::Surface *dest);

	/**
	 * Read the pixels of a 16-color image with tiles, one byte per pixel.
	 * Its header is ignored, as not all of the files have a valid one.
	 */
	static bool loadTiles(const char *fileName, byte *dest, int pixels);
};
/** @} */
} // End of namespace Shared
} // End of namespace Ultima 

#endif
