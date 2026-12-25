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

#ifndef ULTIMA_ULTIMA1_VIEWS_FMT_TOWNS_GAME_VIEW_H
#define ULTIMA_ULTIMA1_VIEWS_FMT_TOWNS_GAME_VIEW_H

#include "ultima/shared/engine/view.h"
#include "ultima/shared/fmt/text_box.h"
#include "ultima/shared/fmt/towns_sound.h"
#include "ultima/ultima1/towns_music.h"

namespace Ultima {

namespace Shared {
class FMTownsResources;
class TownsScreen;
class TownsSjisRasterizer;
}

namespace Ultima1 {
namespace Views {

using namespace Graphics::Views;

/**
 * Base class for the views of the FM Towns game (DARKNESS), with its texts,
 * fonts and the parts of the screen that are always there
 */
class TownsGameView : public Shared::View {
protected:
	// Results of handleListKey() other than an item
	static const int kListNone = -1;
	static const int kListCanceled = -2;

	Shared::FMTownsResources *_resources = nullptr;
	Shared::TownsSjisRasterizer *_rasterizer = nullptr;
	Shared::TextBox *_infoBox = nullptr;

	/** Called on the first frame after getting the focus */
	virtual void start() = 0;
	virtual void freeResources();

	Shared::TownsScreen &screen() const;
	Shared::TownsSound &sound() const;
	/** Set up both pages, with the frame, the header and the info line */
	void openScreen();
	void present();

	Shared::TextBox *createBox(int x, int y, int width, int height, int columns,
		int rows, uint16 fontColor, uint16 borderColor, uint16 backColor);
	bool hasText(const char *key) const;
	void print(Shared::TextBox &box, const char *key);
	void printAt(Shared::TextBox &box, int column, int row, const char *key);
	void printNumber(Shared::TextBox &box, int value, int digits);
	void printName(Shared::TextBox &box, int column, int row, const Common::String &name);
	/** Draw the animated cursor at the text position */
	void drawCursor(Shared::TextBox &box);

	/** Highlight the first item of a list, with one letter per item to choose it */
	void openList(Shared::TextBox &box, int column, int row, int width, const char *letters);
	/** Move through the list. Its highlight is removed when this ends. */
	int handleListKey(const KeypressMessage &msg);
	void closeList();

	void showInfo(const char *key);
	void clearInfo();
	/** Show a message in a ScummVM dialog */
	void showDialog(const Common::U32String &text);

public:
	TownsGameView(const Common::String &name);
	~TownsGameView() override;

	bool msgFocus(const FocusMessage &msg) override;
	bool msgUnfocus(const UnfocusMessage &msg) override;
	bool tick() override;
	void draw() override;

private:
	bool _startPending = false;

	Shared::TextBox *_listBox = nullptr;
	int _listColumn = 0;
	int _listRow = 0;
	int _listWidth = 0;
	Common::String _listLetters;
	int _listItem = 0;

	void highlightListItem();
};

} // namespace Views
} // namespace Ultima1
} // namespace Ultima

#endif
