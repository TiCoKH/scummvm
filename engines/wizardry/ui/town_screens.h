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

#ifndef WIZARDRY_UI_TOWN_SCREENS_H
#define WIZARDRY_UI_TOWN_SCREENS_H

#include "wizardry/game/battle.h"
#include "wizardry/game/block_battle.h"
#include "wizardry/game/block_text.h"
#include "wizardry/game/block_walk.h"
#include "wizardry/game/maze.h"
#include "wizardry/game/party.h"
#include "wizardry/game/shop.h"
#include "wizardry/game/werdna_battle.h"
#include "wizardry/gfx/tile_screen.h"
#include "wizardry/resources/messages.h"
#include "wizardry/ui/menu.h"

namespace Wizardry {

/**
 * Drawing of the castle and its places for Wizardry I, with the window
 * positions and message numbers of the original. These functions only
 * draw; they know nothing of the engine, keys or views.
 */
class TownScreens {
public:
	enum {
		kNobody = 0xffffffff
	};

private:
	TileScreen &_screen;
	const MessageFile &_messages;
	const Party &_party;
	const ItemList &_items;
	bool _japanese = false;
	bool _linesOf24 = false;
	bool _wizardry5 = false;
	const Common::String *_titleLines = nullptr;
	bool _kanaTitle = false;
	Dice *_dice = nullptr;

	TextWindow openWindow(int x, int y, int width, int height);
	void printLong(TextWindow &window, int64 value);
	void drawLettered(const Common::Array<uint> &rosterNumbers);
	/** Two columns of ten, lettered from A; an empty name is skipped */
	void drawLettered(const Common::Array<Common::String> &names);
	void printPartyLine(TextWindow &window, uint index);
	void drawSheetAttributesWizardry5(TextWindow &window, const Character &c);

	/** A window's top row, a row higher on 24 lines */
	int row24(int row) const { return _linesOf24 ? row - 1 : row; }

	/** Wizardry V's equipping messages are 2000 further on */
	uint equipMessageBase() const { return _wizardry5 ? 2000 : 0; }

public:
	TownScreens(TileScreen &screen, const MessageFile &messages, const Party &party, const ItemList &items) :
		_screen(screen), _messages(messages), _party(party), _items(items) {}

	/**
	 * Draw as Japanese Wizardry I does where it differs
	 * @param dice  For what that release leaves to chance in drawing
	 */
	void setJapanese(bool japanese, Dice *dice = nullptr) {
		_japanese = japanese;
		_dice = dice;
	}
	bool isJapanese() const { return _japanese; }

	/**
	 * Wizardry IV with LINES.24 on the disk (global 2063): the party, the
	 * sheet and its windows and the title's lower window sit a row higher
	 */
	void setLinesOf24(bool on) { _linesOf24 = on; }

	/** Wizardry V's character sheet and spell books */
	void setWizardry5(bool on) { _wizardry5 = on; }

	/**
	 * What every place in town shows: the main window, the "CASTLE"
	 * heading and the party
	 */
	void drawBackground(bool withParty = true);

	/**
	 * The same for the camp in the maze, with its own heading
	 */
	void drawCampBackground(bool withParty = true);

	/** Wizardry IV: the camp's heading over the maze view, which stays */
	void drawCampHeading();
	void drawCampMenu(Menu &menu);

	/**
	 * Putting the party in a new order
	 * @param chosen  Places in the party already picked, front first
	 * @param asking  Whether the next place is being asked for
	 */
	void drawReorder(const Common::Array<uint> &chosen, bool asking);
	void drawParty();

	/**
	 * A framed window with one line centred in it, as the original
	 * opens them for short notices and for headings
	 */
	void drawPopup(const Common::String &text, int y);

	void drawEdgeMenu(Menu &menu);
	void drawEnteringMaze();

	// ---- the training grounds, which show neither heading nor party

	void drawTrainingBackground();
	void drawTrainingMenu(Menu &menu, const Common::String &options);

	/**
	 * Japanese Wizardry I: the grounds start with the name of a character
	 * to look after or to create
	 */
	void drawTrainingName(const Common::String &typed);
	void drawRoster();

	/**
	 * The line at the top with what is known of the character so far
	 */
	void drawCharacterHeader(const Character &c, int y = 0);
	void drawTrainingPrompt(const Common::String &text);
	void drawTrainingInput(const Common::String &text);

	/**
	 * A lettered list of names taken from consecutive messages
	 */
	void drawTrainingChoices(uint firstMessage, uint count);

