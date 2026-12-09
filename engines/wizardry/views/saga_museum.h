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

#ifndef WIZARDRY_VIEWS_SAGA_MUSEUM_H
#define WIZARDRY_VIEWS_SAGA_MUSEUM_H

#include "common/array.h"
#include "wizardry/game/museum.h"
#include "wizardry/resources/psx_picture.h"
#include "wizardry/views/tile_view.h"

namespace Wizardry {

/**
 * The museums of the PlayStation Llylgamyn Saga, of the monsters defeated
 * (FUN_8003e288) and of the items identified (FUN_8003f8fc), for the game
 * being played. Reached with M in the castle, or from the title, which
 * shows the newest save as the original shows its memory card. The list
 * shows what has been counted; Return shows a page about one of them with
 * its colour picture,
 * Left and Right go to the other museum or, on a page, to the one before
 * or after. Escape goes back.
 *
 * The picture is drawn over blank tiles, in palette colours 2 and up that
 * the tile screen does not use.
 */
class SagaMuseum : public TileView {
private:
	enum {
		kListRows = 18,
		kPictureCol = 28,   ///< inside the frame; the text keeps to the left of it
		kPictureRow = 3
	};

	Museum _museum;
	Common::Array<uint> _ids;
	bool _startWithItems = false;
	bool _items = false;
	bool _page = false;
	uint _selected = 0;
	uint _first = 0;
	PsxPicture _picture;
	bool _hasPicture = false;
	int _pictureOf = -1;   ///< the entry the picture belongs to

	void loadPicture();
	void drawPicture();

	void collect();
	void drawList(TextWindow &window);
	void drawMonster(TextWindow &window, uint id);
	void drawItem(TextWindow &window, uint id);

protected:
	void drawTiles(TextWindow &window) override;

public:
	SagaMuseum();

	/**
	 * Opens the museum over the current view
	 * @param items  Starts with the items, not the monsters
	 * @param saved  Shows the counts of the newest save, not the game's
	 */
	static void open(bool items, bool saved);

	bool msgFocus(const FocusMessage &msg) override;
	bool msgUnfocus(const UnfocusMessage &msg) override;
	void draw() override;
	bool msgKeypress(const KeypressMessage &msg) override;
	bool msgMouseDown(const MouseDownMessage &msg) override;
};

} // End of namespace Wizardry

#endif
