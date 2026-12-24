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

#ifndef ULTIMA_ULTIMA1_GFX_FMT_TOWNS_SJIS_RASTERIZER_H
#define ULTIMA_ULTIMA1_GFX_FMT_TOWNS_SJIS_RASTERIZER_H

#include "ultima/ultima1/gfx/fmt/ext_font.h"
#include "ultima/ultima1/gfx/fmt/text_box.h"

namespace Graphics {
class FontSJIS;
}

namespace Ultima {
namespace Ultima1 {
namespace Gfx {

/**
 * Text output of the FM Towns backend: Kanji ROM characters and the games'
 * own ExtFont characters. Uses the colors, the font style and the write mode
 * of the screen. Boldface is the only supported font style.
 */
class TownsSjisRasterizer : public SjisTextRasterizer {
public:
	TownsSjisRasterizer();
	~TownsSjisRasterizer() override;

	/** Load the fonts. Text is still readable if one of them is missing. */
	void loadFonts();

	void drawSjisBytes(TownsScreen &screen, int16 x, int16 baselineY,
			const byte *sjis, uint16 byteLength) override;
	void drawGlyph(TownsScreen &screen, int16 x, int16 baselineY,
			const byte *glyph) override;

private:
	void drawBackground(TownsScreen &screen, int x, int top, int width);
	void drawFontChar(TownsScreen &screen, int x, int top, uint16 code);
	void drawBitmap(TownsScreen &screen, int x, int top, const byte *glyph);

	Graphics::FontSJIS *_sjisFont;
	ExtFont _extFont;
};

} // namespace Gfx
} // namespace Ultima1
} // namespace Ultima

#endif
