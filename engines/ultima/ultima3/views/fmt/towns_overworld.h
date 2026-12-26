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

#ifndef ULTIMA_ULTIMA3_VIEWS_FMT_TOWNS_OVERWORLD_H
#define ULTIMA_ULTIMA3_VIEWS_FMT_TOWNS_OVERWORLD_H

#include "common/array.h"
#include "ultima/ultima3/data/towns_map.h"
#include "ultima/ultima3/data/towns_party.h"
#include "ultima/ultima3/data/towns_world_state.h"
#include "ultima/ultima3/gfx/fmt/towns_tiles.h"
#include "ultima/ultima3/views/fmt/towns_game_view.h"

namespace Ultima {
namespace Ultima3 {
namespace Views {

/** Sosaria and its towns and castles in the FM Towns version */
class TownsOverworld : public TownsGameView {
private:
	static const int kViewTiles = Data::TownsMap::kViewTiles;
	static const int kViewSize = kViewTiles * Gfx::TownsTiles::kTileSize;

	typedef Graphics::Views::KeypressMessage KeypressMessage;
	typedef void (TownsOverworld::*DirectionAction)(int direction);

	enum State {
		kStateNone,
		kStateCommand,
		kStateConfirmExit,
		kStateDirection,
		kStateDead				// Waits for a key
	};

	/** In the order of the winds */
	enum Direction {
		kNorth = 0,
		kEast = 1,
		kSouth = 2,
		kWest = 3,
		kDirectionCount = 4
	};

	/** How the colors of the map change for a moment */
	enum Flash {
		kFlashNone,
		kFlashHit,
		kFlashGate
	};

	/** Frame of a shot or an explosion. The position is the one in the view. */
	struct Effect {
		int _x;
		int _y;
		int _sprite;
	};

	static const int kViewCenter = kViewTiles / 2;
	static const int kEatTurns = 4;		// Not in Sosaria
	static const int kHealTurns = 10;

	Data::TownsMap _map;
	Gfx::TownsTiles _tiles;
	Common::Array<byte> _viewPixels;
	State _state = kStateNone;
	int _x = 0;
	int _y = 0;
	int _sprite = 0;			// Picture of the party
	int _facing = kNorth;		// Only for vehicles
	bool _isMove = false;		// The command was a move, or passing
	bool _isHalfTurn = false;	// The monsters wait for a vehicle's next move
	int _eatCounter = kEatTurns;
	int _healCounter = kHealTurns - 1;
	DirectionAction _directionAction = nullptr;
	int _wind = 0;				// 0 for none, or north, east, south, west
	int _windFrames = 0;		// Until it may change
	uint32 _nextFrameTime = 0;
	uint _frame = 0;
	Common::Array<Effect> _effects;	// Still to be shown on the map
	Flash _flash = kFlashNone;
	int _flashFrame = 0;
	int _playerFlashes[Data::TOWNS_PARTY_SIZE] = {};	// Frames

	Shared::TextBox *_playerBoxes[Data::TOWNS_PARTY_SIZE] = {};
	Shared::TextBox *_messageBox = nullptr;
	Shared::TextBox *_windBox = nullptr;
	Shared::TextBox *_moonBox = nullptr;
	Shared::TextBox *_deathBox = nullptr;

	Data::TownsParty &party() const;
	Data::TownsWorldState &world() const;
	bool isInWorld() const { return _map.place() == Data::TPLACE_NONE; }
	/** What is there, a tile or a monster type */
	int getObject(int x, int y) const;

	void openPlayerBoxes();
	void closeBoxes();
	/** Show the values and the picture of a member (SCR_drawPlayer) */
	void drawPlayer(int index);
	/** Invert the box of a member for a moment, after drawing it */
	void flashPlayer(int index);
	void stopPlayerFlash(int index);
	/** Take the picture of the party for its vehicle or first member */
	void updateSprite();
	void drawMap();
	/** Draw something on the map, if its cell can be seen */
	void drawSprite(const byte *view, int column, int row, int sprite);
	/** Position in the view. Returns false if that is outside of it. */
	bool getViewPosition(int x, int y, int &column, int &row) const;
	void drawMoons();
	void drawMoon(int column, int phase);
	void updateWind();
	void animate();
	void startFlash(Flash flash);
	void showFlashFrame();

	void message(const char *key);
	/** Put the cursor where the next command is shown */
	void prompt();
	void move(int direction);
	/** Tells what is in the way. Lava and force fields hurt. */
	bool tryToEnter(int x, int y);
	void tellObstacle(int object);
	void burnParty(int tile);
	void askDirection(DirectionAction action);
	void handleDirection(const KeypressMessage &msg);
	/** Quit and save */
	void saveGame();
	void answerExit(const KeypressMessage &msg);

	/** End the turn, and get ready for the next command */
	void finishTurn();
	void endTurn();
	/** Food, magic, poison and healing (PTY_passTurn) */
	void passTime();
	void enterMoonGate();
	void die();
	/** Go on with the last saved game */
	void revive();

	// Vehicles and monsters, in towns_monsters.cpp
	void board();
	void leaveVehicle();
	void fire();
	void fireCannon(int direction);
	void addEffect(int column, int row, int sprite);
	void moveMonsters();
	void fight(Data::TownsMonster &monster);
	/** Shoot from a cell of the view (MON_shoot) */
	void monsterShoot(int column, int row);
	void hitByShot();

protected:
	void start() override;
	void freeResources() override;

public:
	TownsOverworld();
	~TownsOverworld() override;

	/**
	 * Go to a town or castle, or to Sosaria with TPLACE_NONE.
	 * Returns false if there is no such place.
	 */
	bool goTo(int place, int x, int y);
	void setMoons(int phase1, int phase2);

	/** Get a horse or ship, or walk with TMONSTER_PARTY */
	void setVehicle(int type);

	bool msgKeypress(const Graphics::Views::KeypressMessage &msg) override;
	bool tick() override;
};

} // namespace Views
} // namespace Ultima3
} // namespace Ultima

#endif
