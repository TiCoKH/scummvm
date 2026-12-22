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
#include "graphics/paletteman.h"
#include "goldbox/gfx/surface.h"
#include "goldbox/gfx/backend/gfx_backend.h"
#include "goldbox/engine.h"

namespace Goldbox {
namespace Shared {
namespace Gfx {

#define BACK_COLOR 0
#define FONT_COLOR 10

int g_cellSize = 8;

Surface::Surface() : Graphics::ManagedSurface() {
	_currentFont = g_engine->_font;
}

Surface::Surface(ManagedSurface &surf, const Common::Rect &bounds) :
	Graphics::ManagedSurface(surf, bounds) {
	_currentFont = g_engine->_font;
}

void Surface::setupPalette() {
	g_engine->getGfx().setupPalette();

	uint32 white = 0xffffffff;
	g_system->getPaletteManager()->setPalette((const byte *)&white, 255, 1);
}

unsigned char Surface::mapCharToIndex(unsigned char chr) const {
	return g_engine->getGfx().mapChar(chr);
}

void Surface::setToText() {
	_currentFont = g_engine->_font;
}

bool Surface::isSjisText(const Common::String &str) {
	const ::Goldbox::Gfx::GfxBackend &gfx = g_engine->getGfx();
	if (gfx.kanjiForAll())
		return true;
	if (!gfx.hasSjisText())
		return false;
	// English translation: only text still in Japanese.
	for (uint i = 0; i < str.size(); ++i) {
		if ((uint8)str[i] >= 0x80)
			return true;
	}
	return false;
}

int Surface::writeSjisString(int x, int y, int color, const Common::String &str) {
	const Common::String text = g_engine->getGfx().toFullWidth(str);
	int cells = 0;
	for (uint i = 0; i < text.size(); ++i) {
		const uint8 c = (uint8)text[i];
		if (isSjisLead(c) && i + 1 < text.size()) {
			writeSjisChar(x + cells, y, color, (uint16)((c << 8) | (uint8)text[i + 1]));
			++i;
		} else if (c != ' ' && _currentFont) {
			// A code with no full-width form: the game font's glyph.
			const uint8 index = mapCharToIndex(c);
			if (index != 0xFF)
				g_engine->getGfx().drawGlyph(*this, *_currentFont, index,
					(x + cells) * FONT_W, y * FONT_H, color);
		}
		++cells;
	}
	return cells;
}

int Surface::writeHalfString(int halfX, int y, int color, const Common::String &str) {
	int half = 0;
	for (uint i = 0; i < str.size(); ++i) {
		const uint8 c = (uint8)str[i];
		if (isSjisLead(c) && i + 1 < str.size()) {
			writeHalfChar(halfX + half, y, color, (uint16)((c << 8) | (uint8)str[i + 1]));
			++i;
			half += 2;
		} else {
			if (c != ' ')
				writeHalfChar(halfX + half, y, color, c);
			++half;
		}
	}
	return half;
}

void Surface::writeHalfChar(int halfX, int y, int color, uint16 code) {
	g_engine->getGfx().drawSjisChar(*this, code, halfX * (FONT_W / 2), y * FONT_H, color);
}

void Surface::writeSjisChar(int x, int y, int color, uint16 code) {
	g_engine->getGfx().drawSjisChar(*this, code, x * FONT_W, y * FONT_H, color);
}

void Surface::writeString(const Common::String &str) {
	// PC-98 English: half width, two characters a cell.
	if (g_engine->getGfx().halfWidthText()) {
		const int half = writeHalfString(_textX * 2, _textY, _textColor, str);
		_textX += (half + 1) / 2;
		return;
	}
	// Japanese text (PC-98): full width, one character a cell.
	if (isSjisText(str)) {
		_textX += writeSjisString(_textX, _textY, _textColor, str);
		return;
	}

	// TODO: Handle multiple lines
	Common::String idString;

    for (size_t i = 0; i < str.size(); ++i) {
        unsigned char mappedIndex = mapCharToIndex(str[i]);
        idString += mappedIndex; // Append the converted character
    }

	g_engine->getGfx().drawText(*this, *_currentFont, idString, _textX * FONT_W,
		_textY * FONT_H, this->w - (_textX * FONT_W), _textColor);
	_textX+=str.size();
}

void Surface::writeString(const unsigned char *str) {
	if (!str)
		return;

	writeString(Common::String((const char *)str));
}

void Surface::writeStringC(const Common::String &str, int color){
	setTextColor(color);
	writeString(str);
}

void Surface::writeString(int x, int y, const Common::String &str) {
	setTextPos(x, y);
	writeString(str);
}

void Surface::writeStringC(int x, int y, int color, const Common::String &str) {
	setTextPos(x, y);
	setTextColor(color);
	writeString(str);
}

void Surface::writeStringC(const unsigned char *str, int color) {
	setTextColor(color);
	Common::String s((const char *)str);
	writeString(s);
}

void Surface::writeString(int x, int y, const unsigned char *str) {
	setTextPos(x, y);
	Common::String s((const char *)str);
	writeString(s);
}

void Surface::writeStringC(int x, int y, int color, const unsigned char *str) {
	setTextPos(x, y);
	setTextColor(color);
	Common::String s((const char *)str);
	writeString(s);
}

void Surface::writeStringInverse(const Common::String &str, int bgColor) {
	if (!str.empty())
		clearBox(_textX, _textY, _textX + (int)str.size() - 1, _textY, bgColor);
	writeStringC(str, 0);
}

void Surface::writeStringInverse(int x, int y, int bgColor, const Common::String &str) {
	setTextPos(x, y);
	writeStringInverse(str, bgColor);
}

void Surface::writeSelectedName(int x, int y, const Common::String &str) {
	// PC-98: the name in white in the same kanji/ANK font as the others.
	const ::Goldbox::Gfx::GfxBackend &gfx = g_engine->getGfx();
	if (gfx.halfWidthText() || isSjisText(str)) {
		writeStringC(x, y, 15, str);
		return;
	}

	Common::String idString;
	for (size_t i = 0; i < str.size(); ++i)
		idString += mapCharToIndex(str[i]);

	g_engine->getGfx().drawSelectedName(*this, *_currentFont, idString,
		x * FONT_W, y * FONT_H, this->w - (x * FONT_W));
	setTextPos(x + (int)str.size(), y);
}

void Surface::writeCenteredString(const Common::String &str, int y) {
	int x = ((this->w / FONT_W) - str.size()) / 2;
	writeString(x, y, str);
}

void Surface::writeChar(unsigned char c) {
	if (g_engine->getGfx().halfWidthText() && c >= 0x20 && c != 0x7F) {
		if (c != ' ')
			writeHalfChar(_textX * 2, _textY, _textColor, c);
		++_textX;
		return;
	}
	if (g_engine->getGfx().kanjiForAll() && c >= 0x20 && c != 0x7F) {
		writeSjisString(_textX, _textY, _textColor, Common::String((char)c));
		++_textX;
		return;
	}
	unsigned char f_id = mapCharToIndex(c);
	setToText();
	g_engine->getGfx().drawGlyph(*this, *_currentFont, f_id, _textX * FONT_W,
		_textY * FONT_H, _textColor);
	++_textX;
}

void Surface::writeGlyph(unsigned char c) {
	setToText();
	g_engine->getGfx().drawGlyph(*this, *_currentFont, c, _textX * FONT_W,
		_textY * FONT_H, _textColor);
	++_textX;
}

void Surface::writeCharC(unsigned char c, int color) {
	setTextColor(color);
	writeChar(c);
}

void Surface::writeChar(int x, int y, unsigned char c) {
	setTextPos(x, y);
	writeChar(c);
}

void Surface::writeCharC(int x, int y, int color, unsigned char c) {
	setTextPos(x, y);
	setTextColor(color);
	writeChar(c);
}

void Surface::writeGlyphC(int x, int y, int color, unsigned char c) {
	setTextPos(x, y);
	setTextColor(color);
	writeGlyph(c);
}

void Surface::setTextPos(int x, int y) {
	_textX = x;
	_textY = y;
}

void Surface::writeRune(int x, int y, int color, unsigned char glyph) {
	g_engine->getGfx().drawRune(*this, *_currentFont, glyph, x * FONT_W,
		y * FONT_H, color);
}

void Surface::setTextColor(int color) {
	_textColor = color;
}

void Surface::clearBox(int start_x, int start_y, int end_x, int end_y, uint32 color) {
	// Convert character positions to pixel positions
	Common::Rect rect(start_x * FONT_W, start_y * FONT_H, (end_x + 1) * FONT_W, (end_y + 1) * FONT_H);

	// Fill the rectangle with the given color
	fillRect(rect, color);
}

void Surface::writeTile(int charX, int charY, uint16 globalTileId,
		uint32 bgColor, uint32 tpColorIndex) {
	// Resolves globalTileId through the engine tile cache and blits the
	// cell-sized tile at the cell position.
	const Graphics::ManagedSurface *tile =
		g_engine->getTileCache().tileSurface(globalTileId);
	if (!tile)
		return;

	g_engine->getGfx().showColors(
		g_engine->getTileCache().tileColors(globalTileId));

	const int dstX = charX * FONT_W;
	const int dstY = charY * FONT_H;

	for (int py = 0; py < tile->h; ++py) {
		for (int px = 0; px < tile->w; ++px) {
			uint32 srcPixel = tile->getPixel(px, py);
			// The symbol sets load with this color masked out and cleared to
			// black (Load8x8Set), so an unmasked symbol shows black there.
			if (srcPixel == kSymbolTransparentColor)
				srcPixel = 0;
			const uint32 outPixel = (srcPixel == tpColorIndex) ? bgColor : srcPixel;
			setPixel(dstX + px, dstY + py, outPixel);
		}
	}

	addDirtyRect(Common::Rect(dstX, dstY, dstX + tile->w, dstY + tile->h));
}

void Surface::drawFrameTiles(int startX, int startY, int endX, int endY,
		uint16 cornerTileId, uint16 sideTileId, uint16 edgeTileId,
		uint32 bgColor, uint32 tpColorIndex) {
	// Generic tile-frame renderer.
	// startX/startY/endX/endY are the INTERIOR bounds; the frame is drawn
	// one character cell outside in every direction, matching the x86 source:
	//   x_pos    = start_x - 1
	//   y_pos    = start_y - 1
	//   x_pos_00 = end_x   + 1
	//   y_pos_00 = end_y   + 1

	// A game or a platform may draw the standard frame its own way.
	if (cornerTileId == kFrameCornerTile && sideTileId == kFrameSideTile
			&& edgeTileId == kFrameEdgeTile
			&& (g_engine->drawGameFrame(*this, startX, startY, endX, endY,
					bgColor, tpColorIndex)
				|| g_engine->getGfx().drawFrame(*this, startX, startY, endX, endY)))
		return;

	const int x0 = startX - 1;  // x_pos
	const int y0 = startY - 1;  // y_pos
	const int x1 = endX   + 1;  // x_pos_00
	const int y1 = endY   + 1;  // y_pos_00

	// Four corners
	writeTile(x0, y0, cornerTileId, bgColor, tpColorIndex);
	writeTile(x1, y0, cornerTileId, bgColor, tpColorIndex);
	writeTile(x0, y1, cornerTileId, bgColor, tpColorIndex);
	writeTile(x1, y1, cornerTileId, bgColor, tpColorIndex);

	// Top and bottom horizontal edges (start_x..end_x)
	for (int x = startX; x <= endX; ++x) {
		writeTile(x, y0, edgeTileId, bgColor, tpColorIndex);
		writeTile(x, y1, edgeTileId, bgColor, tpColorIndex);
	}

	// Left and right vertical edges (start_y..end_y)
	for (int y = startY; y <= endY; ++y) {
		writeTile(x0, y, sideTileId, bgColor, tpColorIndex);
		writeTile(x1, y, sideTileId, bgColor, tpColorIndex);
	}
}

void Surface::drawFrame(int startX, int startY, int endX, int endY,
		uint32 bgColor, uint32 tpColorIndex) {
	drawFrameTiles(startX, startY, endX, endY,
		kFrameCornerTile, kFrameSideTile, kFrameEdgeTile, bgColor, tpColorIndex);
}

void Surface::drawWindow(int startX, int startY, int endX, int endY, uint32 color) {
	clearBox(startX, startY, endX, endY, color);
	drawFrame(startX, startY, endX, endY, color);
}

void Surface::drawWindow(int startX, int startY, int endX, int endY,
		uint32 color, int titleColor, const Common::String &title) {
	clearBox(startX, startY, endX, endY, color);
	drawFrame(startX, startY, endX, endY, color);
	if (!title.empty()) {
		int x = (endX + startX - (int)title.size()) / 2;
		writeStringC(x, startY, titleColor, title);
	}
}

} // namespace Gfx
} // namespace Shared
} // namespace Goldbox
