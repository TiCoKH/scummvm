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


#include "ultima/shared/fmt/tiff_loader.h"
#include "ultima/shared/fmt/tiff.h"
#include "common/file.h"
#include "common/util.h"

namespace Ultima {
namespace Shared {

bool TIFFLoader::loadTIFFImage(const Common::String &filepath, Graphics::Surface *dest) {
	assert(dest);
	Common::File source;
	if (!source.open(Common::Path(filepath))) {
		warning("Could not open TIFF image '%s'", filepath.c_str());
		return false;
	}
	TIFFDecoder tiff;
	if (!tiff.loadStream(source)) {
		warning("Error while reading TIFF image '%s'", filepath.c_str());
		return false;
	}
	const Graphics::Surface *sourceSurface = tiff.getSurface();
	dest->copyFrom(*sourceSurface);
	return true;
}

bool TIFFLoader::loadTiles(const char *fileName, byte *dest, int pixels) {
	const int kHeaderSize = 512;

	Common::File f;
	if (!f.open(fileName) || !f.seek(kHeaderSize) ||
			f.size() - kHeaderSize < pixels / 2) {
		warning("Could not read the FM Towns tiles '%s'", fileName);
		return false;
	}

	for (int i = 0; i < pixels; i += 2) {
		const byte pair = f.readByte();
		dest[i] = pair & 15;
		dest[i + 1] = pair >> 4;
	}
	return !f.err();
}

} // End of namespace Shared
} // End of namespace Ultima 
