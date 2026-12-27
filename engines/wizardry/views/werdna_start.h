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

/**
 * Wizardry IV after the title (SHOPS 12): the welcome with P)LAY GAME,
 * L)EAVE GAME and M)OVE SAVE GAMES. Playing asks which save game (SHOPS
 * 13); RETURN, or a save game without a living Werdna, starts a new one,
 * which tells Werdna's story (SHOPS 7) before he enters the maze. Quitting
 * the maze comes here to save (SHOPS 19), and Werdna's death to the
 * nightmares (SHOPS 4).
 */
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
	WerdnaStart() : TileView("Werdna.Start", false) {}

	/**
	 * Y to QUIT THIS EXPEDITION: asks which save game to save to, then
	 * shows the menu; ESC goes back to the maze
	 */
	static void quitExpedition();

	/**
	 * SHOPS 4: Werdna is dead. The nightmares, then the menu.
	 * @param caught  The ghost of Trebor shows first
	 */
	static void nightmares(bool caught);

	/** What SHOPS 7 saves of the game being played */
	static WerdnaSaveGame currentGame();

	/**
	 * A ScummVM save game loaded: ENTERING, then Werdna in the maze as
	 * saved. Before any view shows, it waits for the title.
	 * @param visit  The level as it was left, if known
	 */
	static void resume(const WerdnaSaveGame &game, const Werdna::Visit &visit);

	bool msgFocus(const FocusMessage &msg) override;
	bool msgKeypress(const KeypressMessage &msg) override;
	bool msgMouseDown(const MouseDownMessage &msg) override;
};

} // End of namespace Wizardry

#endif
