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
#ifndef WIZARDRY_UI_MAZE_SCREENS_H
#define WIZARDRY_UI_MAZE_SCREENS_H

#include "wizardry/game/block_text.h"
#include "wizardry/game/block_walk.h"
#include "wizardry/game/maze.h"
#include "wizardry/ui/screens.h"

namespace Wizardry {

/**
 * The maze: the view, camp, special squares and Wizardry V's meetings
 */
class MazeScreens : public Screens {
public:
	using Screens::Screens;
	explicit MazeScreens(const Screens &screens) : Screens(screens) {}

	void drawCampMenu(Menu &menu);

	/**
	 * Putting the party in a new order
	 * @param chosen  Places in the party already picked, front first
	 * @param asking  Whether the next place is being asked for
	 */
	void drawReorder(const Common::Array<uint> &chosen, bool asking);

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

	/** The question for the delay of the lines of a fight, and what is typed */
	void drawDelay(const Common::String &typed);

	/**
	 * The search of a room for those lying there
	 * @param found     Roster numbers, kNobody where one was picked up
	 * @param menu      The menu below, or nullptr while asking who; none
	 *                  is shown when no one was found
	 */
	void drawInspect(const Common::Array<uint> &found, Menu *menu);

	/** SPECIALS 7: SEARCHING. and a dot for each pass over the room */
	void drawSearching(int dots);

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
};

} // End of namespace Wizardry

#endif
