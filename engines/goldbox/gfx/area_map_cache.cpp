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

#include "goldbox/gfx/area_map_cache.h"
#include "goldbox/gfx/surface.h"

#include "common/algorithm.h"
#include "goldbox/gfx/walldef_surface_builder.h"
#include "goldbox/gfx/viewport_background.h"
#include "goldbox/runtime/runtime_geo.h"
#include "goldbox/core/direction.h"

namespace Goldbox {
namespace Gfx {

AreaMapCache::AreaMapCache() : _built(false) {
    ensureSurface();
}

void AreaMapCache::ensureSurface() {
    if (_surface.w == kGridSize * FONT_W && _surface.h == kGridSize * FONT_H)
        return;
    _surface.create(kGridSize * FONT_W, kGridSize * FONT_H,
            Graphics::PixelFormat::createFormatCLUT8());
    _surface.fillRect(Common::Rect(0, 0, _surface.w, _surface.h), 0);
    _built = false;
}

void AreaMapCache::rebuild(const RuntimeGeoBlock &geo,
        const Tile8x8Cache &tileCache) {
    ensureSurface();
    _surface.fillRect(Common::Rect(0, 0, _surface.w, _surface.h), 0);

    for (int y = 0; y < kGridSize; ++y) {
        for (int x = 0; x < kGridSize; ++x) {
            MapPos p(static_cast<int8>(x), static_cast<int8>(y));
            uint8 mask = 0;
            if (geo.getMapNibble(p, DIR_N) != 0) mask |= 1;
            if (geo.getMapNibble(p, DIR_E) != 0) mask |= 2;
            if (geo.getMapNibble(p, DIR_S) != 0) mask |= 4;
            if (geo.getMapNibble(p, DIR_W) != 0) mask |= 8;

            blitTileToCache(x, y, kBaseTileId + mask, tileCache);
        }
    }

    _built = true;
}

void AreaMapCache::rebuildCell(int x, int y, const RuntimeGeoBlock &geo,
        const Tile8x8Cache &tileCache) {
    if (x < 0 || x >= kGridSize || y < 0 || y >= kGridSize)
        return;
    ensureSurface();

    MapPos p(static_cast<int8>(x), static_cast<int8>(y));
    uint8 mask = 0;
    if (geo.getMapNibble(p, DIR_N) != 0) mask |= 1;
    if (geo.getMapNibble(p, DIR_E) != 0) mask |= 2;
    if (geo.getMapNibble(p, DIR_S) != 0) mask |= 4;
    if (geo.getMapNibble(p, DIR_W) != 0) mask |= 8;

    blitTileToCache(x, y, kBaseTileId + mask, tileCache);
}

void AreaMapCache::blitTileToCache(int cellX, int cellY,
        uint16 globalTileId, const Tile8x8Cache &tileCache) {
    const Graphics::ManagedSurface *tile = tileCache.tileSurface(globalTileId);
    if (!tile)
        return;

    const int cell = FONT_W;
    const int dstX = cellX * cell;
    const int dstY = cellY * cell;
    const int w = MIN<int>(cell, tile->w);
    const int h = MIN<int>(cell, tile->h);
    if (dstX + w > _surface.w || dstY + h > _surface.h)
        return;

    for (int py = 0; py < h; ++py) {
        const byte *srcRow = (const byte *)tile->getBasePtr(0, py);
        byte *dstRow = (byte *)_surface.getBasePtr(dstX, dstY + py);
        for (int px = 0; px < w; ++px)
            dstRow[px] = srcRow[px];
    }
}

void AreaMapCache::drawViewport(Graphics::ManagedSurface &dst,
        int playerX, int playerY, uint8 facing,
        const Tile8x8Cache &tileCache) const {
    if (!_built)
        return;

    // Viewport origin: clamp so the 11-cell window stays within 16-cell map.
    int viewOriginX = playerX - 5;
    int viewOriginY = playerY - 5;
    if (viewOriginX < 0) viewOriginX = 0;
    if (viewOriginX > 5) viewOriginX = 5;
    if (viewOriginY < 0) viewOriginY = 0;
    if (viewOriginY > 5) viewOriginY = 5;

    // Blit 88x88 region from cached surface to viewport position.
    const int cell = FONT_W;
    const int viewSize = kViewCells * cell;
    const int srcX = viewOriginX * cell;
    const int srcY = viewOriginY * cell;
    const int vpX = ViewportBackground::viewportRect().left;
    const int vpY = ViewportBackground::viewportRect().top;

    dst.blitFrom(_surface,
            Common::Rect(srcX, srcY, srcX + viewSize, srcY + viewSize),
            Common::Point(vpX, vpY));

    // Draw cursor arrow at party position within viewport.
    const int cursorCol = playerX - viewOriginX;
    const int cursorRow = playerY - viewOriginY;
    const uint16 cursorTileId = kCursorTileBase + facing;
    const Graphics::ManagedSurface *cursorTile =
            tileCache.tileSurface(cursorTileId);
    if (!cursorTile)
        return;

    const int cursorDstX = vpX + cursorCol * cell;
    const int cursorDstY = vpY + cursorRow * cell;

    // Blit cursor with color 13 as transparent (background color of
    // the arrow tiles in the 8x8 tileset).
    for (int py = 0; py < cell; ++py) {
        const byte *srcRow = (const byte *)cursorTile->getBasePtr(0, py);
        byte *dstRow = (byte *)dst.getBasePtr(cursorDstX, cursorDstY + py);
        for (int px = 0; px < cell; ++px) {
            if (srcRow[px] != 13)
                dstRow[px] = srcRow[px];
        }
    }
}

} // namespace Gfx
} // namespace Goldbox
