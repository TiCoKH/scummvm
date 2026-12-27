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
#include "common/config-manager.h"
#include "common/file.h"
#include "common/rendermode.h"
#include "wizardry/resources/release_reader.h"
#include "wizardry/gfx/tile_renderer.h"
#include "wizardry/resources/title_image.h"

namespace Wizardry {

bool IbmReader::prefersHighSet() const {
	// The original picks the two-colour set when Alt is held at start-up.
	// Only one release has pictures for it; the others stay in four colours.
	const char *pictures = _profile.high.pictures;
	return pictures && Common::File::exists(pictures) && ConfMan.hasKey("render_mode") &&
		Common::parseRenderMode(ConfMan.get("render_mode")) == Common::kRenderCGA_BW;
}

void IbmReader::setColours(TileRenderer &renderer) const {
	renderer.setCgaPalette(ConfMan.getInt("cga_palette"));
}

bool IbmReader::openTitle(const GfxSet &gfx, TileImage &image) const {
	// 70 of the 80 bytes of a row are shown, starting at byte 4 of the
	// file. What follows in the file is left-over disk data.
	const TitleFormat format = { 4, 70, 1 };
	return loadTitleImage(gfx, format, image);
}

} // End of namespace Wizardry
