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

#ifndef GOLDBOX_GFX_SURFACE_H
#define GOLDBOX_GFX_SURFACE_H

#include "common/rect.h"
#include "graphics/font.h"
#include "graphics/managed_surface.h"
#include "goldbox/core/coords.h"

namespace Goldbox {
namespace Shared {
namespace Gfx {

#define TEXT_W 40
#define TEXT_H 25

/**
 * Pixel size of a text cell: 8, or 16 on the PC-98, whose art is drawn at
 * double resolution. Layout stays in DOS cells and pixels; the drawing
 * primitives scale it. Set from the gfx backend when the engine starts.
 */
extern int g_cellSize;
#define FONT_W (::Goldbox::Shared::Gfx::g_cellSize)
#define FONT_H (::Goldbox::Shared::Gfx::g_cellSize)

/** Scale of positions given in DOS pixels (1, or 2 on the PC-98). */
inline int cellScale() {
	return g_cellSize / 8;
}

// The color masked out of the 8x8 symbol sets (light magenta).
static const uint32 kSymbolTransparentColor = 13;

// Poolrad frame tiles (slot 4, base 0x100; t_offs = 0)
static const uint16 kFrameCornerTile = 0x114;
static const uint16 kFrameSideTile = 0x115; // vertical side
static const uint16 kFrameEdgeTile = 0x116; // horizontal edge

struct Window : public Common::Rect {
	int _xOffset = 0;
	int _yOffset = 0;

	Window() : Common::Rect() {
	}
	Window(int x1, int y1, int x2, int y2, int xOffset = 0, int yOffset = 0) :
		Common::Rect(x1, y1, x2, y2), _xOffset(xOffset), _yOffset(yOffset) {
	}
	Window(const Common::Rect &r, int xOffset = 0, int yOffset = 0) :
		Common::Rect(r), _xOffset(xOffset), _yOffset(yOffset) {
	}
};

struct Position : public Common::Point {
	int _xOffset = 0;
	int _yOffset = 0;

	Position() : Common::Point() {
	}
	Position(int xPos, int yPos) : Common::Point(xPos, yPos) {
	}
	Position(int xPos, int yPos, int xOffset, int yOffset) : Common::Point(xPos, yPos),
		_xOffset(xOffset), _yOffset(yOffset) {
	}
};

/**
 * Implements the surface class views use when they call getSurface
 */
class Surface : public Graphics::ManagedSurface {
private:
	int _textX = 0, _textY = 0, _textColor = 10;
	Graphics::Font *_currentFont;

	unsigned char mapCharToIndex(unsigned char) const;

public:
	Surface();
	Surface(ManagedSurface &surf, const Common::Rect &bounds);

	static void setupPalette();
	void setToText();
	void writeString(const Common::String &str);
	void writeString(const unsigned char *str);
	void writeString(int x, int y, const Common::String &str);
	void writeString(int x, int y, const unsigned char *str);
	void writeString(ScreenPos pos, const Common::String &str) { writeString(pos.col, pos.row, str); }
	void writeStringC(const Common::String &str, int color);
	void writeStringC(const unsigned char *str, int color);
	void writeStringC(int x, int y, int color, const Common::String &str);
	void writeStringC(int x, int y, int color, const unsigned char *str);
	void writeStringC(ScreenPos pos, int color, const Common::String &str) { writeStringC(pos.col, pos.row, color, str); }
	/** Black text on a box of bgColor (inverse video), from the text position. */
	void writeStringInverse(const Common::String &str, int bgColor);
	void writeStringInverse(int x, int y, int bgColor, const Common::String &str);
	/** The selected character's name in the party list, platform style. */
	void writeSelectedName(int x, int y, const Common::String &str);
	void writeCenteredString(const Common::String &str, int y);
	void writeChar(unsigned char c);
	void writeChar(int x, int y, unsigned char c);
	void writeGlyph(unsigned char c);

