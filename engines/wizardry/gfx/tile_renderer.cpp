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

#include "wizardry/gfx/tile_renderer.h"
#include "wizardry/resources/release_reader.h"

namespace Wizardry {

// The CGA palettes at high intensity. Colour 0 is the background, black.
static const byte kCgaPalette0Rgb[4 * 3] = {
	0x00, 0x00, 0x00,  0x55, 0xff, 0x55,  0xff, 0x55, 0x55,  0xff, 0xff, 0x55
};

// The colour-burst bit off gives cyan, red and white on an RGB monitor
static const byte kCgaPalette3Rgb[4 * 3] = {
	0x00, 0x00, 0x00,  0x55, 0xff, 0xff,  0xff, 0x55, 0x55,  0xff, 0xff, 0xff
};

static const byte kCgaPaletteRgb[4 * 3] = {
	0x00, 0x00, 0x00,  0x55, 0xff, 0xff,  0xff, 0x55, 0xff,  0xff, 0xff, 0xff
};

static const byte kMonoPaletteRgb[2 * 3] = {
	0x00, 0x00, 0x00,  0xff, 0xff, 0xff
};

// Blue + 2 * red + 4 * green; the PC-98 driver swaps colours 1 and 7
static const byte kPlanarPaletteRgb[8 * 3] = {
	0x00, 0x00, 0x00,  0xff, 0xff, 0xff,  0xff, 0x00, 0x00,  0xff, 0x00, 0xff,
	0x00, 0xff, 0x00,  0x00, 0xff, 0xff,  0xff, 0xff, 0x00,  0x00, 0x00, 0xff
};

bool TileRenderer::open(const GfxSet &gfx, const ReleaseReader &reader) {
	if (!reader.openCharSet(gfx, _charset))
		return false;

	_tileW = gfx.tileW;
	_tileH = gfx.tileH;
	_layout = gfx.layout;
	_rowScale = (gfx.screenW == 640 && gfx.screenH == 200) ? 2 : 1;
	return true;
}

void TileRenderer::setCgaPalette(int which) {
	switch (which) {
	case kCgaPalette0:
		_cgaPalette = kCgaPalette0Rgb;
		break;
	case kCgaPalette1:
		_cgaPalette = kCgaPaletteRgb;
		break;
	default:
		// The original's own choice
		_cgaPalette = kCgaPalette3Rgb;
		break;
	}
}

byte TileRenderer::inkColour() const {
	return (_layout == kPixelsCGA2bpp) ? 3 : 1;
}

const byte *TileRenderer::palette() const {
	switch (_layout) {
	case kPixelsCGA2bpp:
		return _cgaPalette ? _cgaPalette : kCgaPalette3Rgb;
	case kPixelsPlanarBRG:
		return kPlanarPaletteRgb;
	default:
		return kMonoPaletteRgb;
	}
}

uint TileRenderer::paletteSize() const {
	switch (_layout) {
	case kPixelsCGA2bpp:
		return 4;
	case kPixelsPlanarBRG:
		return 8;
	default:
		return 2;
	}
}

void TileRenderer::drawHalf(uint16 code, bool right, byte *dst) const {
	const uint half = _tileW / 2;
	if (!code || !_wideFont)
		return;

	if (code < 0x80) {
		_wideFont->drawNarrow(code, dst + (right ? half : 0), _tileW, half, _tileH);
		return;
	}

	// The half of a two-byte character that falls here
	byte glyph[32 * 32];
	if (!_wideFont->drawChar(code, glyph, _tileW, _tileW, _tileH))
		return;
	const uint from = right ? 0 : half, to = right ? half : 0;
	for (uint y = 0; y < _tileH; ++y)
		memcpy(dst + y * _tileW + to, glyph + y * _tileW + from, half);
}

void TileRenderer::drawTile(const TileScreen &screen, int col, int row, byte *dst, uint pitch) const {
	const TileScreen::Tile &tile = screen.tile(col, row);
	const byte *src = nullptr;
	uint srcPitch = _tileW;
	byte fill = 0;
	byte wide[32 * 32];

	switch (tile.type) {
	case TileScreen::kGlyph:
		src = _charset.glyph(tile.value);
		break;

	case TileScreen::kWide:
		// From the kanji font, in the colour of text; '?' without one
		if (_wideFont && _tileW * _tileH <= sizeof(wide) && _wideFont->drawChar(tile.value, wide, _tileW, _tileW, _tileH))
			src = wide;
		else
			src = _charset.glyph('?');
		break;

	case TileScreen::kHalves:
		if (_tileW * _tileH <= sizeof(wide)) {
			memset(wide, 0, sizeof(wide));
			drawHalf(tile.value, false, wide);
			drawHalf(tile.value2, true, wide);
			src = wide;
		}
		break;

	case TileScreen::kSolid:
		// All bits set: the last colour of the CGA, the text colour elsewhere
		fill = inkColour();
		break;

	case TileScreen::kImage: {
		const TileImage &image = screen.image(tile.slot);
		if (image.tileW == _tileW && image.tileH == _tileH && tile.value < (uint)image.cols * image.rows) {
			src = image.getBasePtr((tile.value % image.cols) * _tileW, (tile.value / image.cols) * _tileH);
			srcPitch = image.width();
		}
		break;
	}

	default:
		break;
	}

	dst += row * tileHeight() * pitch + col * _tileW;

	for (uint y = 0; y < _tileH; ++y) {
		for (uint repeat = 0; repeat < _rowScale; ++repeat, dst += pitch) {
			if (src)
				memcpy(dst, src + y * srcPitch, _tileW);
			else
				memset(dst, fill, _tileW);
		}
	}
}

bool TileRenderer::render(TileScreen &screen, byte *dst, uint pitch, Common::Rect &area) const {
	int left = TileScreen::kCols, top = TileScreen::kRows, right = -1, bottom = -1;

	for (int row = 0; row < TileScreen::kRows; ++row) {
		for (int col = 0; col < TileScreen::kCols; ++col) {
			if (!screen.isDirty(col, row))
				continue;

			drawTile(screen, col, row, dst, pitch);
			left = MIN(left, col);
			top = MIN(top, row);
			right = MAX(right, col);
			bottom = MAX(bottom, row);
		}
	}

	screen.clearDirty();
	if (right < 0)
		return false;

	area = Common::Rect(left * tileWidth(), top * tileHeight(),
		(right + 1) * tileWidth(), (bottom + 1) * tileHeight());
	return true;
}

} // End of namespace Wizardry
