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

#include "goldbox/gfx/backend/pc98_gfx_backend.h"
#include "common/system.h"
#include "common/textconsole.h"
#include "engines/util.h"
#include "graphics/palette.h"
#include "graphics/paletteman.h"
#include "goldbox/data/daxfilemanager.h"
#include "goldbox/gfx/backend/dos_gfx_backend.h"
#include "goldbox/gfx/dax_font.h"
#include "goldbox/gfx/pic.h"
#include "goldbox/data/daxheadercontainer.h"
#include "goldbox/data/format/pc98_dax_format.h"
#include "common/file.h"
#ifdef USE_SJIS
#include "graphics/sjis.h"
#endif

namespace Goldbox {
namespace Gfx {

void Pc98GfxBackend::initScreen() {
	initGraphics(640, 400);
}

void Pc98GfxBackend::setupPalette() {
	// The 8 digital colors, in EGA index order: Pc98DaxFormat converts the
	// art to EGA indices and the engine names colors by EGA index. Each dark
	// EGA color shows as its bright digital color; 8 (dark gray) is the
	// opaque black of masked art.
	static const uint8 kEgaRgb[16][3] = {
		{ 0, 0, 0 },       { 0, 0, 255 },     { 0, 255, 0 },   { 0, 255, 255 },
		{ 255, 0, 0 },     { 255, 0, 255 },   { 255, 255, 0 }, { 255, 255, 255 },
		{ 0, 0, 0 },       { 0, 0, 255 },     { 0, 255, 0 },   { 0, 255, 255 },
		{ 255, 0, 0 },     { 255, 0, 255 },   { 255, 255, 0 }, { 255, 255, 255 }
	};
	Graphics::Palette pal(16);
	for (uint i = 0; i < 16; ++i)
		pal.set(i, kEgaRgb[i][0], kEgaRgb[i][1], kEgaRgb[i][2]);
	g_system->getPaletteManager()->setPalette(pal);
}

const GfxBackend::ArtColors &Pc98GfxBackend::artColors() const {
	// The PC-98 port is built from the same Pascal tables as DOS; these are
	// unverified against its redrawn art, except the wall tiles: their mask
	// plane becomes color 0 (Pc98DaxFormat), and LightMagenta is a real color.
	static const ArtColors kColors = {
		0, 8, 8, 13, 8,
		{ 0x91, 0xA2, 0xB3, 0xC4, 0xE6, 0xF7 },
		{
			{ 0x00, 0x0F, 0x0C, 0x0B, 0x0D, 0x0A, 0x09, 0x0E,
			  0x00, 0x0F, 0x0C, 0x0B, 0x0D, 0x0A, 0x09, 0x0E },
			0x00, 0x0F, 0x08, 0x07, 0x08, 0x06, 0x01,
			{ 0x0B, 0x00, 0x07, 0x06 }
		},
		-1
	};
	return kColors;
}

void Pc98GfxBackend::fillPicRect(Graphics::ManagedSurface &dst,
		const Common::Rect &rect, uint8 color) const {
	// Blit.FillPicRect: an EGA color is a checkerboard of two digital colors
	// (tables at 1919:5378 and 1919:5388), the first where x + y is even.
	static const uint8 kEven[16] = { 0, 1, 4, 5, 2, 3, 0, 7, 7, 1, 4, 5, 2, 3, 6, 7 };
	static const uint8 kOdd[16] = { 0, 1, 4, 5, 2, 3, 2, 0, 7, 1, 4, 5, 2, 3, 6, 7 };
	const uint8 even = Data::Pc98DaxFormat::digitalToEga(kEven[color & 15]);
	const uint8 odd = Data::Pc98DaxFormat::digitalToEga(kOdd[color & 15]);
	Common::Rect r = rect;
	r.clip(Common::Rect(dst.w, dst.h));
	if (r.isEmpty())
		return;
	for (int y = r.top; y < r.bottom; ++y) {
		uint8 *row = (uint8 *)dst.getBasePtr(r.left, y);
		for (int x = r.left; x < r.right; ++x)
			*row++ = ((x + y) & 1) ? odd : even;
	}
	dst.addDirtyRect(r);
}

static const uint8 kPc98FontBlock = 201;

// The full-width character of each half-width one (TextRend FUN_1394_09f5,
// table at 1919:13E4, Shift-JIS): ASCII 0x20-0x5F, then 0x61-0x7E (the game
// writes the voiced katakana ga..po and vu as the letters a..z), then the
// half-width katakana 0xA1-0xDF.
static const uint16 kFullWidth[157] = {
	0x8140, 0x8149, 0x8168, 0x8194, 0x8190, 0x8193, 0x8195, 0x8166,
	0x8169, 0x816A, 0x8196, 0x817B, 0x8143, 0x817C, 0x8144, 0x815E,
	0x824F, 0x8250, 0x8251, 0x8252, 0x8253, 0x8254, 0x8255, 0x8256,
	0x8257, 0x8258, 0x8146, 0x8147, 0x8183, 0x8181, 0x8145, 0x8148,
	0x8197, 0x8260, 0x8261, 0x8262, 0x8263, 0x8264, 0x8265, 0x8266,
	0x8267, 0x8268, 0x8269, 0x826A, 0x826B, 0x826C, 0x826D, 0x826E,
	0x826F, 0x8270, 0x8271, 0x8272, 0x8273, 0x8274, 0x8275, 0x8276,
	0x8277, 0x8278, 0x8279, 0x816D, 0x818F, 0x816E, 0x814F, 0x8140,
	0x834B, 0x834D, 0x834F, 0x8351, 0x8353, 0x8355, 0x8357, 0x8359,
	0x835B, 0x835D, 0x835F, 0x8361, 0x8364, 0x8366, 0x8368, 0x836F,
	0x8372, 0x8375, 0x8378, 0x837B, 0x8370, 0x8373, 0x8376, 0x8379,
	0x837C, 0x8394, 0x816F, 0x8162, 0x8170, 0x8160, 0x8142, 0x8175,
	0x8176, 0x8141, 0x8145, 0x8392, 0x8340, 0x8342, 0x8344, 0x8346,
	0x8348, 0x8383, 0x8385, 0x8387, 0x8362, 0x815B, 0x8341, 0x8343,
	0x8345, 0x8347, 0x8349, 0x834A, 0x834C, 0x834E, 0x8350, 0x8352,
	0x8354, 0x8356, 0x8358, 0x835A, 0x835C, 0x835E, 0x8360, 0x8363,
	0x8365, 0x8367, 0x8369, 0x836A, 0x836B, 0x836C, 0x836D, 0x836E,
	0x8371, 0x8374, 0x8377, 0x837A, 0x837D, 0x837E, 0x8380, 0x8381,
	0x8382, 0x8384, 0x8386, 0x8388, 0x8389, 0x838A, 0x838B, 0x838C,
	0x838D, 0x838F, 0x8393, 0x814A, 0x814B,
};

Common::String Pc98GfxBackend::toFullWidth(const Common::String &str) const {
	Common::String out;
	// Text with no byte from 0x80 is the engine's English (names, numbers,
	// untranslated strings): its small letters are letters, drawn as
	// capitals like the game font, not the game's voiced kana.
	bool english = true;
	for (uint i = 0; i < str.size() && english; ++i)
		english = (uint8)str[i] < 0x80;

	// Whether the last kana takes a voicing mark: 1 dakuten, 2 dakuten and
	// handakuten (ha..ho), 3 u (makes vu).
	int voicing = 0;
	for (uint i = 0; i < str.size(); ++i) {
		const uint8 c = (uint8)str[i];
		if (((c >= 0x81 && c <= 0x9F) || (c >= 0xE0 && c <= 0xEF)) && i + 1 < str.size()) {
			out += (char)c;
			out += str[++i];
			voicing = 0;
			continue;
		}
		if ((c == 0xDE || c == 0xDF) && voicing && out.size() >= 2) {
			// The mark changes the kana before it: +1 voiced, +2 semi-voiced.
			const uint last = out.size() - 1;
			const uint8 trail = (uint8)out[last];
			if (voicing == 3 && c == 0xDE)
				out.setChar((char)0x94, last);          // ウ -> ヴ
			else if (voicing != 3 && (c == 0xDE || voicing == 2))
				out.setChar((char)(trail + (c == 0xDE ? 1 : 2)), last);
			voicing = 0;
			continue;
		}
		if (english && c >= 'a' && c <= 'z') {
			out += (char)0x82;
			out += (char)(0x60 + (c - 'a'));     // Ａ..Ｚ
			voicing = 0;
			continue;
		}
		if (english && (c == '>' || c == '_')) {
			out += (char)0x81;
			out += (char)(c == '>' ? 0x84 : 0x51); // ＞ ＿
			voicing = 0;
			continue;
		}
		int index = -1;
		if (c >= 0x20 && c <= 0x5F)
			index = c - 0x20;
		else if (c >= 0x61 && c <= 0x7E)
			index = c - 0x21;
		else if (c >= 0xA1 && c <= 0xDF)
			index = c - 0x43;
		if (index < 0) {
			out += (char)c;     // line breaks and other control codes
			voicing = 0;
			continue;
		}
		out += (char)(kFullWidth[index] >> 8);
		out += (char)(kFullWidth[index] & 0xFF);
		voicing = (c == 0xB3) ? 3 : (c >= 0xB6 && c <= 0xC4) ? 1
			: (c >= 0xCA && c <= 0xCE) ? 2 : 0;
	}
	return out;
}

Pc98GfxBackend::~Pc98GfxBackend() {
#ifdef USE_SJIS
	delete _sjisFont;
#endif
}

int Pc98GfxBackend::drawSjisChar(Graphics::ManagedSurface &dst, uint16 code, int x, int y,
		uint32 color) const {
#ifdef USE_SJIS
	if (!_sjisFont)
		return 0;
	// FontSJIS takes the lead byte low and the trail byte high.
	const uint16 ch = code < 0x100 ? code : (uint16)((code >> 8) | ((code & 0xFF) << 8));
	const int width = _sjisFont->getCharWidth(ch);
	if (width <= 0)
		return 0;
	if (x >= 0 && y >= 0 && x + width <= dst.w && y + (int)_sjisFont->getFontHeight() <= dst.h) {
		_sjisFont->drawChar(*dst.surfacePtr(), ch, x, y, color, color);
		dst.addDirtyRect(Common::Rect(x, y, x + width, y + _sjisFont->getFontHeight()));
	}
	return width;
#else
	return 0;
#endif
}

Graphics::Font *Pc98GfxBackend::createFont(Data::DaxFileManager &dax) {
	// 8X8D block 201: the 177 DOS glyphs redrawn at 16x16, one bit per pixel.
	Common::SharedPtr<Data::DaxBlock8x8D> block =
		dax.loadAs<Data::DaxBlock8x8D>(Data::DaxFamily::k8x8d, kPc98FontBlock);
	if (!block)
		error("Failed to load font block %d from 8x8d container", kPc98FontBlock);

#ifdef USE_SJIS
	// The Japanese text: kanji and full-width symbols 16x16, ASCII and
	// half-width kana 8x16.
	delete _sjisFont;
	_sjisFont = Graphics::FontSJIS::createFont(Common::kPlatformPC98);
	if (!_sjisFont)
		warning("No PC-98 kanji font (FONT.ROM, FONT.BMP or SJIS.FNT): Japanese text is not shown");
#else
	warning("Built without Shift-JIS support: Japanese text is not shown");
#endif
	return new DaxFont(block, 16);
}

/** The single block of a PC-98 DAX file, unpacked. */
static bool loadSingleBlock(const Data::DaxFileManager &dax,
		const Common::Path &path, Common::Array<uint8> &out) {
	Common::File file;
	if (!file.open(path))
		return false;
	Data::DaxHeaderContainer headers;
	dax.getFormat().parseHeaders(file, headers);
	if (headers.getHeaders().empty())
		return false;
	const Data::DaxHeader &header = headers.getHeaders()[0];
	Common::Array<uint8> packed(header.compSize);
	file.seek(headers.getFileDataOffset() + header.offset);
	if (file.read(packed.data(), packed.size()) != packed.size())
		return false;
	out.resize(header.rawSize);
	return dax.getFormat().unpack(packed, out);
}

Pic *Pc98GfxBackend::loadTitlePicture(Data::DaxFileManager &dax, int index) const {
	// VIEW_Title: TITLE<n>B/R/G.DAX hold the blue, red and green planes of a
	// 640x400 screen, 80 bytes per row.
	static const char kPlanes[3] = { 'B', 'R', 'G' };
	static const int kWidth = 640;
	static const int kHeight = 400;
	Common::Array<uint8> planes[3];
	for (int p = 0; p < 3; ++p) {
		const Common::Path path(Common::String::format("TITLE%d%c.DAX",
			index, kPlanes[p]));
		if (!loadSingleBlock(dax, path, planes[p])
				|| planes[p].size() < kWidth / 8 * kHeight) {
			warning("PC-98 title plane %s could not be loaded",
				path.toString().c_str());
			return nullptr;
		}
	}

	Pic *pic = new Pic(kWidth, kHeight);
	for (int y = 0; y < kHeight; ++y) {
		for (int x = 0; x < kWidth; ++x) {
			const int offset = y * (kWidth / 8) + x / 8;
			const int bit = 7 - (x & 7);
			const uint8 color = ((planes[0][offset] >> bit) & 1)
				| (((planes[1][offset] >> bit) & 1) << 1)
				| (((planes[2][offset] >> bit) & 1) << 2);
			pic->setPixel(x, y, Data::Pc98DaxFormat::digitalToEga(color));
		}
	}
	return pic;
}

uint8 Pc98GfxBackend::mapChar(uint8 chr) const {
	// Same glyph order as the DOS font.
	return DosGfxBackend::fontIndex(chr);
}

} // namespace Gfx
} // namespace Goldbox
