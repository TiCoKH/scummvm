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

#ifndef ULTIMA_ULTIMA3_VIEWS_FMT_TOWNS_TITLE_H
#define ULTIMA_ULTIMA3_VIEWS_FMT_TOWNS_TITLE_H

#include "common/array.h"
#include "ultima/ultima3/views/fmt/towns_game_view.h"

namespace Ultima {
namespace Ultima3 {
namespace Views {

/** Title of the FM Towns version (SCR_showTitle) with its menu */
class TownsTitle : public TownsGameView {
private:
	enum State {
		kStateNone,
		kStateText,			// Title as text
		kStateDissolve,		// The second picture replaces the top of the first
		kStateDragon,		// The dragon goes for the man
		kStateFlash,		// The name of the game flashes
		kStateEnd,			// Shows the finished picture for a moment
		kStateMenu,
		kStateChosen,		// Shows the choice for a moment
		kStateMessage
	};
	enum MenuItem {
		kMenuReturn = 0,
		kMenuOrganize = 1,
		kMenuJourney = 2
	};

	State _state = kStateNone;
	int _step = 0;			// Of the state
	uint32 _nextTime = 0;
	Common::Array<byte> _picture;	// Shown at the top
	Common::Array<byte> _newPicture;
	Common::Array<byte> _dragon;
	Common::Array<byte> _dragonEnd;
	Common::Array<byte> _man;
	Common::Array<byte> _name;

	Shared::TextBox *_titleBox = nullptr;
	Shared::TextBox *_menuBox = nullptr;
	int _selection = 0;

	void showText();
	void loadPicture(const char *name, Common::Array<byte> &pixels, int size);
	void startPictures();
	void drawImage(const byte *pixels, int x, int y, int width, int height);
	void setFlashColor(bool isBright);
	void enterState(State state, uint32 delay);
	/** Go on with the pictures. Returns the time until the next step. */
	uint32 showNextStep();
	void dissolve();
	void drawDragon();

	void openMenu();
	void chooseMenuItem();
	void runMenuItem();
	/** Start the game, if there is a party */
	void startJourney();
	/** Say what is missing, and go back to the menu */
	void refuse(const char *key);

protected:
	void start() override;
	void freeResources() override;

public:
	TownsTitle();
	~TownsTitle() override;

	bool msgKeypress(const Graphics::Views::KeypressMessage &msg) override;
	bool tick() override;
};

} // namespace Views
} // namespace Ultima3
} // namespace Ultima

#endif