	/**
	 * Draws an 8x8 tile from the tile cache at the given character cell position.
	 * @param charX Character column (pixel x = charX * 8)
	 * @param charY Character row    (pixel y = charY * 8)
	 * @param globalTileId Global tile ID from cache.
	 * @param bgColor Optional replacement color for tpColorIndex
	 * @param tpColorIndex Optional color index to replace with bgColor
	 */
	void writeTile(int charX, int charY, uint16 globalTileId,
			uint32 bgColor = 0, uint32 tpColorIndex = 0);
	void writeTile(ScreenPos pos, uint16 globalTileId,
			uint32 bgColor = 0, uint32 tpColorIndex = 0) { writeTile(pos.col, pos.row, globalTileId, bgColor, tpColorIndex); }

	/** A Shift-JIS lead byte (0x81-0x9F, 0xE0-0xEF). */
	static bool isSjisLead(uint8 c) {
		return (c >= 0x81 && c <= 0x9F) || (c >= 0xE0 && c <= 0xEF);
	}
	/**
	 * Whether str is drawn as Japanese text: on the PC-98 every string is,
	 * full width from the kanji ROM, as the original draws all its text.
	 */
	static bool isSjisText(const Common::String &str);
	/**
	 * Draw Japanese text from a cell, full width, one character a cell;
	 * returns the cells it took.
	 */
	int writeSjisString(int x, int y, int color, const Common::String &str);
	/** Draw one Shift-JIS character (code: lead byte high) at a cell. */
	void writeSjisChar(int x, int y, int color, uint16 code);
	/**
	 * Draw text half width from a position in half cells (PC-98 English):
	 * ASCII and half-width kana one half cell, a double-byte character two.
	 * Returns the half cells it took.
	 */
	int writeHalfString(int halfX, int y, int color, const Common::String &str);
	/** Draw one character (code: lead byte high for double-byte) at a half cell. */
	void writeHalfChar(int halfX, int y, int color, uint16 code);

	void writeCharC(unsigned char c, int color);
	void writeCharC(int x, int y, int color, unsigned char c);
	void writeGlyphC(int x, int y, int color, unsigned char g_id);
	/** Draw a rune at a cell, see GfxBackend::drawRune(). */
	void writeRune(int x, int y, int color, unsigned char glyph);
	void setTextPos(int x, int y);
	/** Text cursor column, after the last character written. */
	int getTextX() const { return _textX; }
	void setTextColor(int color);

	/**
	 * Clears an area from character position (start_x, start_y) to (end_x, end_y) using the specified color
	 */
	void clearBox(int start_x, int start_y, int end_x, int end_y, uint32 color);

	/**
	 * Draws a frame on the surface around the given area from (start_x, start_y)
	 * to (end_x, end_y) using explicit tile IDs.
	 *
	 * This is the generic helper that game-specific views should prefer when
	 * their border style differs.
	 */
	void drawFrameTiles(int start_x, int start_y, int end_x, int end_y,
			uint16 cornerTileId, uint16 sideTileId, uint16 edgeTileId,
			uint32 bgColor = 0, uint32 tpColorIndex = 0);

	/**
	 * Draws a frame on the surface around the given area from (start_x, start_y)
	 * to (end_x, end_y).
	 *
	 * Default style is Poolrad-compatible; game-specific code should call
	 * drawFrameTiles() with its own tile IDs when needed.
	 *
	 * @param bgColor Optional replacement color for tpColorIndex in frame tiles
	 * @param tpColorIndex Optional tile color index to replace
	 */
	void drawFrame(int start_x, int start_y, int end_x, int end_y,
			uint32 bgColor = 0, uint32 tpColorIndex = 0);

	/**
	 * Clears an area with the given color and draws a frame around it
	 */
	void drawWindow(int start_x, int start_y, int end_x, int end_y, uint32 color);

	/**
	 * Clears an area, draws a frame, and renders a centered title string
	 */
	void drawWindow(int start_x, int start_y, int end_x, int end_y,
			uint32 color, int titleColor, const Common::String &title);
};

} // namespace Gfx
} // namespace Shared

using Shared::Gfx::Window;
using Shared::Gfx::Surface;

} // namespace Goldbox

#endif
