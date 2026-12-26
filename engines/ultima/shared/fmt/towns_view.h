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

#ifndef ULTIMA_SHARED_FMT_TOWNS_VIEW_H
#define ULTIMA_SHARED_FMT_TOWNS_VIEW_H

#include "ultima/shared/engine/view.h"
#include "ultima/shared/fmt/text_box.h"
#include "ultima/shared/fmt/towns_sound.h"

namespace Ultima {
namespace Shared {

class FMTownsResources;
class TownsScreen;
class TownsSjisRasterizer;

/**
 * Base class for the views of the FM Towns games, with their texts, fonts
 * and the parts of the screen that are always there
 */
class TownsView : public View {
protected:
	// Results of handleListKey() other than an item
	static const int kListNone = -1;
	static const int kListCanceled = -2;

	/** Clockwise, also in the order of the winds */
	enum Direction {
		kNoDirection = -1,
		kNorth = 0,
		kEast = 1,
		kSouth = 2,
		kWest = 3
	};

	/** What can be typed with handleEntryKey(), and how. Without any it's a name or word. */
	enum EntryFlag {
		kEntryNumber = 1,
		kEntryNoZeroFirst = 2,
		kEntryEndsWhenFull = 4,
		kEntryLeftErases = 8,		// Like Backspace
		kEntryBeeps = 16,			// With a wrong key
		kEntryBeepsWhenEmpty = 32	// With nothing left to erase
	};

	enum EntryResult {
		kEntryOpen,
		kEntryDone,
		kEntryCanceled
	};

	FMTownsResources *_resources = nullptr;
	TownsSjisRasterizer *_rasterizer = nullptr;
	TextBox *_infoBox = nullptr;
	Common::String _entry;		// Text being typed

	/** Called on the first frame after getting the focus */
	virtual void start() = 0;
	virtual void freeResources();

	static TownsScreen &screen();
	static TownsSound &sound();
	/** Set up both pages, with the frame, the header and the info line */
	void openScreen();
	void present();

	TextBox *createBox(int x, int y, int width, int height, int columns,
		int rows, uint16 fontColor, uint16 borderColor, uint16 backColor);
	bool hasText(const char *key) const;
	void print(TextBox &box, const char *key);
	void printAt(TextBox &box, int column, int row, const char *key);
	void printNumber(TextBox &box, int value, int digits);
	void printName(TextBox &box, int column, int row, const Common::String &name);
	/** Draw the animated cursor at the text position */
	void drawCursor(TextBox &box);

	/** Add a character to the typed text and show it */
	void typeCharacter(TextBox &box, char c);
	/** Remove the last character of the typed text */
	void eraseCharacter(TextBox &box);
	void eraseCursor(TextBox &box);
	/** Type text, which stays in _entry when it's canceled */
	EntryResult handleEntryKey(TextBox &box, const Graphics::Views::KeypressMessage &msg,
		uint maxLength, int flags);
	/** The first word of the typed text */
	Common::String getFirstWord() const;

	/** Direction of an arrow key or the number pad. The letters are N, E, S and W. */
	static int getDirection(const Graphics::Views::KeypressMessage &msg, bool withLetters = false);
	static int getDeltaX(int direction);
	static int getDeltaY(int direction);

	static bool isYes(const Graphics::Views::KeypressMessage &msg);
	/** N or Esc */
	static bool isNo(const Graphics::Views::KeypressMessage &msg);

	/** Highlight the first item of a list, with one letter per item to choose it */
	void openList(TextBox &box, int column, int row, int width, const char *letters);
	/** Move through the list. Its highlight is removed when this ends. */
	int handleListKey(const Graphics::Views::KeypressMessage &msg);
	void closeList();

	void showInfo(const char *key);
	void clearInfo();
	/** Show a message in a ScummVM dialog */
	void showDialog(const Common::U32String &text);

public:
	TownsView(const Common::String &name);
	~TownsView() override;

	bool msgFocus(const Graphics::Views::FocusMessage &msg) override;
	bool msgUnfocus(const Graphics::Views::UnfocusMessage &msg) override;
	bool tick() override;
	void draw() override;

private:
	bool _startPending = false;

	TextBox *_listBox = nullptr;
	int _listColumn = 0;
	int _listRow = 0;
	int _listWidth = 0;
	Common::String _listLetters;
	int _listItem = 0;

	void highlightListItem();
};

} // namespace Shared
} // namespace Ultima

#endif
