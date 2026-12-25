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

#ifndef ULTIMA_ULTIMA1_VIEWS_FMT_TOWNS_OVERWORLD_H
#define ULTIMA_ULTIMA1_VIEWS_FMT_TOWNS_OVERWORLD_H

#include "common/array.h"
#include "common/str-array.h"
#include "ultima/ultima1/data/towns_dungeon.h"
#include "ultima/ultima1/data/towns_location.h"
#include "ultima/ultima1/data/towns_shop.h"
#include "ultima/ultima1/data/towns_world.h"
#include "ultima/ultima1/gfx/fmt/towns_dungeon_view.h"
#include "ultima/ultima1/gfx/fmt/towns_tiles.h"
#include "ultima/ultima1/views/fmt/towns_game_view.h"

namespace Ultima {
namespace Ultima1 {
namespace Views {

/**
 * Overworld of the FM Towns game, with its cities, castles and dungeons.
 * So far the player can only travel, walk around, trade, talk to the kings,
 * visit landmarks, ready equipment, cast spells, fight, steal, drop things,
 * yell and explore the dungeons.
 */
class TownsOverworld : public TownsGameView {
private:
	enum State {
		kStateNone,
		kStateWalk,
		kStateAskSave,
		kStateWaitKey,		// With a text in the info box
		kStateNotice,		// Waits for a key, with a box over the attributes
		kStateLandmark,		// Waits for a key, with a box over the map
		kStateTradeKind,	// Buy or sell
		kStateTradeItem,
		kStateTradeAmount,
		kStateKingOffer,	// Pence or service
		kStatePubServed,	// Waits for a key
		kStatePubDrunk,		// Same
		kStateReadyKind,	// Weapon, armour or spell
		kStateReadyItem,
		kStateDropKind,		// Pence, weapon or armour
		kStateDropItem,
		kStateInventory,	// Waits for a key, with a box over the map
		kStateYell,
		kStateDirection,
		kStateSoundTest,	// Number of a tune or an effect
		kStatePrincess		// Waits for a key, with a box over the attributes
	};

	/** What a direction is asked for */
	enum DirectionUse {
		kUseAttack,
		kUseFire,
		kUseCast
	};

	/** Frame of an attack */
	struct Effect {
		int _x;
		int _y;
		int _sprite;
	};

	/** One kind of the things that the player can ready or drop */
	struct ReadyList {
		const char *_titleKey;
		const char *_nameKey;	// Format with the number of the item
		int *_amounts;
		int _count;
		int *_ready;
		int _first;				// Item
	};

	/** Line of the inventory */
	struct InventoryLine {
		Common::String _nameKey;
		int _value;
		bool _ready;
	};

	static const int kViewTiles = 11;
	static const int kViewSize = kViewTiles * Gfx::TownsTiles::kTileSize;

	Data::TownsWorld _world;
	Data::TownsLocation _location;
	Data::TownsDungeon _dungeon;
	int _hitsReward = 0;		// For leaving the dungeon
	int _worldX = 0;			// Where the player entered the location
	int _worldY = 0;
	Gfx::TownsTiles _tiles;
	Gfx::TownsDungeonView _dungeonView;
	Common::Array<byte> _viewPixels;
	State _state = kStateNone;
	uint32 _nextFrameTime = 0;
	uint _frame = 0;
	uint _idleFrames = 0;
	int _foodCounter = 1;
	bool _facingWest = false;	// Only for vehicles

	Gfx::TextBox *_statusBox = nullptr;
	Gfx::TextBox *_attributeBox = nullptr;
	Gfx::TextBox *_messageBox = nullptr;
	Gfx::TextBox *_locationBox = nullptr;
	Gfx::TextBox *_noticeBox = nullptr;
	Gfx::TextBox *_levelBox = nullptr;	// Only in a dungeon

	Data::TownsShopType _shop = Data::TSHOP_NONE;
	bool _buying = false;
	bool _refused = false;		// The merchant does not want to trade
	Common::Array<int> _tradeItems;
	Common::String _amount;
	bool _droppingPence = false;	// What the amount is for
	bool _testingMusic = false;	// Same, in the sound test
	uint32 _shopNameTime = 0;	// When the rest of the name is shown
	int _alesDrunk = 0;
	bool _readyForTimeTravel = false;	// The princess still has to say so
	Common::StringArray _pages;	// Rumours still to be shown
	ReadyList _readyList = {};
	Common::Array<InventoryLine> _inventory;	// Still to be shown
	Common::String _word;		// To yell
	int _lastCastle = -1;		// That the player entered (0 to 7)
	DirectionUse _directionUse = kUseAttack;
	Common::Array<Effect> _effects;	// Still to be shown on the map

	static Data::TownsCharacter &player();
	int playerSprite() const;
	bool isOutdoors() const { return !_location.isActive() && !_dungeon.isActive(); }

	void drawStatusColumn();
	void drawStatusLabels();
	void drawResources();
	void drawAttributes();
	void drawMap();
	void drawTiles();
	/** Convert a position on the map to one in the view, if it is visible */
	static bool toView(int mapX, int mapY, int &x, int &y);
	void drawSpriteAt(int mapX, int mapY, int sprite);
	/** Sometimes switch to the other image, for a sprite that is visible */
	void animateSpriteAt(int mapX, int mapY, int sprite);
	void message(const char *key, uint16 color = 15);
	/** Show a message that only one of the languages has */
	void optionalMessage(const char *key);