	/**
	 * Sharing out the bonus points
	 * @param cursor    The attribute the pointer is at
	 * @param eligible  For each of the eight classes, whether it is open
	 * @param help      Whether to show the two lines on the keys to use
	 */
	void drawTrainingPoints(const int16 *attributes, int bonus, int cursor, const bool *eligible, bool help);

	/**
	 * A small window in the middle with one line, for things said in passing
	 */
	void drawNotice(const Common::String &text);

	void drawCastleMenu(Menu &menu);

	void drawTavernMenu(Menu &menu);
	/**
	 * @param available  Roster numbers behind the letters A, B, ...;
	 *                   kNobody leaves a gap
	 */
	void drawTavernAdd(const Common::Array<uint> &available);
	void drawTavernRemove();

	/**
	 * The tavern asking for the password of the character behind a letter
	 * @param typed  Number of marks to show for what was typed
	 */
	void drawTavernPassword(const Common::Array<uint> &available, uint letter, uint typed);

	void drawInnWho();
	void drawInnRooms(uint member);
	void drawInnResting(uint member);
	void drawInnNapping(uint member);
	void drawInnResult(const Common::Array<Common::String> &lines);

	// ---- editing a character in the training grounds

	void drawEditMenu(Menu &menu);

	/**
	 * A line in the main window
	 */
	void drawMainLine(int row, const Common::String &text, bool centered, int x = 0);

	/**
	 * The classes a character could change to, lettered by class
	 */
	void drawClassChoices(const bool *open);
	void drawNoClassOpen();

	// ---- the character sheet

	void drawSheet(const Character &c);
	void drawSheetMenu(uint message, Menu &menu);

	/**
	 * The small window over the sheet that asks for something
	 * @param lines  Centred lines from the top
	 * @param input  Printed after them, at the left; nullptr for none
	 */
	void drawSheetPopup(const Common::Array<Common::String> &lines, const Common::String *input);

	/**
	 * What the sheet says in that window, between asterisks
	 */
	void drawSheetNotice(const Common::String &text);

	/**
	 * Wizardry IV, CAMP 61: Werdna's eight item places at the left, the
	 * nineteen of the black box at the right, and how to use it
	 */
	void drawBlackBox(const Character &werdna, const WerdnaSaveGame &game);

	/**
	 * Wizardry IV, CAMP 60 and 25: the lines of a text from its first to
	 * the first missing message, in a window across the screen
	 */
	void drawTextPages(uint firstMessage, int y = 3, int height = 20);

	// ---- the maze

	/**
	 * The view, the line of commands above it and the party below
	 * @param windows  Whether the line of commands shows
	 * @param party    Whether the party shows
	 */
	/**
	 * @param arrow  Glyph of the arrow of a move, shown in the middle of
	 *               the view; 0 for none
	 */
	/**
	 * @param markX, markY  Wizardry IV: another square with a special's
	 *                      mark, or -1
	 * @param markSeen      Set to whether that mark was drawn
	 */
	void drawMaze(const MazeLevel &level, const MazeState &state, bool windows, bool party,
		uint16 arrow = 0, int markX = -1, int markY = -1, bool *markSeen = nullptr);

	/** Wizardry IV: LIGHT, PROTECT and IDENTIFY under the line of commands */
	void drawWerdnaSpells(const MazeState &state);

	/**
	 * Wizardry V (RUNNER 63, 91, 92): the view, the line of commands and
	 * what lasts a while, unless O)FF, and the party
	 */
	void drawBlockMaze(const BlockMaze &level, const BlockAreas &areas, const BlockMazeState &state,
		bool party, uint16 arrow = 0);

	/** Wizardry V (RUNNER 68): stairs and the like, two lines in a box */
	void drawBlockPassage(const Common::String &first, const Common::String &second);

	/** Wizardry V (REWARDS 19): a menu box under a title box */
	void drawBlockMenu(const Common::String &title, const Common::String &options, Menu &menu);

	/** Wizardry V (REWARDS 17, 32): SEARCHING. or PICKING., then dots */
	void drawBlockSearch(const Common::String &text, uint dots);

