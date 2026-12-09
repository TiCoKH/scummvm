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
#ifndef WIZARDRY_UI_TITLE_SCREENS_H
#define WIZARDRY_UI_TITLE_SCREENS_H

#include "wizardry/ui/screens.h"

namespace Wizardry {

/**
 * The titles, and Wizardry IV before the maze
 */
class TitleScreens : public Screens {
private:
	const Common::String *_titleLines = nullptr;
	bool _kanaTitle = false;

public:
	using Screens::Screens;
	explicit TitleScreens(const Screens &screens) : Screens(screens) {}

	enum {
		kTitlePictureRow = 9,     ///< row of the main window's inside where the creatures stand
		kTitlePictureRows = 5     ///< their height; they slide down out of these rows
	};

	/**
	 * Column of the main window's inside where a creature of the title
	 * stands, as the display driver places them: 1 to 4 side by side
	 */
	static int titlePictureColumn(int count, int index);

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

	/**
	 * The title screen of IBM-PC Wizardry I to III: the main window with
	 * the logo and a welcome, the creatures, and a window below with the
	 * choices.
	 * @param logo      The title picture, or nullptr
	 * @param pictures  The creatures shown, none to four
	 * @param slide     How many rows they have slid down, 0 to 5
	 */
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
};

} // End of namespace Wizardry

#endif
