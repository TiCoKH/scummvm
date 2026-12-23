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

#include "common/system.h"
#include "goldbox/gfx/pic.h"
#include "goldbox/gfx/surface.h"
#include "goldbox/data/daxblock.h"
#include "goldbox/engine.h"
#include "goldbox/gfx/backend/gfx_backend.h"

namespace Goldbox {
namespace Gfx {

Pic::~Pic() {
	if (_transparencyMask) {
		delete _transparencyMask;
		_transparencyMask = nullptr;
	}
}

Pic *Pic::read(Data::DaxBlockPic *daxBlock) {
	return readFrame(daxBlock, 0);
}

Pic *Pic::readFrame(Data::DaxBlockPic *daxBlock, int frameIdx) {
	int width = daxBlock->width;
	int height = daxBlock->height;
	int frameSize = daxBlock->pixelBytes(width * height);
	int offset = frameIdx * frameSize;

	if (offset + frameSize > (int)daxBlock->_data.size())
		return nullptr;

	Pic *pic = new Pic(width, height);
	pic->setColors(daxBlock->_colors);
	pic->setTransparentIndex(0);
	for (int y = 0; y < height; y++) {
		for (int x = 0; x < width; x++)
			pic->setPixel(x, y, daxBlock->pixelAt(offset, y * width + x));
	}
	return pic;
}

Pic *Pic::readTileFrame(Data::DaxBlockPic *daxBlock, int frameIdx,
		int combatBlack) {
	int width = daxBlock->width;
	int height = daxBlock->height;
	int frameSize = daxBlock->pixelBytes(width * height);
	int offset = frameIdx * frameSize;

	if (offset + frameSize > (int)daxBlock->_data.size())
		return nullptr;

	Pic *pic = new Pic(width, height);
	pic->setColors(daxBlock->_colors);
	pic->setTransparentIndex(255); // sentinel: original index-0 pixels
	for (int y = 0; y < height; y++) {
		for (int x = 0; x < width; x++) {
			const uint8 color = daxBlock->pixelAt(offset, y * width + x);
			// Combat palette: art color combatBlack is shown as black.
			pic->setPixel(x, y, color == 0 ? 255 : (color == combatBlack ? 0 : color));
		}
	}
	return pic;
}

Pic *Pic::readSpriteFrame(Data::DaxBlockSprit *spritBlock, int frameIdx) {
	if (!spritBlock)
		return nullptr;

	const Data::DaxBlockSprit::FrameInfo *info = spritBlock->frameInfo(frameIdx);
	if (!info)
		return nullptr;

	const Common::Array<uint8> &raw = spritBlock->rawData();
	if (info->dataOffset + info->dataSize > raw.size())
		return nullptr;

	const int widthPx = info->width;
	const int height = info->height;

	Pic *pic = new Pic(widthPx, height);
	pic->setColors(spritBlock->_colors);
	// Index 0 is transparent; the platform's masked black (DOS 13) is black.
	// 255 is the transparent sentinel so black stays drawable.
	pic->setTransparentIndex(255);
	const int maskedBlack = g_engine->getGfx().artColors().maskedBlack;

	for (int y = 0; y < height; y++) {
		for (int x = 0; x < widthPx; x++) {
			const uint8 color = spritBlock->pixelAt(info->dataOffset, y * widthPx + x);
			pic->setPixel(x, y, color == 0 ? 255 : (color == maskedBlack ? 0 : color));
		}
	}

	return pic;
}

Pic *Pic::readEgaPicFrame(Data::DaxBlockSprit *spritBlock, int frameIdx) {
	if (!spritBlock)
		return nullptr;

	const Data::DaxBlockSprit::FrameInfo *info = spritBlock->frameInfo(frameIdx);
	if (!info)
		return nullptr;

	const Common::Array<uint8> &raw = spritBlock->rawData();
	if (info->dataOffset + info->dataSize > raw.size())
		return nullptr;

	const int widthPx = info->width;
	const int height = info->height;

	Pic *pic = new Pic(widthPx, height);
	pic->setColors(spritBlock->_colors);
	pic->setTransparentIndex(0);

	for (int y = 0; y < height; y++) {
		for (int x = 0; x < widthPx; x++)
			pic->setPixel(x, y, spritBlock->pixelAt(info->dataOffset, y * widthPx + x));
	}

	// XOR decode: frames > 0 are XOR'd against frame 0. Frames of one byte a
	// pixel are complete already.
	if (frameIdx > 0 && !spritBlock->_bytePixels) {
		const Data::DaxBlockSprit::FrameInfo *frame0 = spritBlock->frameInfo(0);
		if (frame0 && frame0->dataOffset + frame0->dataSize <= raw.size()) {
			const uint8 *src0 = raw.data() + frame0->dataOffset;
			for (int y = 0; y < height; y++) {
				for (int x = 0; x < widthPx; x += 2) {
					uint8 base = *src0++;
					uint8 curHi = pic->getPixel(x, y);
					uint8 curLo = pic->getPixel(x + 1, y);
					pic->setPixel(x, y, curHi ^ ((base & 0xF0) >> 4));
					pic->setPixel(x + 1, y, curLo ^ (base & 0x0F));
				}
			}
		}
	}

	return pic;
}

Pic *Pic::readWithRemapping(Data::DaxBlockPic *daxBlock, uint8 sourceColor, uint8 targetColor,
                            int combatBlack) {
	int width = daxBlock->width;
	int height = daxBlock->height;
	Pic *pic = new Pic(width, height);
	pic->setColors(daxBlock->_colors);
	// Use sentinel colorkey 255 for original zeros
	pic->setTransparentIndex(255);

	// Pass 1: Decode pixel data and create transparency mask
	for (int y = 0; y < height; y++) {
		for (int x = 0; x < width; x++) {
			const uint8 color = daxBlock->pixelAt(0, y * width + x);
			pic->setPixel(x, y, color == 0 ? 255 : color);
		}
	}

	// Pass 2: Apply color remapping
	if (sourceColor != targetColor || combatBlack >= 0) {
		for (int y = 0; y < height; y++) {
			for (int x = 0; x < width; x++) {
				uint8 pixel = pic->getPixel(x, y);
				if (pixel == sourceColor)
					pixel = targetColor;
				if (pixel == combatBlack)
					pixel = 0;
				pic->setPixel(x, y, pixel);
			}
		}
	}

	return pic;
}

bool Pic::isPixelTransparent(int x, int y) const {
	if (!_transparencyMask || x < 0 || y < 0 || x >= w || y >= h) {
		return false;
	}
	int maskIndex = y * w + x;
	return _transparencyMask->get(maskIndex);
}

Pic *Pic::clone() const {
	Pic *copy = new Pic(w, h);
	copy->blitFrom(*this);
	copy->setTransparentIndex(_transparentIndex);
	copy->setColors(_colors);

	return copy;
}

Common::BitArray *Pic::ensureTransparencyMask() {
	if (!_transparencyMask) {
		_transparencyMask = new Common::BitArray(w * h);
	}
	return _transparencyMask;
}

void Pic::showColors() const {
	if (_colors)
		g_engine->getGfx().showColors(_colors);
}

void Pic::draw(Graphics::ManagedSurface *dst, int x, int y) const {
	showColors();
	dst->copyRectToSurface(*this, x, y, Common::Rect(0, 0, w, h));
}

void Pic::trDraw(Graphics::ManagedSurface *dst, int x, int y, uint32 tpColorIndex) const {
	showColors();
	const Common::Rect part = visiblePart(*dst, x, y);
	// Manually copy pixels, skipping the transparent color
	for (int py = part.top; py < part.bottom; ++py) {
		const byte *srcRow = (const byte *)getBasePtr(0, py);
		byte *dstRow = (byte *)dst->getBasePtr(x + part.left, y + py);

		for (int px = part.left; px < part.right; ++px) {
			byte pixel = srcRow[px];
			if (pixel != tpColorIndex) {
				dstRow[px - part.left] = pixel;
			}
		}
	}
}

void Pic::drawAtCharPos(Graphics::ManagedSurface *dst, int charX, int charY) const {
	draw(dst, charX * FONT_W, charY * FONT_H);
}

void Pic::trDrawAtCharPos(Graphics::ManagedSurface *dst, int charX, int charY, uint32 tpColorIndex) const {
	trDraw(dst, charX * FONT_W, charY * FONT_H, tpColorIndex);
}

void Pic::drawAtIconPos(Graphics::ManagedSurface *dst, int iconX, int iconY) const {
	// Gold Box tile grid: 3x3 pixels per tile, with +1 pixel offset
	const int px = iconX * 3 + 1;
	const int py = iconY * 3 + 1;
	draw(dst, px, py);
}

void Pic::trDrawAtIconPos(Graphics::ManagedSurface *dst, int iconX, int iconY, uint32 tpColorIndex) const {
	// Gold Box tile grid: 3x3 pixels per tile, with +1 pixel offset
	const int px = iconX * 3 + 1;
	const int py = iconY * 3 + 1;
	trDraw(dst, px, py, tpColorIndex);
}

void Pic::drawWithMask(Graphics::ManagedSurface *dst, int x, int y) const {
	// Draw using transparency mask if available
	if (_transparencyMask) {
		showColors();
		const Common::Rect part = visiblePart(*dst, x, y);
		for (int py = part.top; py < part.bottom; ++py) {
			const byte *srcRow = (const byte *)getBasePtr(0, py);
			byte *dstRow = (byte *)dst->getBasePtr(x + part.left, y + py);

			for (int px = part.left; px < part.right; ++px) {
				// Skip if pixel is marked as transparent in mask
				if (!isPixelTransparent(px, py)) {
					byte pixel = srcRow[px];
					dstRow[px - part.left] = pixel;
				}
			}
		}
	} else {
		// No mask: draw normally
		draw(dst, x, y);
	}
}

Common::Rect Pic::visiblePart(const Graphics::ManagedSurface &dst, int x, int y) const {
	const int left = CLIP<int>(-x, 0, w);
	const int top = CLIP<int>(-y, 0, h);
	return Common::Rect(left, top, CLIP<int>(dst.w - x, left, w),
		CLIP<int>(dst.h - y, top, h));
}

} // namespace Gfx
} // namespace Goldbox
