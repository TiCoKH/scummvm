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

#include "goldbox/gfx/backend/amiga_borders.h"
#include "goldbox/gfx/backend/amiga_gfx_file.h"

namespace Goldbox {
namespace Gfx {

bool AmigaBorders::load(const Common::Path &fileName) {
	_loaded = loadAmigaGfxImages(fileName, 0, kImageCount, _images);
	return _loaded;
}

void AmigaBorders::drawFrame(Graphics::ManagedSurface &dst, int startX,
		int startY, int endX, int endY) const {
	if (!_loaded)
		return;

	const int x0 = startX - 1;
	const int y0 = startY - 1;
	const int x1 = endX + 1;
	const int y1 = endY + 1;
	const int innerW = (x1 - x0 - 1) * 8;
	const int innerH = (y1 - y0 - 1) * 8;

	blit(dst, kTop, (x0 + 1) * 8, y0 * 8, innerW, 8);
	blit(dst, kBottom, (x0 + 1) * 8, y1 * 8, innerW, 8);
	blit(dst, kLeftEdge, x0 * 8, (y0 + 1) * 8, 8, innerH);
	blit(dst, kRightEdge, x1 * 8, (y0 + 1) * 8, 8, innerH);
	blit(dst, kCorner, x0 * 8, y0 * 8, 8, 8);
	blit(dst, kCorner, x1 * 8, y0 * 8, 8, 8);
	blit(dst, kCorner, x0 * 8, y1 * 8, 8, 8);
	blit(dst, kCorner, x1 * 8, y1 * 8, 8, 8);
}

void AmigaBorders::blit(Graphics::ManagedSurface &dst, ImageId id, int x,
		int y, int w, int h) const {
	const Graphics::ManagedSurface &src = _images[id];
	Common::Rect srcRect(0, 0, MIN<int>(w, src.w), MIN<int>(h, src.h));
	if (srcRect.isEmpty())
		return;
	dst.blitFrom(src, srcRect, Common::Point(x, y));
}

} // namespace Gfx
} // namespace Goldbox
