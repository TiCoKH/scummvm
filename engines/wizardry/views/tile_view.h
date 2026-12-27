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

#ifndef WIZARDRY_VIEWS_TILE_VIEW_H
#define WIZARDRY_VIEWS_TILE_VIEW_H

#include "wizardry/events.h"
#include "wizardry/data/globals.h"
#include "wizardry/gfx/text_window.h"

namespace Wizardry {

/** Base class of the views that draw through the tile screen */
class TileView : public UIElement {
private:
	Common::Rect _tiles;
	bool _framed;

protected:
	virtual void drawTiles(TextWindow &window) = 0;

public:
	TileView(bool framed);

	const Common::Rect &getTileBounds() const { return _tiles; }

	void draw() override;
};

} // End of namespace Wizardry

#endif