	/**
	 * Wizardry V (SPECIAL 2, 13, 14): a special's text in a window at
	 * the top, of @p rows lines; PRESS ~ under it when @p prompt
	 */
	void drawBlockText(int rows, const Common::Array<BlockText::Line> &lines, bool prompt);
	/** SPECIAL 12: a special's picture where the fights show theirs, under the party */
	void drawBlockPicture(const TileImage &picture, bool party);
	/** ROLLER 1: SOMEONE APPROACHES */
	void drawMeetingApproach();
	/**
	 * ROLLER 1: who is met at the top, and under it four lines said, with
	 * PRESS ~ under them when @p prompt, or the party's options
	 */
	void drawMeeting(const Common::String &name, const Common::String &gang, const Common::String *rows,
		bool prompt, Menu *options);
	/** ROLLER 45, 46: WHO (#) WILL ^ ? for option @p option */
	void drawMeetingWho(int option);
	/**
	 * ROLLER 44: window 304 with @p lines from row 1 on, and @p question
	 * over it: ROLLER 46 with ~ TO LEAVE, or ROLLER 47 for @p yesNo
	 */
	void drawMeetingList(const Common::Array<Common::String> &lines, const Common::String &question, bool yesNo);
	/**
	 * Wizardry V (SPECIAL 2, 21, 40, 42, 49): a question in a window from
	 * row @p top; the answer typed under it when @p typed is given
	 */
	void drawBlockAsk(const Common::Array<Common::String> &lines, const Common::String *typed, int top = 0);
	/**
	 * Wizardry V (SPECIAL 45, 47): the three lines of a choice at the top,
	 * the options lettered under them, a star on each chosen
	 */
	void drawBlockChoice(const Common::Array<Common::String> &lines, const Common::Array<Common::String> &options,
		uint32 chosen);

	/**
	 * Wizardry V (SHOPS 47): the ending's @p lines and @p prompt under
	 * them, with the question @p ask over them when it is not empty
	 */
	void drawBlockEnding(const Common::Array<Common::String> &lines, const Common::String &prompt,
		const Common::Array<Common::String> &ask);
	/** Wizardry V (REWARDS 5): WHO (#) WILL ^ ? with @p action for '^' */
	void drawBlockWho(const Common::String &action);

	/** RUNNER 51: the ghost of Trebor has caught Werdna */
	void drawWerdnaCaught();

	/**
	 * UTILITIE 3 as a level loads: one line in a box at the given row,
	 * over the empty main window
	 */
	void drawWerdnaLoading(uint message, int row);

	/** SPECIALS 63-64: the three code numbers of an ending */
	void drawWerdnaCodes(const int64 codes[3]);

	/**
	 * A box in the middle of the view with one line, or two
	 */
	void drawMazePopup(const Common::String &text, const Common::String &second = Common::String());

	// ---- fights

	/**
	 * The fight: the list of monsters, the window for what is told and
	 * asked, the picture of the first group, and the party
	 * @param picture  Picture of the monsters, or nullptr
	 */
	void drawBattle(const Battle &battle, const TileImage *picture);
	/** Wizardry V, COMBAT 1: the groups above, the messages below them */
	void drawBlockBattle(const BlockBattle &battle, const TileImage *picture);

	/**
	 * A fight of Wizardry IV: Werdna's groups and Werdna himself above,
	 * the pictures of up to four adventurers side by side, the adventurers
	 * below (CUTIL 49, 50, CINIT 19)
	 * @param ordersChosen  The adventurers' orders are shown; until then
	 *                      those able to act show question marks (CUTIL 39)
	 */
	void drawWerdnaBattle(const WerdnaBattle &battle, const Common::Array<TileImage> &pictures,
		bool ordersChosen);

	/**
	 * The window in which the fight is told, as it is, to print into
	 */
	TextWindow battleWindow();

	/**
	 * The items that can be used in a fight, numbered by their places in
	 * the pack; nothing if there are none
	 */
	void drawUsableItems(const Character &c, const Common::Array<uint> &slots);

	/**
	 * The known spells a typed name fits, lettered from A, each with the
	 * castings left of its level
	 */
	void drawSpellPick(const Character &c, const Common::Array<int> &spells,
		uint title = 1040, uint leave = 1041);

	/** The boons the gods offer for HAMAN or MAHAMAN, numbered from 1 */
	void drawBoons(const Common::Array<int> &boons);

	/** MALOR in camp: the steps chosen so far, and the menu of steps */
	void drawMalor(int east, int north, int up, Menu &menu);

	/** The question for the delay of the lines of a fight, and what is typed */
	void drawDelay(const Common::String &typed);

	/**
	 * A member's choices
	 * @param options  The '/'-separated list built for this member
	 */
	void drawBattleOptions(const Character &c, const Common::String &options, Menu &menu);

	// ---- treasure

	/**
	 * The window of the chest, as it is, to print into
	 */
	TextWindow chestWindow();
	void drawChest(Menu &menu);

	/**
	 * "Who will open?" and the like
	 * @param deed  Message with what is to be done
	 */
	void drawChestWho(uint deed);

	// ---- recovering a party

	void drawUtilities(Menu &menu);

