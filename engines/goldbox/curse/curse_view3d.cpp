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

#include "goldbox/curse/curse_view3d.h"
#include "goldbox/data/daxblock.h"
#include "goldbox/data/daxfilemanager.h"
#include "goldbox/ecl/ecl_memory.h"
#include "goldbox/engine.h"
#include "goldbox/gfx/backend/gfx_backend.h"
#include "goldbox/gfx/viewport_background.h"

namespace Goldbox {
namespace Curse {

namespace {

// GDConsts.skyColors: the sky and ceiling indexes to EGA colors.
const uint8 kSkyColors[16] = {
	0, 15, 4, 11, 13, 2, 9, 14, 0, 15, 4, 11, 13, 2, 9, 14
};

const uint8 kLightCyan = 11;
const uint8 kMidBandColor = 0;
const uint8 kFloorColor = 8;
const uint8 kTransparentColor = 13;

// SKY.DAX blocks GameInit loads.
const uint8 kNorthSkyBlock = 250;
const uint8 kSunBlock = 251;
const uint8 kHorizonBlock = 252;

// DrawBackdrop works in view buffer cells, shown one cell right and one row
// down; the viewport starts at buffer cell 2, 2.
const int kViewCell = 2;

Goldbox::Gfx::Pic *loadSkyPicture(uint8 block) {
	Common::SharedPtr<Data::DaxBlockPic> pic =
		g_engine->getDaxManager().loadAs<Data::DaxBlockPic>(
			Data::DaxFamily::kSky, block);
	return pic ? Goldbox::Gfx::Pic::read(pic.get()) : nullptr;
}

// BlitTileClipped with a mask: clipped to the viewport, color 13 left out.
void drawClipped(Surface &s, const Goldbox::Gfx::Pic *pic, int cellX, int cellY,
		const Common::Rect &view) {
	if (!pic)
		return;
	const int x0 = view.left + (cellX - kViewCell) * FONT_W;
	const int y0 = view.top + (cellY - kViewCell) * FONT_H;
	for (int py = 0; py < pic->h; ++py) {
		const int y = y0 + py;
		if (y < view.top || y >= view.bottom)
			continue;
		const byte *src = (const byte *)pic->getBasePtr(0, py);
		byte *dst = (byte *)s.getBasePtr(0, y);
		for (int px = 0; px < pic->w; ++px) {
			const int x = x0 + px;
			if (x >= view.left && x < view.right && src[px] != kTransparentColor)
				dst[x] = src[px];
		}
	}
}

} // namespace

Backdrop::~Backdrop() {
	freePictures();
}

void Backdrop::freePictures() {
	delete _northSky;
	delete _sun;
	delete _horizon;
	_northSky = _sun = _horizon = nullptr;
}

void Backdrop::loadPictures() {
	if (_loaded)
		return;
	_northSky = loadSkyPicture(kNorthSkyBlock);
	_sun = loadSkyPicture(kSunBlock);
	_horizon = loadSkyPicture(kHorizonBlock);
	_loaded = true;
}

void Backdrop::draw(Surface &s, const ECL::AddressSpace &mem,
		const ECL::EclLayoutAccess &layout, uint8 dir) {
	loadPictures();

	// MapView.DisplayMapView: the ceiling index in a cell with an event of
	// 128 or more, else the sky index.
	const uint8 event = mem.read8(
		layout.vmGlobalField(kVmGlobalFieldMapSquareInfo).vmAddr);
	const bool openSky = event < 0x80;
	const uint8 index = mem.read8(layout.vmField(
		openSky ? kVmFieldSkyColor : kVmFieldCeilingColor).vmAddr);
	const uint8 sky = kSkyColors[index & 0x0F];

	const Common::Rect view = Goldbox::Gfx::ViewportBackground::viewportRect();
	Goldbox::Gfx::GfxBackend &gfx = g_engine->getGfx();
	const int sc = (view.bottom - view.top)
		/ Goldbox::Gfx::ViewportBackground::kViewportSize;
	const int top = view.top;
	gfx.fillPicRect(s, Common::Rect(view.left, top, view.right, top + 44 * sc), sky);
	gfx.fillPicRect(s, Common::Rect(view.left, top + 44 * sc, view.right,
		top + 46 * sc), kMidBandColor);
	gfx.fillPicRect(s, Common::Rect(view.left, top + 46 * sc, view.right,
		view.bottom), kFloorColor);

	if (openSky && sky == kLightCyan) {
		const int hour = mem.read8(layout.vmField(kVmFieldClockHour).vmAddr);
		const int left = kViewCell;
		const int topCell = kViewCell;
		const int right = 12;
		const uint8 facing = (dir & 0x03) * 2;
		if (hour >= 1 && hour <= 5) {
			if (facing == 2)
				drawClipped(s, _sun, right - 3, topCell + 5 - hour, view);
			else if (facing == 4 && hour > 2)
				drawClipped(s, _sun, left + hour - 3, topCell + 5 - hour, view);
		} else if (hour >= 13 && hour <= 18) {
			if (facing == 6)
				drawClipped(s, _sun, left, topCell + hour - 13, view);
			else if (facing == 4 && hour < 16)
				drawClipped(s, _sun, left + hour - 8, topCell + hour - 13, view);
		}
		if (facing == 0)
			drawClipped(s, _northSky, left, topCell, view);
	}
	drawClipped(s, _horizon, kViewCell, 7, view);
}

} // namespace Curse
} // namespace Goldbox
