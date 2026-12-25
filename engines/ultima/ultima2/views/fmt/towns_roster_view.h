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

#ifndef ULTIMA_ULTIMA2_VIEWS_FMT_TOWNS_ROSTER_VIEW_H
#define ULTIMA_ULTIMA2_VIEWS_FMT_TOWNS_ROSTER_VIEW_H

#include "ultima/ultima2/data/towns_roster.h"
#include "ultima/ultima2/data/towns_world_state.h"
#include "ultima/ultima2/views/fmt/towns_game_view.h"

namespace Ultima {
namespace Ultima2 {
namespace Views {

/**
 * Character generation of the FM Towns game, with the other functions for
 * the roster
 */
class TownsRosterView : public TownsGameView {
private:
	enum State {
		kStateNone,
		kStateMenu,
		kStateChosen,			// Shows the choice for a moment
		kStateWaitKey,
		kStateSlot,				// Entering the number of a character
		kStateAttribute,
		kStateChoice,			// Race, sex or class
		kStateName,
		kStateConfirmCreate,
		kStateTerminate,
		kStateConfirmTerminate
	};
	enum MenuItem {
		kMenuExamine = 0,
		kMenuCreate = 1,
		kMenuTerminate = 2,
		kMenuMain = 3,
		kMenuLook = 4
	};
	// Steps of the generation, starting with the six attributes
	enum Step {
		kStepIntelligence = 5,
		kStepRace = 6,
		kStepSex = 7,
		kStepClass = 8,
		kStepName = 9,
		kStepConfirm = 10
	};
	typedef void (TownsRosterView::*Action)();

	State _state = kStateNone;
	Action _nextAction = nullptr;	// After waiting for a key
	uint32 _nextTime = 0;
	uint32 _nextCursorTime = 0;
	int _menuItem = 0;

	Shared::TextBox *_box = nullptr;
	Shared::TextBox *_popup = nullptr;
	Data::TownsRoster _roster;
	int _slot = 0;
	bool _looking = false;			// The number is for looking at a character

	Data::TownsCharacter _character;	// Character being generated
	int _step = 0;
	int _points = 0;

	void openMenu();
	void runMenuItem();
	void clearPage();
	void waitForKey(Action nextAction);

	void examineRegister();
	void startLook();
	void showCharacter();
	void showValue(int row, const char *key, int value);

	void startEntry(int column, int row);
	void handleSlotKey(const Graphics::Views::KeypressMessage &msg);
	void enterSlot();

	void startCreate();
	void createCharacter();
	void openStep(int step);
	/** First step that is still missing, or kStepConfirm */
	int findMissingStep() const;
	int &attribute(int index);
	void drawAttribute(bool active);
	void handleAttributeKey(const Graphics::Views::KeypressMessage &msg);
	int &choice();
	void openChoice();
	void closeChoice();
	void handleChoiceKey(const Graphics::Views::KeypressMessage &msg);
	void handleNameKey(const Graphics::Views::KeypressMessage &msg);
	void finishCreate();

	void startTerminate();
	void selectTermination();
	void confirmTermination();
	void terminateCharacter();
	void showTerminatePrompt(const char *key);
	/** Replace a character and save, or else show an error and undo it */
	bool saveCharacter(const Data::TownsCharacter &character);

protected:
	void start() override;
	void freeResources() override;

public:
	TownsRosterView();
	~TownsRosterView() override;

	bool msgKeypress(const Graphics::Views::KeypressMessage &msg) override;
	bool tick() override;
};

} // namespace Views
} // namespace Ultima2
} // namespace Ultima

#endif
