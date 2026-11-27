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

#include "goldbox/poolrad/overland_map.h"
#include "goldbox/classic/classic_engine.h"
#include "goldbox/data/daxblock.h"
#include "goldbox/ecl/ecl_memory.h"
#include "goldbox/gfx/backend/gfx_backend.h"
#include "goldbox/poolrad/wilderness_map.h"

namespace Goldbox {
namespace Poolrad {

using namespace Classic;
using Classic::g_engine;

namespace {

// The area words the special squares' conditions read.
class VmAreaReader : public WildernessMap::AreaReader {
public:
	uint8 read8(uint16 vmAddr) override {
		const ECL::AddressSpace *mem = g_engine->getEclMemory();
		return mem ? mem->read8(vmAddr) : 0;
	}
};

const int kFramesPerBlock = 128;

// The DOS geometry, in pixels of an 8-pixel character cell; the PC-98 draws
// everything at twice the size (16-pixel cells, 48x48 icons).
int cellScale() {
	return g_engine->getGfx().cellSize() / WildernessMap::kCharCell;
}

// Atlas column of each map type's window (MAP_DrawAreaMapBlock).
const int kMapTypeOffsets[8] = { 0, 0, 0, 13, 26, 0, 0, 0 };

} // namespace

void OverlandMap::draw(Surface &s, uint8 mapType, const TilePos &pos,
		const WildernessAtlas &atlas) {
	const int offset = (mapType < ARRAYSIZE(kMapTypeOffsets))
		? kMapTypeOffsets[mapType] : 0;
	const int partyX = static_cast<int>(pos.col) + offset;
	const int partyY = static_cast<int>(pos.row);

	// The window centres the party; WildernessMap clamps it at the borders
	// without pinning the marker.
	drawIcons(s, partyX - 2, partyY - 2, atlas);
	drawMarker(s, partyX - 2, partyY - 2, partyX, partyY);
}

void OverlandMap::drawIcons(Surface &s, int originX, int originY,
		const WildernessAtlas &atlas) {
	// MAP_DrawAreaMapBlock: a 5x5 window of 24x24 overworld icons inside the
	// view box, special squares shown as the area words say.
	loadIcons();

	WildernessMap::AtlasGridReader grid(atlas);
	VmAreaReader area;
	const WildernessMap::Window window =
		WildernessMap::buildWindow(originX, originY, grid, area);
	const int scale = cellScale();
	const int origin = WildernessMap::kCharCell * scale;
	const int step = WildernessMap::kCellPixels * scale;

	for (int row = 0; row < WildernessMap::kWindowCells; ++row) {
		for (int col = 0; col < WildernessMap::kWindowCells; ++col) {
			const WildernessMap::WindowCell &cell = window.at(row, col);
			const int px = origin + col * step;
			const int py = origin + row * step;

			// The icons are opaque: black first, then the frame.
			s.fillRect(Common::Rect(px, py, px + step, py + step), 0);
			if (cell.tileSlot >= 0 &&
					cell.tileSlot < static_cast<int>(_icons.size()) &&
					_icons[cell.tileSlot])
				_icons[cell.tileSlot]->draw(&s, px, py);
		}
	}
}

void OverlandMap::drawMarker(Surface &s, int originX, int originY,
		int partyX, int partyY) {
	const WildernessMap::MarkerCell marker = WildernessMap::markerCell(
		originX, originY, partyX, partyY);

	// The pulse goes on while the marker is outside the window.
	const uint32 color = (_markerFrame < 3) ? 15 : 14;
	_markerFrame = static_cast<uint8>((_markerFrame + 1) % 6);
	if (!marker.visible)
		return;

	const int scale = cellScale();
	const int step = WildernessMap::kCellPixels * scale;
	const int edge = 2 * scale;
	const int px = (WildernessMap::kCharCell + marker.col * WildernessMap::kCellPixels) * scale;
	const int py = (WildernessMap::kCharCell + marker.row * WildernessMap::kCellPixels) * scale;
	s.fillRect(Common::Rect(px, py, px + step, py + edge), color);
	s.fillRect(Common::Rect(px, py + step - edge, px + step, py + step), color);
	s.fillRect(Common::Rect(px, py, px + edge, py + step), color);
	s.fillRect(Common::Rect(px + step - edge, py, px + step, py + step), color);
}

void OverlandMap::loadIcons() {
	if (!_icons.empty())
		return;
	_icons.resize(2 * kFramesPerBlock);
	for (int block = 1; block <= 2; ++block) {
		::Goldbox::Data::DaxBlockPtr picRef = g_engine->loadDax(
			::Goldbox::Data::DaxFamily::kSqrpaci, static_cast<uint8>(block));
		::Goldbox::Data::DaxBlockPic *pic =
			dynamic_cast<::Goldbox::Data::DaxBlockPic *>(picRef.get());
		for (int frame = 0; pic && frame < kFramesPerBlock; ++frame) {
			::Goldbox::Gfx::Pic *icon = ::Goldbox::Gfx::Pic::readFrame(pic, frame);
			if (!icon)
				break;
			_icons[(block - 1) * kFramesPerBlock + frame] =
				Common::SharedPtr<::Goldbox::Gfx::Pic>(icon);
		}
	}
}

} // namespace Poolrad
} // namespace Goldbox
