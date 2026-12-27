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

/** The maze: the view, camp, special squares and Wizardry V's meetings */
class MazeScreens : public Screens {
public:
	using Screens::Screens;
	explicit MazeScreens(const Screens &screens) : Screens(screens) {}

	void drawCampMenu(Menu &menu);

	/** @p chosen are the places already picked, front first */
	void drawReorder(const Common::Array<uint> &chosen, bool asking);

	/** @p arrow is 0 for none; @p markX, @p markY is IV's second marked square, or -1 */
	void drawMaze(const MazeLevel &level, const MazeState &state, bool windows, bool party,
		uint16 arrow = 0, int markX = -1, int markY = -1, bool *markSeen = nullptr);

	/** Wizardry IV: LIGHT, PROTECT and IDENTIFY under the line of commands */
	void drawWerdnaSpells(const MazeState &state);

	/** Wizardry V (RUNNER 63, 91, 92) */
	void drawBlockMaze(const BlockMaze &level, const BlockAreas &areas, const BlockMazeState &state,
		bool party, uint16 arrow = 0);

	/** Wizardry V (RUNNER 68): stairs and the like, two lines in a box */
	void drawBlockPassage(const Common::String &first, const Common::String &second);

	/** Wizardry V (REWARDS 19): a menu box under a title box */
	void drawBlockMenu(const Common::String &title, const Common::String &options, Menu &menu);

	/** Wizardry V (REWARDS 17, 32): SEARCHING. or PICKING., then dots */
	void drawBlockSearch(const Common::String &text, uint dots);

	/** Wizardry V (SPECIAL 2, 13, 14) */
	void drawBlockText(int rows, const Common::Array<BlockText::Line> &lines, bool prompt);
	/** SPECIAL 12: a special's picture where the fights show theirs, under the party */
	void drawBlockPicture(const TileImage &picture, bool party);
	/** ROLLER 1: SOMEONE APPROACHES */
	void drawMeetingApproach();
	/** ROLLER 1 */
	void drawMeeting(const Common::String &name, const Common::String &gang, const Common::String *rows,
		bool prompt, Menu *options);
	/** ROLLER 45, 46: WHO (#) WILL ^ ? for option @p option */
	void drawMeetingWho(int option);
	/** ROLLER 44: ends with ROLLER 46, or ROLLER 47 for @p yesNo */
	void drawMeetingList(const Common::Array<Common::String> &lines, const Common::String &question, bool yesNo);
	/** Wizardry V (SPECIAL 2, 21, 40, 42, 49) */
	void drawBlockAsk(const Common::Array<Common::String> &lines, const Common::String *typed, int top = 0);
	/** Wizardry V (SPECIAL 45, 47) */
	void drawBlockChoice(const Common::Array<Common::String> &lines, const Common::Array<Common::String> &options,
		uint32 chosen);

	/** Wizardry V (SHOPS 47) */
	void drawBlockEnding(const Common::Array<Common::String> &lines, const Common::String &prompt,
		const Common::Array<Common::String> &ask);
	/** Wizardry V (REWARDS 5): WHO (#) WILL ^ ? with @p action for '^' */
	void drawBlockWho(const Common::String &action);

	/** RUNNER 51: the ghost of Trebor has caught Werdna */
	void drawWerdnaCaught();

	/** UTILITIE 3, as a level loads */
	void drawWerdnaLoading(uint message, int row);

	/** SPECIALS 63-64: the three code numbers of an ending */
	void drawWerdnaCodes(const int64 codes[3]);

	void drawMazePopup(const Common::String &text, const Common::String &second = Common::String());

	/** The question for the delay of the lines of a fight, and what is typed */
	void drawDelay(const Common::String &typed);

	/** @p menu is nullptr while asking who */
	void drawInspect(const Common::Array<uint> &found, Menu *menu);

	/** SPECIALS 7: SEARCHING. and a dot for each pass over the room */
	void drawSearching(int dots);

	/** Returns the line the next page starts with; @p pressRow -1 is below the text */
	uint drawEventText(const Common::Array<Common::String> &lines, uint first,
		const TileImage *picture = nullptr, bool press = true, int pressRow = -1);

	void drawEventLine(const Common::String &line, const Common::String &second = Common::String());

	/** No line is typed if @p inputX is below zero */
	void drawEventPrompt(const Common::Array<Common::String> &lines, int y, int inputX = -1,
		const Common::String &input = Common::String());

	void drawElevator(int floors);

	/** RUNNER 73: Werdna's elevator, two buttons */
	void drawWerdnaElevator(char first, char second);

	/** A page of twelve, the chosen marked with '+' */
	void drawSummon(const Common::Array<uint> &chosen, uint page, uint pages, uint monsterCount);

	void drawMainText(const Common::Array<Common::String> &lines);

	void drawWerdnaLines(const Common::Array<Common::String> &lines, int height, bool press);

	/** SPECIALS 33 */
	void drawItemChoices(const Character &werdna, const Common::Array<uint> &slots, uint firstMessage);
};

} // End of namespace Wizardry

#endif
