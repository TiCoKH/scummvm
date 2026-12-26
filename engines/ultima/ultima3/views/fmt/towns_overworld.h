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
#include "ultima/shared/fmt/towns_dungeon_view.h"
#include "ultima/ultima3/data/towns_battle.h"
#include "ultima/ultima3/data/towns_dungeon.h"
#include "ultima/ultima3/data/towns_map.h"
#include "ultima/ultima3/data/towns_party.h"
#include "ultima/ultima3/data/towns_world_state.h"
#include "ultima/ultima3/gfx/fmt/towns_tiles.h"
#include "ultima/ultima3/views/fmt/towns_game_view.h"

namespace Ultima {
namespace Ultima3 {
namespace Views {

/** Sosaria with its towns, castles and dungeons in the FM Towns version */
class TownsOverworld : public TownsGameView {
private:
	static const int kViewTiles = Data::TownsMap::kViewTiles;
	static const int kViewSize = kViewTiles * Gfx::TownsTiles::kTileSize;

	typedef Graphics::Views::KeypressMessage KeypressMessage;
	/**
	 * Gets the direction, or else the member, the position among the letters,
	 * the number, the length of the word in _entry, or 1 for yes
	 */
	typedef void (TownsOverworld::*AnswerAction)(int answer);

	enum State {
		kStateNone,
		kStateCommand,
		kStateConfirmExit,
		kStateDirection,
		kStatePlayer,
		kStateLetter,
		kStateNumber,
		kStateWord,
		kStateYesNo,
		kStateMore,				// Waits for a key before the next text
		kStateZtats,
		kStateOverview,			// Shows the whole map
		kStateScene,			// The end of Exodus goes on by itself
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
		kFlashGate,
		kFlashFade				// To black
	};

	/** Parts of the destruction of the castle of Exodus */
	enum Scene {
		kSceneWalk,
		kSceneLava,
		kSceneEnd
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
	static const int kEncounterStart = 80;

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
	int _maxDigits = 0;
	int _actor = 0;				// Member that does something or is shown
	int _receiver = 0;			// Member that gets something
	int _item = 0;				// What is chosen in a shop or handed over
	int _handKind = 0;
	bool _isArmour = false;		// Or else weapons
	bool _isSelling = false;
	bool _isClericSpell = false;
	int _spellPower = 0;
	int _wind = 0;				// 0 for none, or north, east, south, west
	int _windFrames = 0;		// Until it may change
	uint32 _nextFrameTime = 0;
	uint _frame = 0;
	Common::Array<Effect> _effects;	// Still to be shown on the map
	Flash _flash = kFlashNone;
	int _flashFrame = 0;
	bool _isDark = false;		// Nothing is shown instead of the map
	int _playerFlashes[Data::TOWNS_PARTY_SIZE] = {};	// Frames

	Data::TownsDungeon _dungeon;	// The position in Sosaria stays meanwhile
	Shared::TownsDungeonView _dungeonView;
	Common::Array<byte> _picture;	// Shown instead of the map, or empty
	int _light = 0;				// Turns
	int _encounterCounter = kEncounterStart;	// The lower, the sooner a monster comes
	bool _hasEntered = false;	// The dungeon, and had no turn there yet
	bool _isInEvent = false;	// Something that came up in a turn waited for an answer

	Data::TownsBattle _battle;
	Common::Array<BattleStep> _steps;
	int _fighter = 0;			// Whose turn it is
	int _enemy = 0;				// Slot of the monster in the world, not for dungeons
	bool _isAttacked = false;	// The monster started it
	int _killCount = 0;
	int _markFrame = 0;

	int _cardCount = 0;			// Cards that are in the statues of Exodus
	Scene _scene = kSceneWalk;
	int _sceneFrame = 0;
	int _lavaStep = 0;
	int _storyText = 0;			// Last text about the destruction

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
	bool isInWorld() const { return _map.place() == Data::TPLACE_NONE && !_dungeon.isActive(); }
	/** Not in Exodus */
	bool isInTown() const;
	bool isWaiting() const { return _state == kStateCommand && !_battle.isActive(); }
	/** What is there, a tile or a monster type */
	int getObject(int x, int y) const;

	void openPlayerBoxes();
	void closePlayerBoxes();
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
	void showWind();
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
	/** Ask for a number of 2 or 4 digits. It doesn't start with 0 if it has 4. */
	void askNumber(AnswerAction action, int digits);
	void handleNumber(const KeypressMessage &msg);
	void askWord(AnswerAction action);
	void handleWord(const KeypressMessage &msg);
	void askYesNo(AnswerAction action);
	void handleYesNo(const KeypressMessage &msg);
	void waitForKey(AnswerAction action);
	void handleMore(const KeypressMessage &msg);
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
	/** Load the map and the people of a place, or of Sosaria */
	bool changePlace(int place, int x, int y);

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
	/** Hurt all members (PTY_bombDamage) */
	void bombParty();

