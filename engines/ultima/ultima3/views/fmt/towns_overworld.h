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
#include "ultima/ultima3/data/towns_battle.h"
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
	/** Gets the direction, or else the member, or the position among the letters */
	typedef void (TownsOverworld::*AnswerAction)(int answer);

	enum State {
		kStateNone,
		kStateCommand,
		kStateConfirmExit,
		kStateDirection,
		kStatePlayer,
		kStateLetter,
		kStateZtats,
		kStateOverview,			// Shows the whole map
		kStateBattle,			// Something happens, or it's the turn of the monsters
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

	enum BattleStepKind {
		kStepAttack,			// With the weapon in _power
		kStepHitMonster,		// _power is negative to kill
		kStepExperience,		// For all that were killed
		kStepHurtMember,
		kStepMiss
	};

	/** Something in a combat that waits until the pictures before it were shown */
	struct BattleStep {
		BattleStepKind _kind;
		int _fighter;
		int _power;
		bool _isShown;			// The explosion before it
	};

	static const int kNoAnswer = -1;	// To pass
	static const int kStoppedTurns = 10;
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
	int _timeStopped = 0;		// Turns
	AnswerAction _answerAction = nullptr;
	bool _canBeDead = false;	// The member that is asked for
	Common::String _letters;	// That can be answered
	int _letterEffect = 0;		// Sound for the others
	int _actor = 0;				// Member that casts a spell, readies something or is shown
	bool _isClericSpell = false;
	int _spellPower = 0;
	int _wind = 0;				// 0 for none, or north, east, south, west
	int _windFrames = 0;		// Until it may change
	uint32 _nextFrameTime = 0;
	uint _frame = 0;
	Common::Array<Effect> _effects;	// Still to be shown on the map
	Flash _flash = kFlashNone;
	int _flashFrame = 0;
	int _playerFlashes[Data::TOWNS_PARTY_SIZE] = {};	// Frames

	Data::TownsBattle _battle;
	Common::Array<BattleStep> _steps;
	int _fighter = 0;			// Whose turn it is
	int _enemy = 0;				// Slot of the monster in the world
	bool _isAttacked = false;	// The monster started it
	int _killCount = 0;
	int _markFrame = 0;

	int _ztatsPage = 0;
	int _nextItem = 0;			// First one of the next page, or 0

	Shared::TextBox *_playerBoxes[Data::TOWNS_PARTY_SIZE] = {};
	Shared::TextBox *_messageBox = nullptr;
	Shared::TextBox *_windBox = nullptr;
	Shared::TextBox *_moonBox = nullptr;
	Shared::TextBox *_deathBox = nullptr;
	Shared::TextBox *_statusBox = nullptr;

	Data::TownsParty &party() const;
	Data::TownsWorldState &world() const;
	bool isInWorld() const { return _map.place() == Data::TPLACE_NONE; }
	bool isWaiting() const { return _state == kStateCommand && !_battle.isActive(); }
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
	/** Draw the map, or the arena in a combat */
	void drawMap();
	void showView();
	/** Draw something on the map, if its cell can be seen */
	void drawSprite(const byte *view, int column, int row, int sprite);
	/** Position in the view. Returns false if that is outside of it. */
	bool getViewPosition(int x, int y, int &column, int &row) const;
	/** Clear the map on both pages */
	void clearField();
	bool isFieldCovered() const;
	void drawMoons();
	void drawMoon(int column, int phase);
	void updateWind();
	void playPlaceTune();
	void animate();
	void startFlash(Flash flash);
	void showFlashFrame();

	void printText(const char *key);
	/** Print a text and go to the next line */
	void message(const char *key);
	/** Put the cursor where the next command is shown */
	void prompt();
	void move(int direction);
	/** Tells what is in the way. Lava and force fields hurt. */
	bool tryToEnter(int x, int y);
	void tellObstacle(int object);
	void burnParty(int tile);
	void askDirection(AnswerAction action);
	void handleDirection(const KeypressMessage &msg);
	/** Ask for a member. The name appears at the text position. */
	void askPlayer(AnswerAction action, bool canBeDead);
	void handlePlayer(const KeypressMessage &msg);
	void askLetter(AnswerAction action, const Common::String &letters, int effect);
	void handleLetter(const KeypressMessage &msg);
	/** Go on with an answer. Ends the turn if that asks for nothing else. */
	void answer(int answer);
	/** Quit and save */
	void saveGame();
	void answerExit(const KeypressMessage &msg);

	/** End the turn, or that of a member in a combat, and get ready for the next command */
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
	/** Shoot from a cell of the view (MON_shoot) */
	void monsterShoot(int column, int row);
	void hitByShot();

	// Combat, in towns_fight.cpp
	void attack(int direction);
	/** Start a combat with somebody in the world. Returns false if that can't be fought. */
	bool fight(Data::TownsMonster &monster, bool isAttacked);
	void drawArena();
	void drawFighter(int x, int y, int sprite);
	void handleBattleKey(const KeypressMessage &msg);
	void moveInBattle(int direction);
	void attackInBattle();
	void useWeapon(int direction);
	void loseWeapon();
	void addStep(BattleStepKind kind, int fighter = 0, int power = 0);
	void addExplosion(int fighter);
	/** Do the next step, or else let the next fighter act */
	void continueBattle();
	void nextFighter();
	void hitWithWeapon(int fighter, int weapon);
	void hitMonster(int fighter, int power);
	void printMonsterName(int fighter);
	void giveExperience();
	void moveFighter(int fighter);
	void monsterAttack(int target, bool isFromAfar);
	void poisonMember(int index);
	void stealFromMember(int index);
	void hurtMember(int index);
	void printMemberName(int index);
	/** Go back to the map */
	void leaveBattle(bool isWon);

	// Spells, in towns_spells.cpp
	void castBy(int index);
	void chooseSpellKind(int kind);
	void askSpell();
	void castSpell(int spell);
	void doSpell(int effect);
	void failSpell(const char *key);
	void shootSpell(int direction);
	/** Hit most of the monsters. A negative power kills them. */
	void hitMonsters(int power);
	void dispel(int monsterType);
	void teleport();
	void healMember(int index);
	void cureMember(int index);
	void resurrectMember(int index);
	void recallMember(int index);
	void openChestWithSpell();
	void stopTime(int index);
	void openOverview();
	void drawOverviewParty();
	void closeOverview(const KeypressMessage &msg);

	// Equipment and status, in towns_status.cpp
	void openStatusBox();
	void closeStatusBox();
	void chooseWeapon(int index);
	void chooseArmour(int index);
	void chooseItem(bool isArmour);
	void readyWeapon(int weapon);
	void wearArmour(int armour);
	/** Show some of what a member has, beginning with _nextItem */
	void showItems(bool isArmour);
	void openZtats(int index);
	void showZtatsPage();
	void showZtatsAttributes();
	void showZtatsInventory();
	void handleZtatsKey(const KeypressMessage &msg);
	/** Give a member what is in a chest (PTY_openChest) */
	void openChest(int index);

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

	/** Fight against one of the monsters that come up in the world */
	bool startFight(int spawn);
	/** Give all members alive as much magic as can be shown */
	void fillMagic();

	bool msgKeypress(const Graphics::Views::KeypressMessage &msg) override;
	bool tick() override;
};

} // namespace Views
} // namespace Ultima3
} // namespace Ultima

#endif
