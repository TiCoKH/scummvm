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

/** The titles, and Wizardry IV before the maze */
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

	/** Placed as the display driver does: 1 to 4 side by side */
	static int titlePictureColumn(int count, int index);

	enum {
		kTitleFirst = 2018,   ///< the lines of the title: 2018 to 2022
		kTitleLines = 5
	};

	/**
	 * Japanese Wizardry I: the title comes before the language question.
	 * @p lines is nullptr for the messages in use
	 */
	void setTitleText(const Common::String *lines, bool kana) {
		_titleLines = lines;
		_kanaTitle = kana;
	}

	Common::String titleText(uint id) const;

	/** @p slide is how many rows the creatures have slid down, 0 to 5 */
	void drawTitle(const TileImage *logo, const Common::Array<TileImage> &pictures, int slide);

	/** KANJIREA 14 */
	void drawWerdnaTitle(const Common::Array<TileImage> &pictures, int slide);

	enum BlockTitlePage {
		kBlockTitleCredits,
		kBlockTitleCopyright,
		kBlockTitleMakeDisks,
		kBlockTitlePages
	};

	/** KANJIREA 11, the PC-98's 36 */
	void drawBlockTitle(BlockTitlePage page, const TileImage &picture);

	/** The creatures of a title, slid down so many rows */
	void drawTitlePictures(TextWindow &main, const Common::Array<TileImage> &pictures, int slide);

	/** SHOPS 12: the welcome, and the menu in a window above it */
	void drawWerdnaWelcome(Menu &menu);

	/** SHOPS: save game to play (row 2, 503/504), save to (2, 505/506), move (10, 7 and 8) */
	void drawWerdnaQuestion(int row, uint firstMessage, uint lines);

	/** SHOPS 19: the question to save comes over an empty main window */
	void drawWerdnaBlank();

	/** SHOPS 2: each run of lines ends at a missing message */
	void drawWerdnaStory(const Common::Array<TileImage> &pictures, uint top, uint bottom);

	/** SHOPS 13: what shows while the level loads */
	void drawWerdnaEntering();
};

} // End of namespace Wizardry

#endif