	void animate();
	void pass();
	void move(int deltaX, int deltaY, const char *directionKey);
	void moveInLocation(int deltaX, int deltaY, const char *directionKey);
	void board();
	void useTimeMachine();
	void closeNotice();
	void leaveVehicle();
	void enterLocation();
	void returnToWorld();
	void rescuePrincess();
	/** Show a page with one text for each line */
	void showPrincessPage(const char *format);
	void closePrincessPage();
	void visitLandmark(Data::TownsLandmark landmark);
	/** Open a box with a raised edge over the map */
	void openMapBox(uint16 fontColor);
	/** Returns true if the landmark did something for the player */
	bool useLandmark(Data::TownsLandmark landmark);
	void closeLandmark();
	void showBlockingMonster(int x, int y);
	void movePeople();
	/** Take a random step. Returns true if the player is in the way. */
	bool wander(Data::TownsPerson &person);
	void entertain(Data::TownsPerson &person);
	void endTurn();
	void die();
	void findStartingPlace();
	void ready();
	void handleReadyKind(const KeypressMessage &msg);
	void listReadyItems();
	void handleReadyItem(const KeypressMessage &msg);
	void closeReadyList();
	void trade();
	void handleTradeKind(const KeypressMessage &msg);
	void handleTradeItem(const KeypressMessage &msg);
	void handleTradeAmount(const KeypressMessage &msg);
	/** Erase the last character that the player typed from the messages */
	void eraseTypedCharacter();
	/** Use the number that the player typed */
	void acceptAmount();
	void openTradeBox();
	/** End the trade without buying or selling anything */
	void cancelTrade();
	/** Leave an empty line in the messages, without the cursor */
	void skipMessageLine();
	void showShopName();
	/** Show the rest of a name that is too long for the box */
	void showShopName2();
	void listTradeItems();
	void finishTrade();
	void buyItem(int item);
	void askFoodAmount();
	void buyFood();
	void visitPub();
	void serveAle();
	void finishAle();
	void showRumour(int number);
	void showNextPage();
	void talkToKing();
	void handleKingOffer(const KeypressMessage &msg);
	void payKing();
	void giveQuest();
	void rewardQuest();
	void giveStrength();
	void giveGem();
	/** Wait for a key before the turn ends */
	void waitForKey();
	void enterDungeon();
	void leaveDungeon();
	void moveInDungeon(int deltaX, int deltaY);
	void climbLadder();
	void rewardExplorer();
	void hitMonster(Data::TownsMonster &monster, int damage);
	void killMonster(Data::TownsMonster &monster, const char *messageKey);
	void openCoffin();
	void unlock();
	void unlockChest();
	void unlockDoor();
	/** Take the coins out of an opened chest or coffin */
	void emptyContainer();
	void findCoins(int amount);
	void giveCoins(int amount);
	void cast();
	void castAhead(int deltaX, int deltaY);
	void pray();
	void castInDungeon(int spell);
	/** Returns false if the spell failed */
	bool useDungeonSpell(int spell);
	int getMagicPower();
	void printMonsterName(int type);
	void moveMonsters();
	void monsterAttack(int type);
	void stealWeapon();
	void drawDungeonStatus();
	void inform();
	void searchDungeon();
	void get();
	void steal();
	/** Returns true if the guards noticed it */
	bool isCaught();
	void findArmour();
	void findFood();
	void findWeapon();
	void drop();
	void handleDropKind(const KeypressMessage &msg);
	void handleDropItem(const KeypressMessage &msg);
	/** Use the number that the player typed */
	void dropPence();
	void offerInCastle(int pence);
	void offerInCity(int pence);
	void showInventory();
	void addInventoryLine(const Common::String &nameKey, int value, bool isReady = false);
	void listInventory(int row);
	void closeInventoryPage();
	void yell();
	void handleYellKey(const KeypressMessage &msg);
	void useWord(const Common::String &word);
	/** Repeat what a king asked for */
	void recallQuest();
	/** The original has words for testing. Returns false for any other word. */
	bool useDebugWord(const Common::String &word);
	void showDebugMode();
	/** Turn the music and the sound effects on or off */
	void makeNoise();
	void cycleSoundMode();
	/** The original can play any tune or effect as a test */
	void askSoundNumber(bool isMusic);
	void handleSoundTest(const KeypressMessage &msg);
	/** Use the number that the player typed */
	void playTestedSound();
	void attack();
	void askDirection(DirectionUse use);
	void handleDirection(const KeypressMessage &msg);
	void fire();
	/** Shoot or strike at the nearest target in a straight line */
	void strike(int deltaX, int deltaY, int range, int damage, int chance);
	void strikePerson(int deltaX, int deltaY, int range, int damage, int chance);
	void printPersonName(const Data::TownsPerson &person);
	void printEntityName(int tile);
	void moveWorldMonsters();
	void attackedByWorldMonster(const Data::TownsEntity &monster);
	void addEffect(int x, int y, int sprite);
	/** Step next to the player. Returns false if the way is blocked. */
	bool approach(Data::TownsPerson &person, bool vertical);
	bool stepPerson(Data::TownsPerson &person, int deltaX, int deltaY);
	bool isNextToPlayer(const Data::TownsPerson &person) const;
	void guardAttack();
	void askSave();
	void handleSaveKey(const KeypressMessage &msg);
	/** Save the character to the roster, or else show an error */
	bool saveCharacter();

protected:
	void start() override;
	void freeResources() override;

public:
	TownsOverworld();
	~TownsOverworld() override;

	bool msgKeypress(const KeypressMessage &msg) override;
	bool tick() override;
};

} // namespace Views
} // namespace Ultima1
} // namespace Ultima

#endif