	// Combat, in towns_fight.cpp
	void attack(int direction);
	/** Start a combat with somebody in the world. Returns false if that can't be fought. */
	bool fight(Data::TownsMonster &monster, bool isAttacked);
	void startBattle(int type, Data::TownsArena arena, bool isFull);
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
	void openOverview(const char *key);
	/** The level of the dungeon (DNG_viewWhole) */
	void openDungeonMap(const char *key);
	void drawDungeonMapCell(int column, int row);
	void drawOverviewParty();
	void closeOverview(const KeypressMessage &msg);

	// Equipment and status, in towns_status.cpp
	void openStatusBox();
	void closeStatusBox();
	/** The exotic ones have to be found first */
	int getLastItem(bool isArmour) const;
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

	// Towns, castles and chests, in towns_places.cpp
	void enter();
	void leavePlace();
	void transactBy(int index);
	void transact(int direction);
	void talkToKing();
	/** Remove a chest where the party is. Returns false if there is none. */
	bool takeChest();
	void getChest(int index);
	void springTrap(int index);
	/** Whether a member is quick enough (PTY_checkDexterity) */
	bool checkSkill(int index);
	bool evadeTrap(int index);
	void stealChest(int index);
	void unlockBy(int index);
	void unlockDoor(int direction);
	void look(int direction);

	// Shops, in towns_shops.cpp. The customer is the _actor.
	void enterShop(int shop);
	bool pay(int amount) { return party().member(_actor).pay(amount); }
	/** Print a clue in another color */
	void printClue(const Common::String &key, uint16 color);
	void offerDrink(int);
	void buyDrink(int amount);
	void askForOffer(int);
	void makeOffer(int amount);
	void askSage(int);
	void hearSage(int);
	void buyHorse(int isWanted);
	void buyFood(int amount);
	void showHealings(int);
	void chooseHealing(int healing);
	void payHealing(int index);
	void healPatient(int index);
	void showArmsMenu();
	void chooseTrade(int trade);
	void openPriceList();
	void askForArms();
	void chooseArms(int position);
	void trade(int isWanted);
	/** Close the list and leave the shop */
	void leaveArmsShop();
	/** Text of the weapon shop or of the armour shop */
	Common::String getArmsKey(const char *name) const;
	int getArmsCount() const;
	int &getArms(Data::TownsCharacter &c) const;
	void showTools(int);
	void askForMoreTools(int);
	void chooseTool(int tool);
	void buyTools(int amount);

	// Dungeons, in towns_underworld.cpp
	bool enterDungeon(int place);
	/** Go back to Sosaria */
	void leaveDungeon();
	void closeDungeon();
	void drawDungeon();
	/** Direction and level, instead of the wind and the moons */
	void drawDungeonStatus();
	/** Returns false for commands that work as outdoors */
	bool handleDungeonKey(const KeypressMessage &msg);
	void turnInDungeon(int quarters, const char *key);
	void stepInDungeon();
	void climb(bool isUp);
	/** Go to a random place of another level, or of this one */
	void jumpToLevel(int level);
	void igniteTorch(int index);
	void endDungeonTurn();
	void tryEncounter();
	/** Do what is on the cell that the party came to */
	void doCellEvent();
	void showPicture(const char *fileName);
	void blowWind();
	void meetGremlins();
	void fallIntoPit();
	void answerFountain(int isWanted);
	void drink(int index);
	void readWriting();
	void hearTimeLord(int);
	void answerRod(int isWanted);
	void touchRod(int index);

	// Whirlpool, shrines, magic word and castle of Exodus, in towns_quest.cpp
	void enterWhirlpool();
	/** Come to Ambrosia, or back from there */
	void leaveWhirlpool(int);
	void startInAmbrosia(int);
	void visitShrine(int index);
	void welcomeToShrine(int);
	void askForOffering(int);
	void offerGold(int amount);
	void yellBy(int index);
	void yell(int length);
	/** Go to the other side of the Great Snake. Returns false if it isn't there. */
	bool passSnake();
	/** Find the card of a shrine */
	void searchCard();
	void insertCard(int direction);
	void chooseCard(int number);
	void shootFromFloor();
	void startDestruction();
	void walkToLight(int);
	void tellDestruction(int);
	void continueScene();

	// Other commands of the party, in towns_commands.cpp
	void handFrom(int index);
	void handTo(int index);
	void chooseHandKind(int kind);
	void handFood(int amount);
	void handGold(int amount);
	void chooseHandItem(int item);
	int &getHandItem(Data::TownsCharacter &c) const;
	void handItems(int amount);
	void joinGold(int index);
	void modifyOrder(int index);
	void exchangeWith(int index);
	void peerAtGem(int index);
	void changeVolume();
	void askOtherCommand(int index);
	void doOtherCommand(int length);
	void showLastHelp(int);
	void dig();
	void findExotics(int &owned);
	void showStaff(int);
	void pray();
	void bribe(int direction);

protected:
	void start() override;
	void freeResources() override;

public:
	TownsOverworld();
	~TownsOverworld() override;

	/**
	 * Go to a town, castle or dungeon, or to Sosaria with TPLACE_NONE.
	 * Returns false if there is no such place.
	 */
	bool goTo(int place, int x, int y);
	/** Go to another level of the dungeon. Returns false if there is none. */
	bool goToLevel(int level);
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
