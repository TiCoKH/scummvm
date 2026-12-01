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

#include "goldbox/gfx/backend/amiga_gfx_file.h"
#include "common/array.h"
#include "common/file.h"
#include "common/textconsole.h"

namespace Goldbox {
namespace Gfx {

static const uint32 kAmigaGfxMagic = MKTAG('G', 'B', 'G', 'X');
static const uint16 kAmigaGfxVersion = 1;

bool loadAmigaGfxImages(const Common::Path &fileName, uint16 firstId,
		uint16 count, Graphics::ManagedSurface *images) {
	Common::File f;
	if (!f.open(fileName))
		return false;

	const uint32 magic = f.readUint32BE();
	const uint16 version = f.readUint16LE();
	if (magic != kAmigaGfxMagic || version != kAmigaGfxVersion) {
		warning("%s is not a supported graphics file", fileName.toString().c_str());
		return false;
	}

	const uint16 total = f.readUint16LE();
	Common::Array<bool> found(count, false);
	for (uint16 i = 0; i < total; ++i) {
		const uint16 id = f.readUint16LE();
		const uint16 width = f.readUint16LE();
		const uint16 height = f.readUint16LE();
		if (f.eos() || width == 0 || height == 0) {
			warning("%s is truncated", fileName.toString().c_str());
			return false;
		}
		if (id < firstId || id >= firstId + count) {
			f.skip((uint32)width * height);
			continue;
		}

		Graphics::ManagedSurface &image = images[id - firstId];
		image.create(width, height);
		for (uint16 y = 0; y < height; ++y)
			f.read(image.getBasePtr(0, y), width);
		found[id - firstId] = true;
	}

	if (f.err() || f.eos()) {
		warning("%s is truncated", fileName.toString().c_str());
		return false;
	}
	for (uint16 i = 0; i < count; ++i) {
		if (!found[i])
			return false;
	}
	return true;
}

} // namespace Gfx
} // namespace Goldbox
