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

#ifndef ULTIMA_ULTIMA3_VIEWS_FMT_TOWNS_REGISTER_H
#define ULTIMA_ULTIMA3_VIEWS_FMT_TOWNS_REGISTER_H

#include "ultima/ultima3/data/towns_party.h"
#include "ultima/ultima3/views/fmt/towns_game_view.h"

namespace Ultima {
namespace Ultima3 {
namespace Views {

/** Register of the characters and the party in the FM Towns version (CHAR_menu) */
class TownsRegister : public TownsGameView {
private:
	enum State {
		kStateNone,
		kStateMenu,
		kStateChosen,			// Shows the choice for a moment
		kStateWaitKey,
		kStateSlot,				// Entering the number of a character
		kStateName,
		kStateChoice,			// Sex, race or profession
		kStateAttribute,
		kStateConfirmCreate,
		kStateTerminate,
		kStateConfirmTerminate,
		kStateForm,
		kStateConfirmForm
	};
	enum MenuItem {
		kMenuExamine = 0,
		kMenuCreate = 1,
		kMenuForm = 2,
		kMenuDisperse = 3,
		kMenuTerminate = 4,
		kMenuMain = 5,
		kMenuLook = 6
	};
	enum Step {
		kStepName = 0,
		kStepSex = 1,
		kStepRace = 2,
		kStepProfession = 3,
		kStepStrength = 4,		// The first of the four attributes
		kStepWisdom = 7,
		kStepConfirm = 8
	};
	typedef void (TownsRegister::*Action)();

	State _state = kStateNone;
	Action _nextAction = nullptr;	// After waiting for a key
	uint32 _nextTime = 0;
	uint32 _nextCursorTime = 0;
	int _menuItem = 0;

	Shared::TextBox *_box = nullptr;
	Shared::TextBox *_popup = nullptr;
	int _slot = 0;
	bool _isLooking = false;		// The number is for looking at a character

	Data::TownsCharacter _character;	// Character being created
	int _step = 0;
	int _points = 0;

	int _slots[Data::TOWNS_PARTY_SIZE] = {};	// Party being formed
	int _slotCount = 0;

	Data::TownsParty &party() const;

	void openMenu();
	void runMenuItem();
	void clearPage();
	void printTitle(const char *key);
	void waitForKey(Action nextAction);

	void examineRegister();
	void startLook();
	void showCharacter();
	void showValue(int row, const char *key, int value, int digits);

	void startEntry(int column, int row);
	void handleSlotKey(const Graphics::Views::KeypressMessage &msg);
	void enterSlot();

	void startCreate();
	void createCharacter();
	void openStep(int step);
	/** First step that has to come before the attributes */
	int findMissingStep() const;
	void handleNameKey(const Graphics::Views::KeypressMessage &msg);
	int &choice();
	/** String key of what was chosen, or nullptr */
	const char *choiceKey();
	void openChoice();
	void closeChoice();
	void handleChoiceKey(const Graphics::Views::KeypressMessage &msg);
	int &attribute();
	void drawAttribute(bool isActive);
	void handleAttributeKey(const Graphics::Views::KeypressMessage &msg);
	void finishCreate();

	/** Print the names of all characters */
	void printNames();
	/** Let the player choose from the names */
	void openNames(State state);
	void showPrompt(const char *key);

	void startTerminate();
	void selectTermination();
	void confirmTermination();
	void terminateCharacter();

	void startForm();
	void selectMember();
	void addMember(int slot);
	void finishForm();
	void disperse();

protected:
	void start() override;
	void freeResources() override;

public:
	TownsRegister();
	~TownsRegister() override;

	bool msgKeypress(const Graphics::Views::KeypressMessage &msg) override;
	bool tick() override;
};

} // namespace Views
} // namespace Ultima3
} // namespace Ultima

#endif