	/**
	 * Change name: the characters lettered to choose from; then, with one
	 * chosen, the old name and the new one being typed; or what came of it
	 */
	void drawRename(const Common::Array<uint> &listed, const Character *chosen, const Common::String &typed,
		const Common::String &said);

	/**
	 * The characters a party left in the maze can be restarted with
	 * @param marks  Wizardry V: a mark for each, in place of its ')'
	 */
	void drawRestart(const Common::Array<uint> &out, const Common::String &marks = Common::String());

	/**
	 * Move characters: lines of explanation, and a list lettered from A,
	 * in one column, or in two of ten when the entries are short. A
	 * marked entry shows a '*' after its letter.
	 */
	void drawMoveCharacters(const Common::Array<Common::String> &prompt,
		const Common::Array<Common::String> &listed, const Common::Array<bool> &marked);
	/** Wizardry V (GAMEUTIL 2): the warning before characters are moved */
	void drawMoveWarning();

	/**
	 * The search of a room for those lying there
	 * @param found     Roster numbers, kNobody where one was picked up
	 * @param menu      The menu below, or nullptr while asking who; for
	 *                  Wizardry V, also when no one was found
	 */
	void drawInspect(const Common::Array<uint> &found, Menu *menu);

	/**
	 * Lines centred in a window in the middle, with the prompt to go on
	 * below them; for what KANDI and DUMAPIC tell
	 */
	void drawReport(const Common::Array<Common::String> &lines);

	/**
	 * KANDI asking for a name
	 */
	void drawKandiName(const Common::String &typed);

	// ---- the title

	enum {
		kTitlePictureRow = 9,     ///< row of the main window's inside where the creatures stand
		kTitlePictureRows = 5     ///< their height; they slide down out of these rows
	};

	/**
	 * Column of the main window's inside where a creature of the title
	 * stands, as the display driver places them: 1 to 4 side by side
	 */
	static int titlePictureColumn(int count, int index);

	/**
	 * The title screen of IBM-PC Wizardry I to III: the main window with
	 * the logo and a welcome, the creatures, and a window below with the
	 * choices.
	 * @param logo      The title picture, or nullptr
	 * @param pictures  The creatures shown, none to four
	 * @param slide     How many rows they have slid down, 0 to 5
	 */
	enum {
		kTitleFirst = 2018,   ///< the lines of the title: 2018 to 2022
		kTitleLines = 5
	};

	/**
	 * The title's lines as the release has them where they differ from the
	 * messages in use: Japanese Wizardry I reads them from its ASCII text
	 * before it asks for a language, and there they are in kana
	 * @param lines  kTitleLines lines, or nullptr for the messages in use
	 * @param kana   Show the kana; otherwise English stands in for it
	 */
	void setTitleText(const Common::String *lines, bool kana) {
		_titleLines = lines;
		_kanaTitle = kana;
	}

	/** A line of the title, as setTitleText() says */
	Common::String titleText(uint id) const;

	void drawTitle(const TileImage *logo, const Common::Array<TileImage> &pictures, int slide);

	/**
	 * The title screen of IBM-PC Wizardry IV (KANJIREA 14): the credits
	 * where the logo was, adventurers in place of the creatures, and the
	 * choices a row higher
	 */
	void drawWerdnaTitle(const Common::Array<TileImage> &pictures, int slide);

	enum BlockTitlePage {
		kBlockTitleCredits,
		kBlockTitleCopyright,
		kBlockTitleMakeDisks,
		kBlockTitlePages
	};

	/**
	 * The title of Wizardry V (KANJIREA 11, the PC-98's 36): the name, one
	 * page of text under it and the picture
	 */
	void drawBlockTitle(BlockTitlePage page, const TileImage &picture);

	/** The creatures of a title, slid down so many rows */
	void drawTitlePictures(TextWindow &main, const Common::Array<TileImage> &pictures, int slide);

	// ---- Wizardry IV before the maze

	/** SHOPS 12: the welcome, and the menu in a window above it */
	void drawWerdnaWelcome(Menu &menu);

	/**
	 * A question of SHOPS in a window across the screen: which save game
	 * to play (row 2, 503/504), to save to (row 2, 505/506), to move
	 * (row 10, 7 and 8)
	 */
	void drawWerdnaQuestion(int row, uint firstMessage, uint lines);

	/** SHOPS 19: the question to save comes over an empty main window */
	void drawWerdnaBlank();

	/**
	 * SHOPS 2: lines from the top and up to the bottom, each run up to a
	 * missing message (0: none), around pictures side by side in the
	 * middle. The story of a new game, and the nightmares of a dead Werdna.
	 */
	void drawWerdnaStory(const Common::Array<TileImage> &pictures, uint top, uint bottom);

