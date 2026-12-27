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

#include "wizardry/game/werdna.h"
#include "wizardry/game/werdna_save.h"
#include "wizardry/resources/tile_image.h"
#include "wizardry/ui/menu.h"
#include "wizardry/views/tile_view.h"

namespace Wizardry {

/** Wizardry IV after the title: the menu, save games, story and nightmares (SHOPS) */
class WerdnaStart : public TileView {
private:
	enum State {
		kMenu,
		kWhichGame,
		kStory,
		kEntering,
		kSaveWhich,   ///< after quitting the maze
		kMoveFrom,
		kMoveTo,
		kGhostPictures,  ///< the ghost of Trebor, before the nightmares
		kNightmares      ///< Werdna is dead: until RETURN
	};

	enum Arrival {
		kArriveMenu,
		kArriveSaving,
		kArriveDead,
		kArriveCaught,   ///< dead by the ghost of Trebor
		kArriveResume    ///< a ScummVM save game loaded: into the maze
	};

	State _state = kMenu;
	Arrival _arrival = kArriveMenu;   ///< set before the view shows
	Menu _menu;
	Common::Array<TileImage> _pictures;
	WerdnaSaveGame _game;     ///< the save game to play
	Werdna::Visit _visit;     ///< the level as it was left, from a ScummVM save
	int _moveFrom = 0;
	bool _keepExplored = false;   ///< the squares stood on came with the game

	/** A save game number typed, 1 to 8, or 0 */
	static int slotKey(uint16 ascii);

	void showMenu();
	void choose(int result);
	void play(int slot);
	void save(int slot);
	void newGame();
	void enterMaze();
	void loadPictures(int first);
	void showNightmares();

protected:
	void drawTiles(TextWindow &window) override;
	void timeout() override;

public:
	WerdnaStart() : TileView(false) {}

	/** Asks which save game to save to */
	static void quitExpedition();

	/** SHOPS 4: @p caught shows the ghost of Trebor first */
	static void nightmares(bool caught);

	/** What SHOPS 7 saves of the game being played */
	static WerdnaSaveGame currentGame();

	/** Waits for the title before any view shows; @p visit may be nullptr */
	static void resume(const WerdnaSaveGame &game, const Werdna::Visit &visit);

	bool msgFocus(const FocusMessage &msg) override;
	bool msgKeypress(const KeypressMessage &msg) override;
	bool msgMouseDown(const MouseDownMessage &msg) override;
};

} // End of namespace Wizardry

#endif
