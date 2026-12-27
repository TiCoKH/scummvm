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

#ifndef WIZARDRY_VIEWS_SAGA_TITLE_H
#define WIZARDRY_VIEWS_SAGA_TITLE_H

#include "common/array.h"
#include "wizardry/events.h"
#include "wizardry/resources/psx_picture.h"

namespace Wizardry {

/**
 * The title of the PlayStation Llylgamyn Saga (VIEW_RunTitleScreen,
 * 800152D0), shown at the machine's 640x480 in true colour. The logo fades
 * in and slides to the right, then the picture fades in beside it. PRESS
 * START BUTTON blinks until a key is pressed; then NEW GAME, LOAD and the
 * museums of monsters and items are chosen with the arrow keys. LOAD opens
 * the load dialog, and can only be chosen when there is a save. A museum
 * shows the counts of the newest save. A key during the opening skips it.
 */
class SagaTitle : public UIElement {
private:
	enum State {
		kFadeInLogo,
		kHoldLogo,
		kSlideLogo,
		kFadeInPicture,
		kPressStart,
		kMenu,
		kFadeOut
	};

	enum Choice {
		kNewGame,
		kLoad,
		kMonsterMuseumChoice,
		kItemMuseumChoice,
		kChoiceCount
	};

	Common::Array<PsxPicture> _pictures;
	State _state = kFadeInLogo;
	uint32 _stateStart = 0;
	Choice _choice = kNewGame;
	Choice _museumChoice = kNewGame;
	bool _canLoad = false;
	bool _hasMuseums = false;
	bool _resume = false;
	bool _failed = false;

	/** Frames of the machine, 60 a second, since the state began */
	uint frames() const;
	void setState(State state);
	bool available(Choice choice) const;
	/** Moves to the next choice up (-1) or down (1) that can be taken */
	void move(int delta);
	void drawPicture(uint index, int x, int y, uint brightness);
	void choose();
	void leave();

public:
	bool msgFocus(const FocusMessage &msg) override;
	bool msgUnfocus(const UnfocusMessage &msg) override;
	bool msgKeypress(const KeypressMessage &msg) override;
	bool msgMouseDown(const MouseDownMessage &msg) override;
	bool tick() override;
	void draw() override;
};

} // End of namespace Wizardry

#endif
