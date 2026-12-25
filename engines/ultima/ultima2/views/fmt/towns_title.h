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

#ifndef ULTIMA_ULTIMA2_VIEWS_FMT_TOWNS_TITLE_H
#define ULTIMA_ULTIMA2_VIEWS_FMT_TOWNS_TITLE_H

#include "graphics/surface.h"
#include "ultima/ultima2/views/fmt/towns_game_view.h"

namespace Ultima {
namespace Ultima2 {
namespace Views {

/**
 * Title of the FM Towns game, its main menu and the player selection
 */
class TownsTitle : public TownsGameView {
private:
	enum State {
		kStateNone,
		kStateText,			// Title as text
		kStatePicture,		// Title as pictures
		kStateMenu,
		kStateChosen,		// Shows the choice for a moment
		kStateMessage,		// Why there is nobody to play with
		kStateSelect,
		kStateEmptySlot,
		kStateConfirm,
		kStateSelected,
		kStateCanceled
	};
	enum MenuItem {
		kMenuReturn = 0,
		kMenuGenerate = 1,
		kMenuJourney = 2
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
	bool _pictureShown = false;

	void clearBackPage();
	void showText();
	void showPicture();
	void drawPicture();
	void drawImage(const Graphics::Surface &image, int x, int y);
	void drawAnimation();

	void openMenu();
	void chooseMenuItem();
	void runMenuItem();
	void showMessage(const char *key);

	void startJourney();
	void openSelection();
	void listPlayers();
	void selectWithArrows();
	void showPrompt(const char *key);
	void choosePlayer();
	void enterWorld();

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
} // namespace Ultima2
} // namespace Ultima

#endif
