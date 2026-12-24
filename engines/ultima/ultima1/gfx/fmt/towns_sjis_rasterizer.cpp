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

#include "ultima/ultima1/gfx/fmt/towns_sjis_rasterizer.h"

#include "common/endian.h"
#include "common/textconsole.h"
#ifdef USE_SJIS
#include "graphics/sjis.h"
#endif
#include "ultima/ultima1/gfx/font.h"
#include "ultima/ultima1/gfx/fmt/towns_screen.h"

namespace Ultima {
namespace Ultima1 {
namespace Gfx {

static const int kCharHeight = 16;

TownsSjisRasterizer::TownsSjisRasterizer() : _sjisFont(nullptr) {
}

TownsSjisRasterizer::~TownsSjisRasterizer() {
#ifdef USE_SJIS
	delete _sjisFont;
#endif
}

void TownsSjisRasterizer::loadFonts() {
#ifdef USE_SJIS
	delete _sjisFont;
	_sjisFont = Graphics::FontSJIS::createFont(Common::kPlatformFMTowns);
	if (!_sjisFont)
		warning("FM Towns SJIS font not available (FMT_FNT.ROM or SJIS.FNT missing)");
#endif
	if (!_extFont.load("UTFONT.FNT"))
		warning("FM Towns ExtFont not available (UTFONT.FNT missing or invalid)");
}

void TownsSjisRasterizer::drawSjisBytes(TownsScreen &screen, int16 x,
		int16 baselineY, const byte *sjis, uint16 byteLength) {
	const int top = baselineY - kCharHeight + 1;
	drawBackground(screen, x, top, byteLength * 8);

	int cx = x;
	for (uint i = 0; i < byteLength;) {
		if (!TextBox::isLeadByte(sjis[i])) {
			drawFontChar(screen, cx, top, sjis[i]);
			++i;
			cx += 8;
			continue;
		}
		if (i + 1 >= byteLength)
			break;

		const uint16 code = READ_BE_UINT16(sjis + i);
		if (const byte *glyph = _extFont.getGlyph(code)) {
			drawBitmap(screen, cx, top, glyph);
		} else if (ExtFont::isExtChar(code)) {
			// Without the game's font, show the letter in the ROM font
			const char ch = ExtFont::toAscii(code);
			if (ch)
				drawFontChar(screen, cx + 4, top, (byte)ch);
		} else {
			drawFontChar(screen, cx, top, code);
		}
		i += 2;
		cx += 16;
	}
}

void TownsSjisRasterizer::drawGlyph(TownsScreen &screen, int16 x,
		int16 baselineY, const byte *glyph) {
	const int top = baselineY - kCharHeight + 1;
	drawBackground(screen, x, top, ExtFont::kGlyphWidth);
	drawBitmap(screen, x, top, glyph);
}

void TownsSjisRasterizer::drawBackground(TownsScreen &screen, int x, int top,
		int width) {
	if (screen.getWriteMode() != TownsScreen::kWriteOpaque)
		return;

	screen.getWriteSurface().fillRect(
		Common::Rect(x, top, x + width, top + kCharHeight),
		screen.getBackgroundColor());
}

void TownsSjisRasterizer::drawFontChar(TownsScreen &screen, int x, int top,
		uint16 code) {
	Graphics::Surface &surf = *screen.getWriteSurface().surfacePtr();
	const int width = code > 0xff ? 16 : 8;
	if (x < 0 || top < 0 || x + width > surf.w || top + kCharHeight > surf.h)
		return;

	const uint16 color = screen.getForegroundColor();
#ifdef USE_SJIS
	if (_sjisFont) {
		const bool bold = (screen.getFontStyle() & TownsScreen::kFontBold) != 0;
		if (bold)
			_sjisFont->toggleFatPrint(true);
		// FontSJIS expects the lead byte in the low byte
		_sjisFont->drawChar(surf, code > 0xff ? SWAP_BYTES_16(code) : code,
			x, top, color, 0);
		if (bold)
			_sjisFont->toggleFatPrint(false);
		return;
	}
#endif
	// Without a Kanji font, only ASCII can be shown
	if (code < 0x80) {
		Font font;
		font.drawChar(&surf, code, x, top + 8, color);
	}
}

void TownsSjisRasterizer::drawBitmap(TownsScreen &screen, int x, int top,
		const byte *glyph) {
	Graphics::Surface &surf = *screen.getWriteSurface().surfacePtr();
	const uint16 color = screen.getForegroundColor();
	const bool bold = (screen.getFontStyle() & TownsScreen::kFontBold) != 0;

	for (int row = 0; row < ExtFont::kGlyphHeight; ++row) {
		const int y = top + row;
		if (y < 0 || y >= surf.h)
			continue;

		uint16 bits = READ_BE_UINT16(glyph + row * 2);
		if (bold)
			bits |= bits >> 1;
		for (int col = 0; col < ExtFont::kGlyphWidth; ++col) {
			if ((bits & (0x8000 >> col)) && x + col >= 0 && x + col < surf.w)
				surf.setPixel(x + col, y, color);
		}
	}
}

} // namespace Gfx
} // namespace Ultima1
} // namespace Ultima
