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

#include "goldbox/gfx/walldef_surface_builder.h"
#include "goldbox/gfx/surface.h"

#include "common/bitarray.h"
#include "goldbox/engine.h"
#include "goldbox/gfx/backend/gfx_backend.h"
#include "goldbox/gfx/dax_tile.h"
#include "goldbox/gfx/pic.h"

namespace Goldbox {
namespace Gfx {

namespace {

static const uint16 kTileCacheFirstIds[Tile8x8Cache::kSlotCount] = {
	1, 0x2E, 0x74, 0xBA, 0x100
};

static const uint16 kTileCacheLastIds[Tile8x8Cache::kSlotCount - 1] = {
	0x2D, 0x73, 0xB9, 0xFF
};

const uint16 kPoolLastSymbolId = 0x11E;

void blitSymbol(const Graphics::ManagedSurface &symbol, Pic &dst, int dstX,
		int dstY, Common::BitArray *mask, uint8 transparentColor) {
	for (int py = 0; py < symbol.h; ++py) {
		for (int px = 0; px < symbol.w; ++px) {
			const uint8 pixel = symbol.getPixel(px, py);
			if (pixel == transparentColor)
				continue;

			const int x = dstX + px;
			const int y = dstY + py;
			dst.setPixel(x, y, pixel);
			if (mask)
				mask->unset(y * dst.w + x);
		}
	}
}

Common::SharedPtr<Pic> buildRegionSurface(
		const Data::DaxBlockWalldef::Slice &slice,
		Data::WalldefRegionId regionId,
		const Tile8x8Cache &tileCache, int symbolOffset) {
	const int cols = slice.cols(regionId);
	const int rows = slice.rows(regionId);
	// Wall tiles see through a platform-specific art color.
	const uint8 transparentColor = g_engine->getGfx().artColors().wallTransparent;
	Common::SharedPtr<Pic> region(new Pic(cols * FONT_W, rows * FONT_H));
	region->clear(transparentColor);
	region->setTransparentIndex(transparentColor);

	Common::BitArray *mask = region->ensureTransparencyMask();
	for (uint i = 0; i < mask->size(); ++i)
		mask->set(i);

	for (int row = 0; row < rows; ++row) {
		for (int col = 0; col < cols; ++col) {
			uint8 rawIndex = slice.tileIndex(regionId, row, col);
			if (rawIndex == 0)
				continue;
			if (rawIndex >= WalldefSurfaceBuilder::kSymbolShiftFirst)
				rawIndex = static_cast<uint8>(rawIndex + symbolOffset);

			const Graphics::ManagedSurface *tile =
					tileCache.tileSurface(rawIndex);
			if (!tile)
				continue;

			if (!region->getColors())
				region->setColors(tileCache.tileColors(rawIndex));
			blitSymbol(*tile, *region, col * FONT_W, row * FONT_H, mask,
					transparentColor);
		}
	}

	return region;
}

} // namespace

Tile8x8Cache::Tile8x8Cache() : _lastSymbolId(kPoolLastSymbolId) {
	for (int i = 0; i < kSlotCount; ++i)
		_slots[i] = nullptr;
}

void Tile8x8Cache::setSlot(int slot, const DaxTile *tiles) {
	if (slot < 0 || slot >= kSlotCount)
		return;

	_slots[slot] = tiles;
}

const DaxTile *Tile8x8Cache::getSlot(int slot) const {
	if (slot < 0 || slot >= kSlotCount)
		return nullptr;

	return _slots[slot];
}

int Tile8x8Cache::slotForGlobalTileId(uint16 globalTileId) const {
	for (int slot = 0; slot < kSlotCount; ++slot) {
		if (globalTileId >= kTileCacheFirstIds[slot]
				&& globalTileId <= lastGlobalTileIdForSlot(slot))
			return slot;
	}

	return -1;
}

int Tile8x8Cache::localTileIndex(uint16 globalTileId) const {
	const int slot = slotForGlobalTileId(globalTileId);
	if (slot < 0)
		return -1;

	return globalTileId - kTileCacheFirstIds[slot];
}

const Graphics::ManagedSurface *Tile8x8Cache::tileSurface(
		uint16 globalTileId) const {
	const int slot = slotForGlobalTileId(globalTileId);
	if (slot < 0)
		return nullptr;

	const DaxTile *tiles = _slots[slot];
	if (!tiles)
		return nullptr;

	const int localIndex = localTileIndex(globalTileId);
	if (localIndex < 0)
		return nullptr;

	return tiles->getTileSurface(localIndex);
}

Data::VgaColorsPtr Tile8x8Cache::tileColors(uint16 globalTileId) const {
	const DaxTile *tiles = getSlot(slotForGlobalTileId(globalTileId));
	return tiles ? tiles->getColors() : Data::VgaColorsPtr();
}

uint16 Tile8x8Cache::firstGlobalTileIdForSlot(int slot) {
	if (slot < 0 || slot >= kSlotCount)
		return 0;

	return kTileCacheFirstIds[slot];
}

uint16 Tile8x8Cache::lastGlobalTileIdForSlot(int slot) const {
	if (slot < 0 || slot >= kSlotCount)
		return 0;

	return slot == kSlotCount - 1 ? _lastSymbolId : kTileCacheLastIds[slot];
}

WallSurfaceSet::WallSurfaceSet() {
	_regions.resize(Data::DaxBlockWalldef::VIEW_COUNT);
}

Pic *WallSurfaceSet::region(Data::WalldefRegionId id) {
	return _regions[static_cast<int>(id)].get();
}

const Pic *WallSurfaceSet::region(Data::WalldefRegionId id) const {
	return _regions[static_cast<int>(id)].get();
}

void WallSurfaceSet::setRegion(Data::WalldefRegionId id,
		const Common::SharedPtr<Pic> &pic) {
	_regions[static_cast<int>(id)] = pic;
}

WallSurfaceSet WalldefSurfaceBuilder::buildSlice(
		const Data::DaxBlockWalldef::Slice &slice,
		const Tile8x8Cache &tileCache, int symbolOffset) {
	WallSurfaceSet result;

	for (int i = 0; i < Data::DaxBlockWalldef::VIEW_COUNT; ++i) {
		const Data::WalldefRegionId regionId =
				static_cast<Data::WalldefRegionId>(i);
		result.setRegion(regionId,
				buildRegionSurface(slice, regionId, tileCache, symbolOffset));
	}

	return result;
}

Common::Array<WallSurfaceSet> WalldefSurfaceBuilder::buildChunk(
		const Data::DaxBlockWalldef::Chunk &chunk,
		const Tile8x8Cache &tileCache, int symbolOffset) {
	Common::Array<WallSurfaceSet> result;
	result.reserve(Data::DaxBlockWalldef::SLICE_COUNT);

	for (int i = 0; i < Data::DaxBlockWalldef::SLICE_COUNT; ++i)
		result.push_back(buildSlice(chunk.slice(i), tileCache, symbolOffset));

	return result;
}

WalldefSlotCache::WalldefSlotCache() {
	for (int i = 0; i < kSlotCount; ++i) {
		_walldefBlockId[i] = 0xFF;
		_chunkIdx[i] = -1;
		_walldef[i].reset();
		_symbolOffset[i] = 0;
	}
}

int WalldefSlotCache::symbolOffsetForSlot(int slot) {
	if (slot < 1 || slot > kSlotCount)
		return 0;
	return Tile8x8Cache::firstGlobalTileIdForSlot(slot)
		- Tile8x8Cache::firstGlobalTileIdForSlot(1);
}

void WalldefSlotCache::loadSlot(int slot,
		const Common::SharedPtr<Data::DaxBlockWalldef> &walldef,
		int chunkIdx, int symbolOffset, const Tile8x8Cache &tileCache) {
	assert(slot >= 1 && slot <= kSlotCount);
	assert(walldef != nullptr);
	assert(chunkIdx >= 0 && chunkIdx < walldef->chunkCount());

	const int slotIdx = slot - 1;
	_walldefBlockId[slotIdx] = walldef->blockId;
	_chunkIdx[slotIdx] = chunkIdx;
	_walldef[slotIdx] = walldef;
	_symbolOffset[slotIdx] = symbolOffset;
	rebuildSlot(slot, tileCache);
}

void WalldefSlotCache::rebuildSlot(int slot, const Tile8x8Cache &tileCache) {
	assert(slot >= 1 && slot <= kSlotCount);
	const int slotIdx = slot - 1;
	Data::DaxBlockWalldef *walldef = _walldef[slotIdx].get();
	if (!walldef)
		return;
	walldef->resetChunk(_chunkIdx[slotIdx]);
	_slices[slotIdx] = WalldefSurfaceBuilder::buildChunk(
			walldef->chunk(_chunkIdx[slotIdx]), tileCache,
			_symbolOffset[slotIdx]);
}

void WalldefSlotCache::clearSlot(int slot) {
	assert(slot >= 1 && slot <= kSlotCount);
	const int slotIdx = slot - 1;
	_slices[slotIdx].clear();
	_walldefBlockId[slotIdx] = 0xFF;
	_chunkIdx[slotIdx] = -1;
	_walldef[slotIdx].reset();
	_symbolOffset[slotIdx] = 0;
}

uint8 WalldefSlotCache::walldefBlockIdForSlot(int slot) const {
	if (slot < 1 || slot > kSlotCount)
		return 0xFF;
	return _walldefBlockId[slot - 1];
}

int WalldefSlotCache::chunkIndexForSlot(int slot) const {
	if (slot < 1 || slot > kSlotCount)
		return -1;
	return _chunkIdx[slot - 1];
}

const WallSurfaceSet *WalldefSlotCache::surfaceSetForWallType(
		uint8 wallType) const {
	if (wallType == 0)
		return nullptr;
	const int slotIdx  = (wallType - 1) / 5; // 0-based: 0..2
	const int sliceIdx = (wallType - 1) % 5;
	if (slotIdx >= kSlotCount)
		return nullptr;
	const Common::Array<WallSurfaceSet> &arr = _slices[slotIdx];
	if (sliceIdx >= (int)arr.size())
		return nullptr;
	return &arr[sliceIdx];
}

} // namespace Gfx
} // namespace Goldbox