	/** SHOPS 13: what shows while the level loads */
	void drawWerdnaEntering();

	// ---- special squares

	/**
	 * A page of an event's text in a window at the top, with the prompt
	 * to go on below it
	 * @param lines  All lines of the text
	 * @param first  The line the page starts with
	 * @param press  Without it, a key is asked for in the text itself
	 * @param pressRow  Where the prompt goes; -1: below the text
	 * @returns the line the next page starts with, or the number of lines
	 *          if this was the last page
	 */
	uint drawEventText(const Common::Array<Common::String> &lines, uint first,
		const TileImage *picture = nullptr, bool press = true, int pressRow = -1);

	/**
	 * One line in that window, and a second if it is not empty
	 */
	void drawEventLine(const Common::String &line, const Common::String &second = Common::String());

	/**
	 * Centred lines in a window from row @p y, and below them a line
	 * being typed, from column @p inputX; none if it is below zero
	 */
	void drawEventPrompt(const Common::Array<Common::String> &lines, int y, int inputX = -1,
		const Common::String &input = Common::String());

	/**
	 * The buttons of an elevator
	 * @param floors  How many there are, lettered from A
	 */
	void drawElevator(int floors);

	/** RUNNER 73: Werdna's elevator, two buttons */
	void drawWerdnaElevator(char first, char second);

	/**
	 * Wizardry IV: the monsters of a pentagram, a page of twelve lettered
	 * A to L, the chosen marked with '+'
	 */
	void drawSummon(const Common::Array<uint> &chosen, uint page, uint pages, uint monsterCount);

	/**
	 * The screen of a party that is no more, or of one that won: lines
	 * centred in the main window
	 */
	void drawMainText(const Common::Array<Common::String> &lines);

	/**
	 * Wizardry IV: centred lines in a window at the top, @p height high,
	 * and the prompt to go on under it if @p press
	 */
	void drawWerdnaLines(const Common::Array<Common::String> &lines, int height, bool press);

	/**
	 * SPECIALS 33: the items of the places listed, numbered from 1 under
	 * two lines from @p firstMessage
	 */
	void drawItemChoices(const Character &werdna, const Common::Array<uint> &slots, uint firstMessage);

	// ---- equipping

	/**
	 * The items of one kind to choose from
	 * @param kindIndex  Which of the six kinds, in the order asked
	 * @param slots      Their places in the pack
	 * @param prompt     Whether to ask which one
	 */
	void drawEquipChoices(const Character &c, int kindIndex, const Common::Array<uint> &slots, bool prompt);

	/**
	 * The notice that a cursed item has put itself on
	 */
	void drawEquipCursed();
	void drawInvokePower(const Character &c, uint slot);

	/** In the same window, what an invoked power has to say */
	void drawPowerText(const Common::Array<Common::String> &lines);

	// ---- the spell books

	void drawSpellBooks(const Character &c, Menu &menu);

	/**
	 * The spells the character knows, one column for each spell level
	 */
	void drawSpellList(const Character &c, bool mage);

	/**
	 * The window of the temple, as it is, to print into
	 */
	TextWindow templeWindow();
	/** @param menu  Wizardry V: its H)ELP/N)EXT PAGE/L)EAVE line in place of the question */
	void drawTempleChoose(const Common::Array<Common::String> &patients, bool menu = false);
	void drawTempleDonation(int64 amount);

	/**
	 * @param steps  How far the ritual has got: 1 "murmur" to 4 "invoke"
	 */
	void drawTempleRitual(uint steps);

	/**
	 * A line between asterisks in the temple, with a name put into it
	 */
	void drawTempleSay(uint message, const Common::String &name);

	/**
	 * The window of the trading post, as it is, to print into
	 */
	TextWindow shopWindow();
	void drawShopWho();
	void drawShopMenu(uint member, Menu &menu);

	/**
	 * The six catalogue lines for a member, with the gold left below
	 * @param menu  Receives the menu under the catalogue, unless it is nullptr
	 */
	void drawShopCatalog(uint member, const Shop &shop, Menu *menu);

	/** Wizardry V's price and kind after a catalogue name */
	void drawShopLineWizardry5(TextWindow &window, const Character &c, const Item &item, int line);

	/**
	 * The member's pack with the price of a service for each item
	 * @param prompt  Whether to ask which item
	 */
	void drawShopPack(uint member, const Shop &shop, Shop::Service service, bool prompt);

	/**
	 * A line in the trading post
	 * @param stars  Whether to put it between asterisks, as its notices are
	 */
	void drawShopLine(int row, const Common::String &text, bool centered, bool stars);
};

} // End of namespace Wizardry

#endif
