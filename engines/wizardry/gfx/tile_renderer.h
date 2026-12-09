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

#ifndef WIZARDRY_GFX_TILE_RENDERER_H
#define WIZARDRY_GFX_TILE_RENDERER_H

#include "common/rect.h"
#include "wizardry/gfx/tile_screen.h"
#include "wizardry/gfx/wide_font.h"
#include "wizardry/profile.h"
#include "wizardry/resources/charset.h"

namespace Wizardry {

class ReleaseReader;

/**
 * Turns the tile screen into pixels, and alone knows the display of a release.
 * The 640x200 screens are drawn with every row doubled
 */
class TileRenderer {
private:
	CharSet _charset;
	uint8 _tileW = 0, _tileH = 0;
	uint8 _rowScale = 1;
	uint8 _layout = kPixelsNone;
	const byte *_cgaPalette = nullptr;
	const WideFont *_wideFont = nullptr;

	/** One half of a kHalves tile into a tile of pixels */
	void drawHalf(uint16 code, bool right, byte *dst) const;
	void drawTile(const TileScreen &screen, int col, int row, byte *dst, uint pitch) const;

public:
	bool open(const GfxSet &gfx, const ReleaseReader &reader);

	/** Size of a tile in the output */
	uint tileWidth() const { return _tileW; }
	uint tileHeight() const { return _tileH * _rowScale; }

	/** Size of the output: 320x200 or 640x400 */
	uint width() const { return TileScreen::kCols * tileWidth(); }
	uint height() const { return TileScreen::kRows * tileHeight(); }

	/** Size of a tile in the files; images shown must have tiles of this size */
	uint8 dataTileWidth() const { return _tileW; }
	uint8 dataTileHeight() const { return _tileH; }

	const CharSet &charset() const { return _charset; }

	/** The colour of text: the last colour of the CGA, colour 1 elsewhere */
	byte inkColour() const;

	/** nullptr shows '?'; the caller keeps the font */
	void setWideFont(const WideFont *font) { _wideFont = font; }

	/** @p which is a CgaPalette */
	void setCgaPalette(int which);

	const byte *palette() const;
	uint paletteSize() const;

	/** False if nothing had changed; @p area receives the part drawn to */
	bool render(TileScreen &screen, byte *dst, uint pitch, Common::Rect &area) const;
};

} // End of namespace Wizardry

#endif
