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
#include "common/rect.h"
#include "ultima/shared/fmt/towns_dungeon_view.h"
#include "ultima/ultima2/data/towns_dungeon.h"
#include "ultima/ultima2/data/towns_map.h"
#include "ultima/ultima2/data/towns_roster.h"
#include "ultima/ultima2/data/towns_world_state.h"
#include "ultima/ultima2/gfx/fmt/towns_overview.h"
#include "ultima/ultima2/gfx/fmt/towns_tiles.h"
#include "ultima/ultima2/views/fmt/towns_game_view.h"

namespace Ultima {
namespace Ultima2 {
namespace Views {

/** The worlds of the FM Towns version, with all that is in and between them */
class TownsOverworld : public TownsGameView {
private:
	typedef Graphics::Views::KeypressMessage KeypressMessage;
	typedef void (TownsOverworld::*Action)();

	enum State {
		kStateNone,
		kStateCommand,
		kStateYesNo,
		kStateMore,			// Waits for a key to go on with a text
		kStateNumber,
		kStateDirection,
		kStateArticle,		// Choosing something in a shop
		kStateReadyWeapon,
		kStateReadyArmour,
		kStateReadySpell,
		kStateYell,
		kStateOverview,		// Shows a small map
		kStateZtats,
		kStateCountdown,	// Before the rocket launches
		kStateFlying,		// A key can be pressed, but nothing waits for it
		kStateCoordinate,	// Typing the goal of the hyperdrive
		kStateHyperdrive,
		kStateAsleep,		// The turns pass without commands
		kStateDead,			// Waits for a key
		kStateVictory		// Before the ending
	};

	enum Flight {
		kFlightNone,
		kFlightPlane,
		kFlightSpace,
		kFlightOrbit		// Over the map of a planet, before landing
	};

	/** What a direction is asked for */
	enum DirectionUse {
		kUseAttack,
		kUseFire,
		kUseTransact,
		kUseOffer,
		kUseSteal,
		kUseUnlock
	};

	/** How the colors of the map change for a moment */
	enum Flash {
		kFlashNone,
		kFlashSpell,
		kFlashVictory,		// The one of a spell, three times
		kFlashGate
	};

	enum ValuePage {
		kPageAttributes = 0,
		kPageCommands = 1,
		kPageMagic = 2,
		kPageCount = 3
	};

	enum ZtatsPage {
		kZtatsAttributes = 0,
		kZtatsInventory = 1,
		kZtatsWeapons = 2,
		kZtatsArmour = 3,
		kZtatsSpells = 4,
		kZtatsItems = 5,
		kZtatsPageCount = 6
	};

	/** Frame of a shot or a hit. The position is the one in the view. */
	struct Effect {
		int _x;
		int _y;
		int _sprite;
	};

	static const int kViewTiles = 11;
	static const int kViewCenter = kViewTiles / 2;
	static const int kHealTurns = 16;
	static const int kMaxItems = 99;
	static const int kStars = 32;
	static const int kCoordinates = 3;
	static const int kViewSize = kViewTiles * Gfx::TownsTiles::kTileSize;

	Data::TownsMap _map;
	Data::TownsDungeon _dungeon;
	Gfx::TownsTiles _tiles;
	Shared::TownsDungeonView _dungeonView;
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
	int _light = 0;				// Of a torch or spell in a dungeon
	int _lastVehicle = 0;		// The one that the player got off
	uint32 _wakeTime = 0;		// When the next turn of a sleeping player begins
	Common::Array<Effect> _effects;	// Still to be shown on the map
	Flash _flash = kFlashNone;
	int _flashFrame = 0;

	Flight _flight = kFlightNone;
	uint32 _nextStepTime = 0;	// Of a flight, its countdown or the victory
	int _countdown = 0;
	Common::Point _planeStep;	// Direction of the plane
	int _orbitSteps = 0;
	bool _isAtPlanet = false;	// The rocket can land
	int _coordinates[kCoordinates] = {};
	int _coordinate = 0;		// The one that is typed
	int _hyperdriveStep = 0;
	Common::Point _stars[kStars];	// In the view

