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

#include "goldbox/gfx/backend/gfx_backend.h"
#include "goldbox/engine.h"
#include "goldbox/gfx/backend/amiga_gfx_backend.h"
#include "goldbox/gfx/backend/dos_gfx_backend.h"
#include "goldbox/gfx/backend/pc98_gfx_backend.h"
#include "common/system.h"
#include "graphics/paletteman.h"

namespace Goldbox {
namespace Gfx {

GfxBackend *GfxBackend::create(Common::Platform platform) {
	switch (platform) {
	case Common::kPlatformAmiga:
		return new AmigaGfxBackend();
	case Common::kPlatformPC98:
		return new Pc98GfxBackend();
	default:
		return new DosGfxBackend();
	}
}

void GfxBackend::loadPictureColors() const {
	if (_pictureColors.count()) {
		g_system->getPaletteManager()->setPalette(_pictureColors.rgb(),
			Data::PictureColors::kFirst, _pictureColors.count());
	}
}

void GfxBackend::showColors(const Data::VgaColorsPtr &colors) {
	if (!colors || colors == _shownColors)
		return;
	g_system->getPaletteManager()->setPalette(colors->rgb.data(),
		colors->first, colors->count());
	_shownColors = colors;
}

bool GfxBackend::pointerColors(const uint16 rgb[3], uint8 indices[3]) const {
	static const int kColors = 16;
	byte palette[kColors * 3];
	g_system->getPaletteManager()->grabPalette(palette, 0, kColors);
	for (int c = 0; c < 3; ++c) {
		const int r = ((rgb[c] >> 8) & 0xF) * 17;
		const int g = ((rgb[c] >> 4) & 0xF) * 17;
		const int b = (rgb[c] & 0xF) * 17;
		int best = 1;
		int bestDist = -1;
		for (int i = 1; i < kColors; ++i) {
			const int dr = palette[i * 3] - r;
			const int dg = palette[i * 3 + 1] - g;
			const int db = palette[i * 3 + 2] - b;
			const int dist = dr * dr + dg * dg + db * db;
			if (bestDist < 0 || dist < bestDist) {
				best = i;
				bestDist = dist;
			}
		}
		indices[c] = (uint8)best;
	}
	return true;
}

uint8 combatBackgroundColor() {
	return g_engine->getGfx().artColors().combatBackground;
}

} // namespace Gfx
} // namespace Goldbox
