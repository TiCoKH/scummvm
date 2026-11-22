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

#ifndef GOLDBOX_GFX_BACKEND_PC98_GFX_BACKEND_H
#define GOLDBOX_GFX_BACKEND_PC98_GFX_BACKEND_H

#include "goldbox/gfx/backend/gfx_backend.h"

namespace Graphics {
class FontSJIS;
}

namespace Goldbox {
namespace Gfx {

/**
 * PC-98: 640x400 with three bitplanes (8 digital colors), drawn at double
 * the DOS resolution. The game font is the DOS font redrawn at 16x16. The
 * Japanese text (Shift-JIS) of the game data is drawn with the PC-98 kanji
 * and ANK font, which the original took from the machine's font ROM:
 * ScummVM's FontSJIS reads FONT.ROM or FONT.BMP of a PC-98, or its own
 * SJIS.FNT.
 */
class Pc98GfxBackend : public GfxBackend {
public:
	~Pc98GfxBackend() override;
	bool hasSjisText() const override { return _sjisFont != nullptr; }
	bool kanjiForAll() const override { return _sjisFont != nullptr && !_english; }
	bool halfWidthText() const override { return _sjisFont != nullptr && _english; }
	void setEnglish(bool english) override { _english = english; }
	Common::String toFullWidth(const Common::String &str) const override;
	int drawSjisChar(Graphics::ManagedSurface &dst, uint16 code, int x, int y,
		uint32 color) const override;
	void initScreen() override;
	void setupPalette() override;
	Graphics::Font *createFont(Data::DaxFileManager &dax) override;
	uint8 mapChar(uint8 chr) const override;
	Pic *loadTitlePicture(Data::DaxFileManager &dax, int index) const override;
	int cellSize() const override { return 16; }
	const ArtColors &artColors() const override;
	void fillPicRect(Graphics::ManagedSurface &dst, const Common::Rect &rect,
		uint8 color) const override;

private:
	Graphics::FontSJIS *_sjisFont = nullptr;
	bool _english = false;
};

} // namespace Gfx
} // namespace Goldbox

#endif