	Action _nextAction = nullptr;	// After a key, a number or Yes
	Action _noAction = nullptr;
	int _maxDigits = 0;
	int _number = 0;			// Was typed, 0 if canceled
	int _creditsPage = 0;
	int _healCounter = kHealTurns;
	bool _isAlarmed = false;	// The player was seen stealing
	int _offerDialog = 0;		// Person who gets the gold

	Gfx::TownsOverview _overview;
	Common::Point _overviewPos;		// On the screen
	Common::Point _overviewPlayer;	// In cells of the map
	int _overviewCell = 0;		// Size in pixels
	int _ztatsPage = kZtatsAttributes;
	int _ztatsItem = 0;			// The next one to show
	int _cheatPage = 0;

	Data::TownsShopType _shop = Data::TSHOP_NONE;
	int _article = 0;			// From 1. For the oracle, the text to show.
	int _price = 0;

	Shared::TextBox *_statusBox = nullptr;
	Shared::TextBox *_valueBox = nullptr;
	Shared::TextBox *_messageBox = nullptr;
	Shared::TextBox *_deathBox = nullptr;
	Shared::TextBox *_ztatsBox = nullptr;
	Shared::TextBox *_headingBox = nullptr;	// These two only in a dungeon
	Shared::TextBox *_levelBox = nullptr;

	static Data::TownsCharacter &player();
	static Data::TownsWorldState &worlds();
	int playerSprite() const;
	/** Number of the current world or place for TownsWorldState */
	int mapNumber() const;

	void drawLabels();
	void drawStatus();
	void drawStatusValues();
	void drawPlayerImage();
	/** Show the attributes or a list of the commands or spells */
	void openValuePage(int page);
	void drawValues();
	void drawPosition();
	void drawMap();
	void drawTiles();
	/** Draw everything that a turn can change */
	void redrawAll();
	void animate();
	void startFlash(Flash flash);
	void showFlashFrame();

	/** Print without starting a new line. The key can be nullptr. */
	void printText(const char *key);
	void message(const char *key);
	/** Message in the color of what people say */
	void say(const char *key);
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
	void exitToTitle();

	// Questions. The turn ends after the action, unless that asks again.
	void askYesNo(Action yesAction, Action noAction);
	void handleYesNoKey(const KeypressMessage &msg);
	void waitForKey(Action nextAction);
	void askNumber(int maxDigits, Action nextAction);
	void handleNumberKey(const KeypressMessage &msg);
	void runAction(Action action);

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
	/** Enter a world without its tune */
	bool loadWorld(int world);
	void playWorldTune(int world);
	/** Go back from a place or dungeon. Returns false if that fails. */
	bool returnToWorld();
	/** Give the monsters of the current map their pictures and hits */
	void prepareMonsters();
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
	void alarmMonsters();
	/** Minax flees after each hit */
	void moveMinax(Data::TownsMonster &minax);
	void minaxAttack(const Data::TownsMonster &minax);
	void win();
	void giveReward(int type);
	void removeMonster(Data::TownsMonster &monster, int object = Data::TOBJECT_NONE);
	void addGold(int amount);
	static void addItems(int &count, int amount, int limit = kMaxItems);
	void addExperience(int amount);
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

	// Villages, townes and castles, in towns_places.cpp
	void enter();
	void enterPlace(const Data::TownsPlace &place);
	void leavePlace();
	void readSign(const Data::TownsSign &sign);
	void showCredits();
	void get();
	/** Weapon or armour that was found, or nothing */
	void takeEquipment(bool isWeapon);
	void unlock(int deltaX, int deltaY);
	void transact(int deltaX, int deltaY);
	void talk(const Data::TownsMonster &monster);
	void talkToKing();
	void offer(int deltaX, int deltaY);
	void giveOffer();
	void offerForAttribute();
	void askSteal();
	void steal(int deltaX, int deltaY);
	void failStealing();

