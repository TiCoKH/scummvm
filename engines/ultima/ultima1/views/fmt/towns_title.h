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

#ifndef ULTIMA_ULTIMA1_VIEWS_FMT_TOWNS_TITLE_H
#define ULTIMA_ULTIMA1_VIEWS_FMT_TOWNS_TITLE_H

#include "graphics/surface.h"
#include "ultima/ultima1/data/towns_roster.h"
#include "ultima/shared/fmt/towns_view.h"

namespace Ultima {
namespace Ultima1 {
namespace Views {

/**
 * Title of the FM Towns game, its main menu and the player selection
 */
class TownsTitle : public Shared::TownsView {
private:
	enum State {
		kStateNone,
		kStateText,			// Title as text
		kStatePicture,		// Title as pictures
		kStateMenu,
		kStateChosen,		// Shows the choice for a moment
		kStateNoPlayers,
		kStateSelect,
		kStateEmptySlot,
		kStateConfirm,
		kStateCanceled
	};
	enum MenuItem {
		kMenuReturn = 0,
		kMenuGenerate = 1,
		kMenuContinue = 2
	};

	State _state = kStateNone;
	uint32 _nextTime = 0;
	uint _pictureFrame = 0;
	Graphics::Surface _animation[3];

	Shared::TextBox *_titleBox = nullptr;
	Shared::TextBox *_menuBox = nullptr;
	Shared::TextBox *_selectBox = nullptr;
	int _selection = 0;		// Menu item or character that was chosen
	bool _startWithMenu = false;
	Data::TownsRoster _roster;

	void showText();
	void showPicture();
	void drawImage(const Graphics::Surface &image, int x, int y);
	void drawAnimation();

	void openMenu();
	void chooseMenuItem();
	void runMenuItem();

	void openSelection();
	void listPlayers();
	void choosePlayer();
	void cancelSelection();
	void closeSelection();

protected:
	void start() override;
	void freeResources() override;

public:
	TownsTitle();
	~TownsTitle() override;

	bool msgFocus(const Graphics::Views::FocusMessage &msg) override;
	bool msgKeypress(const Graphics::Views::KeypressMessage &msg) override;
	bool tick() override;
};

} // namespace Views
} // namespace Ultima1
} // namespace Ultima

#endif
