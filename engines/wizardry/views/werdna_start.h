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

#ifndef WIZARDRY_VIEWS_WERDNA_START_H
#define WIZARDRY_VIEWS_WERDNA_START_H

#include "wizardry/resources/tile_image.h"
#include "wizardry/ui/menu.h"
#include "wizardry/views/tile_view.h"

namespace Wizardry {

/**
 * Wizardry IV after the title (SHOPS 12): the welcome with P)LAY GAME,
 * L)EAVE GAME and M)OVE SAVE GAMES. Playing asks which save game (SHOPS
 * 13); RETURN starts a new one, which tells Werdna's story (SHOPS 7)
 * before he enters the maze. The engine has no save games for IV yet, so
 * the numbers and M)OVE do nothing.
 */
class WerdnaStart : public TileView {
private:
	enum State {
		kMenu,
		kWhichGame,
		kStory,
		kEntering
	};

	State _state = kMenu;
	Menu _menu;
	Common::Array<TileImage> _pictures;

	void choose(int result);
	void newGame();
	void enterMaze();

protected:
	void drawTiles(TextWindow &window) override;
	void timeout() override;

public:
	WerdnaStart() : TileView("Werdna.Start", false) {}

	bool msgFocus(const FocusMessage &msg) override;
	bool msgKeypress(const KeypressMessage &msg) override;
	bool msgMouseDown(const MouseDownMessage &msg) override;
};

} // End of namespace Wizardry

#endif