	// Shops, in towns_trade.cpp
	static bool isCounter(int tile);
	bool payGold(int amount);
	int getPrice(int article);
	void openShop();
	void openArticles();
	void handleArticleKey(const KeypressMessage &msg);
	void offerArticle();
	void declineArticle();
	void buyArticle();
	void openPub();
	void buyDrink();
	void giveTip();
	void tellHint(int hint);
	void openOracle();
	void payOracle();
	void showOracleText();
	void openFoodShop();
	void buyFood();
	void openHorseShop();
	void buyHorse();
	void declineSale();

	// Towers and dungeons, in towns_underworld.cpp
	void enterDungeon(const Data::TownsPlace &place);
	void leaveDungeon();
	void closeDungeon();
	void drawDungeon();
	void drawDungeonStatus();
	void handleDungeonCommand(const KeypressMessage &msg);
	void turnInDungeon(int quarters, const char *key);
	void stepInDungeon();
	void useTrap();
	void climb(bool isUp);
	void igniteTorch();
	void getChest();
	void openSpellList();
	void handleSpellKey(const KeypressMessage &msg);

	void cast();
	void useSpell(int spell);
	void changeLevelBySpell(int delta);
	void passWall();
	/** Hit the monster in front of the player */
	void castAtMonster(int spell);

	void attackInDungeon();
	/** A negative damage always kills */
	void hitDungeonMonster(Shared::TownsEffect effect, int chance, int damage, int distance);
	void defeatDungeonMonster(Data::TownsDungeonSquare &square);
	void moveDungeonMonsters();
	void dungeonMonsterAttack(const Data::TownsDungeonSquare &square);
	void printDungeonMonster(int type);

	// Plane, rocket and space, in towns_flight.cpp
	void launch();
	void countDown();
	void takeOff();
	/** Wait for the next command while the flight goes on */
	void continueFlight();
	void updateFlight(uint32 now);
	void handleFlightCommand(const KeypressMessage &msg);
	void turnPlane(int deltaX, int deltaY, const char *directionKey);
	void moveInFlight();
	void land();
	void jump();

	void drawSpaceStatus();
	void setupStars();
	void moveStars(bool leavesTrails);
	void handleSpaceCommand(const KeypressMessage &msg);
	void finishSpaceCommand();
	void askCoordinate();
	void handleCoordinateKey(const KeypressMessage &msg);
	void updateHyperdrive();
	void finishHyperdrive();
	void hitSun();
	void enterOrbit();

	// The commands V, Y and Z, in towns_status.cpp
	void viewMap();
	void showLevel(const byte *tiles, const Common::Point &pos, Action nextAction);
	void openOverview(Action nextAction);
	void drawOverview();
	void handleOverviewKey(const KeypressMessage &msg);
	/** Clear the part of the screen that has the map */
	void clearField();
	/** True if something else is shown instead of the map */
	bool isFieldCovered() const;

	void openYell();
	void handleYellKey(const KeypressMessage &msg);
	void yellWord();
	/** These return false if the word has no effect */
	bool yellCheat(const Common::String &word);
	bool yellSoundWord(const Common::String &word);
	void askTune();
	void testTune();
	void askEffect();
	void testEffect();
	void printValue(const char *label, int value);
	void showPosition();
	void showNextLevel();
	void showNextDialog();

	void openZtats();
	void openZtatsPage(int page);
	void showZtatsAttributes();
	void showZtatsInventory();
	/** How many the player has of everything on the page, or nullptr */
	const int *getZtatsList(int &count) const;
	void showZtatsList();
	void handleZtatsKey(const KeypressMessage &msg);
	void closeZtats();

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
