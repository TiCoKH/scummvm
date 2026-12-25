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


#include "ultima/ultima1/views/fmt/intro_towns_graphics.h"
#include "common/textconsole.h"
#include "graphics/views/events.h"

namespace Ultima {
namespace Ultima1 {
namespace Views {

IntroTownsGraphics::IntroTownsGraphics(Shared::TownsScreen &screen,
		const byte *defaultPaletteRGB48) :
		_screen(screen), _defaultPaletteRGB48(defaultPaletteRGB48) {
	if (!defaultPaletteRGB48)
		error("IntroTownsGraphics: Requires a default palette");
}

void IntroTownsGraphics::setSlideRaster(int index, const IntroSlideRaster &raster) {
	if (index < 0 || index >= int(ARRAYSIZE(_slides))) {
		warning("IntroTownsGraphics::setSlideRaster(): Invalid slide %d", index);
		return;
	}
	_slides[index] = raster;
}

bool IntroTownsGraphics::setDisplayPage(int originalMode) {
	return _screen.setLegacyDisplayPage(originalMode);
}

bool IntroTownsGraphics::drawSlide(uint8 slideIndex) {
	if (slideIndex >= ARRAYSIZE(_slides) || !_slides[slideIndex].pixels ||
			_screen.getLayerBpp(0) != 1) {
		warning("IntroTownsGraphics::drawSlide(): Invalid slide %u or non-indexed text page", slideIndex);
		return false;
	}
	const IntroSlideRaster &slide = _slides[slideIndex];
	setDisplayPage(0);
	_screen.setWritePage(1);
	const bool ok = _screen.putPixelBlock(slide.pixels, slide.dataBytes, 31, 16,
			slide.width, slide.height, slide.bitsPerPixel);
	_screen.setWritePage(0);
	_screen.applyDefaultPalette4bit(_defaultPaletteRGB48);
	return ok;
}

void IntroTownsGraphics::present() {
	_screen.update(*Graphics::Views::g_events->getScreen());
}

} // End of namespace Views
} // End of namespace Ultima1
} // End of namespace Ultima
