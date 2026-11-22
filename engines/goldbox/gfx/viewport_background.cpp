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

#include "goldbox/gfx/viewport_background.h"
#include "goldbox/gfx/surface.h"

#include "common/rect.h"
#include "goldbox/engine.h"
#include "goldbox/gfx/backend/gfx_backend.h"

namespace Goldbox {
namespace Gfx {

ViewportBackground::ViewportBackground()
		: _colorSky(0), _colorSkyline(0), _colorHorizon(0), _colorFloor(0) {
	ensureSurface();
}

void ViewportBackground::ensureSurface() {
	if (_surface.w == TEXT_W * FONT_W && _surface.h == TEXT_H * FONT_H)
		return;
	_surface.create(TEXT_W * FONT_W, TEXT_H * FONT_H,
		Graphics::PixelFormat::createFormatCLUT8());
	_surface.fillRect(Common::Rect(0, 0, _surface.w, _surface.h), 0);
}

Common::Rect ViewportBackground::viewportRect() {
	const int scale = Shared::Gfx::cellScale();
	return Common::Rect(kViewportX * scale, kViewportY * scale,
		(kViewportX + kViewportSize) * scale, (kViewportY + kViewportSize) * scale);
}

void ViewportBackground::set3DViewportColors(uint8 sky, uint8 skyline,
		uint8 horizon, uint8 floor) {
	if (_colorSky == sky && _colorSkyline == skyline &&
			_colorHorizon == horizon && _colorFloor == floor)
		return;

	_colorSky = sky;
	_colorSkyline = skyline;
	_colorHorizon = horizon;
	_colorFloor = floor;
	rebuild();
}

void ViewportBackground::rebuild() {
	ensureSurface();
	const Common::Rect vp = viewportRect();
	const int x0 = vp.left;
	const int x1 = vp.right;
	const int y0 = vp.top;
	const int s = Shared::Gfx::cellScale();
	const GfxBackend &gfx = g_engine->getGfx();

	// Sky: 43 rows
	gfx.fillPicRect(_surface, Common::Rect(x0, y0, x1, y0 + 43 * s), _colorSky);
	// Skyline: 1 row
	gfx.fillPicRect(_surface, Common::Rect(x0, y0 + 43 * s, x1, y0 + 44 * s), _colorSkyline);
	// Horizon: 2 rows
	gfx.fillPicRect(_surface, Common::Rect(x0, y0 + 44 * s, x1, y0 + 46 * s), _colorHorizon);
	// Floor: 42 rows
	gfx.fillPicRect(_surface, Common::Rect(x0, y0 + 46 * s, x1, y0 + 88 * s), _colorFloor);
}

} // namespace Gfx
} // namespace Goldbox
