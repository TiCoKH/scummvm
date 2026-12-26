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

#ifndef ULTIMA_ULTIMA2_VIEWS_FMT_TOWNS_OVERWORLD_H
#define ULTIMA_ULTIMA2_VIEWS_FMT_TOWNS_OVERWORLD_H

#include "common/array.h"
#include "ultima/ultima2/data/towns_map.h"
#include "ultima/ultima2/data/towns_roster.h"
#include "ultima/ultima2/data/towns_world_state.h"
#include "ultima/ultima2/gfx/fmt/towns_tiles.h"
#include "ultima/ultima2/views/fmt/towns_game_view.h"

namespace Ultima {
namespace Ultima2 {
namespace Views {

/** The worlds of the FM Towns version */
class TownsOverworld : public TownsGameView {
private:
	typedef Graphics::Views::KeypressMessage KeypressMessage;

	enum State {
		kStateNone,
		kStateCommand,
		kStateAskExit,		// If the game should end
		kStateDirection,
		kStateReadyWeapon,
		kStateReadyArmour,
		kStateAsleep,		// The turns pass without commands
		kStateDead			// Waits for a key
	};

	/** What a direction is asked for */
	enum DirectionUse {
		kUseAttack,
		kUseFire
	};

	/** How the colors of the map change for a moment */
	enum Flash {
		kFlashNone,
		kFlashSpell,
		kFlashGate
	};

	enum ValuePage {
		kPageAttributes = 0,
		kPageCommands = 1,
		kPageMagic = 2,
		kPageCount = 3
	};

	/** Frame of a shot or a hit. The position is the one in the view. */
	struct Effect {
		int _x;
		int _y;
		int _sprite;
	};

	static const int kViewTiles = 11;
	static const int kViewCenter = kViewTiles / 2;
	static const int kViewSize = kViewTiles * Gfx::TownsTiles::kTileSize;

	Data::TownsMap _map;
	Gfx::TownsTiles _tiles;
	Common::Array<byte> _viewPixels;
	State _state = kStateNone;
	int _valuePage = kPageAttributes;
	uint32 _nextFrameTime = 0;
	uint _frame = 0;

	DirectionUse _directionUse = kUseAttack;
	bool _facingEast = false;	// Only for vehicles
	bool _isMove = false;		// The command counts as a move of a vehicle
	bool _isHalfTurn = false;	// The monsters wait for a vehicle's next move
	int _timeStopped = 0;		// Turns without the monsters
	uint32 _wakeTime = 0;		// When the next turn of a sleeping player begins
	Common::Array<Effect> _effects;	// Still to be shown on the map
	Flash _flash = kFlashNone;
	int _flashFrame = 0;

	Shared::TextBox *_statusBox = nullptr;
	Shared::TextBox *_valueBox = nullptr;
	Shared::TextBox *_messageBox = nullptr;
	Shared::TextBox *_deathBox = nullptr;

	static Data::TownsCharacter &player();
	static Data::TownsWorldState &worlds();
	int playerSprite() const;

	void drawLabels();
	void drawStatus();
	void drawPlayerImage();
	/** Show the attributes or a list of the commands or spells */
	void openValuePage(int page);
	void drawValues();
	void drawPosition();
	void drawMap();
	/** Draw everything that a turn can change */
	void redrawAll();
	void animate();
	void startFlash(Flash flash);
	void showFlashFrame();

	/** Print without starting a new line. The key can be nullptr. */
	void printText(const char *key);
	void message(const char *key);
	/** Put the cursor where the next command is shown */
	void prompt();
	void handleCommand(const KeypressMessage &msg);
	void move(int deltaX, int deltaY, const char *directionKey);
	/** Tells what is in the way. Some of the tiles hurt. */
	bool tryToEnter(int x, int y);
	void askDirection(DirectionUse use);
	void handleDirection(const KeypressMessage &msg);
	void board();
	void leaveVehicle();
	void negateTime();
	void saveAndQuit();
	void handleExitKey(const KeypressMessage &msg);

	void beginTurn();
	void passTurn();
	void endTurn();
	void updateTimeGate();
	void damagePlayer(int damage);
	void die();
	/** Go on with the last saved game */
	void revive();

	/** Get the character ready for the world */
	void preparePlayer();
	bool enterWorld(int world);
	/** Open the gate that belongs to the world and the phase */
	void openTimeGate();
	bool isTimeGate(int x, int y) const;
	void enterTimeGate();
	/** Image of the monster or vehicle, or the tile of an open time gate */
	int getObject(int x, int y) const;

	// Fighting, in towns_combat.cpp
	void attack();
	void strike(int deltaX, int deltaY);
	void damageMonster(Data::TownsMonster &monster);
	void defeatMonster(Data::TownsMonster &monster);
	void giveReward(int type);
	void removeMonster(Data::TownsMonster &monster, int object = Data::TOBJECT_NONE);
	void addGold(int amount);
	void fire();
	void fireCannon(int deltaX, int deltaY);
	void addEffect(int x, int y, int sprite);
	void openReadyList(State state);
	void handleReadyKey(const KeypressMessage &msg);

	void moveMonsters();
	bool canMonsterMove(const Data::TownsMonster &monster, int x, int y) const;
	void spawnMonster();
	void monsterAttack(const Data::TownsMonster &monster);
	void stealItem();
	/** Returns false if the monster can't or doesn't want to shoot */
	bool monsterShoot(const Data::TownsMonster &monster);
	void hitByShot(int type);
	/** Returns true if an item protected the player from the spell */
	bool resistSpell(const char *spellKey, int item, const char *savedKey);

protected:
	void start() override;
	void freeResources() override;

public:
	TownsOverworld();
	~TownsOverworld() override;

	/** Put the player somewhere else. Returns false if there is no such place. */
	bool goTo(const Data::TownsPosition &position);
	Data::TownsPosition position() const;

	bool msgKeypress(const KeypressMessage &msg) override;
	bool tick() override;
};

} // namespace Views
} // namespace Ultima2
} // namespace Ultima

#endif
