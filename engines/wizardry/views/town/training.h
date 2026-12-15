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

#ifndef WIZARDRY_VIEWS_TOWN_TRAINING_H
#define WIZARDRY_VIEWS_TOWN_TRAINING_H

#include "wizardry/views/town/town_view.h"

namespace Wizardry {

class TownScreens;

namespace Town {

/**
 * The training grounds: making characters and listing the roster
 */
class TrainingView : public TownView {
private:
	enum State {
		kMenu,
		kRoster,          ///< the list, until RETURN
		kRosterFull,      ///< a notice, until RETURN
		kName,
		kNameInUse,       ///< a notice, until RETURN
		kPassword,
		kPasswordAgain,
		kRace,
		kAlignment,
		kPoints,          ///< sharing out the bonus points
		kClass,
		kKeep,            ///< keep this character, yes or no

		// Looking after a character that exists
		kEditChoose,      ///< which character, by letter
		kEditPassword,    ///< its password, if it has one
		kEditMenu,
		kEditDelete,      ///< sure, yes or no
		kEditClass,       ///< which class to change to
		kEditNoClass,     ///< a notice, until RETURN
		kEditNewPassword,
		kEditNewPasswordAgain,
		kEditPasswordResult,  ///< until RETURN
		kLegateNotice,    ///< Wizardry III: why there is no Rite of Passage, until RETURN
		kLegateRite,      ///< the ceremony, until RETURN
		kLegateAlignment, ///< the descendant's alignment

		// Japanese Wizardry I starts with a name instead of the menu
		kJapaneseName,      ///< the name of a character to look after or create
		kJapaneseCreate,    ///< create a character of that name, yes or no
		kJapanesePassword   ///< the password of the character named
	};

	State _state = kMenu;
	int _slot = 0;                    ///< place in the roster for the new character
	Character _draft;
	Common::String _input;            ///< what is being typed
	Common::String _password;
	uint _marks = 0;                  ///< marks shown for a password
	int16 _attributes[6];
	int _bonus = 0;
	int _cursor = 0;
	int _class = 0;

	Common::Array<uint> _listed;      ///< roster numbers behind the letters
	uint _letter = 0;
	uint _edited = 0;                 ///< roster number of the character looked after
	uint _marks2 = 0;                 ///< marks of the second password typed
	bool _passwordChanged = false;
	Common::Array<Common::String> _legateLines;
	uint _legateChoices = 0;          ///< Training::kLegateGood...

	Common::String _japaneseName;     ///< the name typed for a new character
	bool _pressShown = true;          ///< the roster's PRESS popup, which blinks

	/** Back to where the grounds start: the menu, or the name prompt */
	void goHome();

	/** ROLLER 14: the roster, its PRESS popup shown and hidden in turn */
	void showRoster();

	/** Japanese Wizardry I as the original: the name first, no menu */
	bool nameFirst() const;

	/** A text of the menu and of the making of a character */
	Common::String text(uint id) const;

	/** Attributes back at the race's starting values and a new bonus */
	void startPoints(int bonus);

	void startCreate();
	void startEdit();
	void startLegate();
	void openClasses(bool *open) const;

	/** Looking after a character, and legacies */
	void drawEditing(TownScreens &townScreens);
	/** The making of a character */
	void drawMaking(Screens &screens, TownScreens &townScreens);

	void typeInto(uint16 ascii, bool hidden);
	void adjust(int by);
	bool anyClassOpen() const;

	/** The keys of one state; true to redraw */
	bool chooseMenu(int result);
	bool chooseJapaneseName(uint16 ascii);
	bool chooseJapaneseCreate(uint16 ascii);
	bool chooseJapanesePassword(uint16 ascii);
	bool chooseName(uint16 ascii);
	bool choosePassword(uint16 ascii);
	bool choosePasswordAgain(uint16 ascii);
	bool chooseAlignment(uint16 ascii);
	bool choosePoints(uint16 ascii);
	bool chooseEditChoose(uint16 ascii);
	bool chooseEditPassword(uint16 ascii);
	bool chooseEditMenu(int result);
	bool chooseLegateRite(uint16 ascii);
	bool chooseLegateAlignment(uint16 ascii);
	bool chooseEditDelete(uint16 ascii);
	bool chooseEditClass(uint16 ascii);
	bool chooseEditNewPassword(uint16 ascii);
	bool chooseEditNewPasswordAgain(uint16 ascii);
	bool chooseKeep(uint16 ascii);

protected:
	void drawBackground(Screens &screens) override;
	void drawTown(Screens &screens) override;
	void choose(int result, uint16 ascii) override;

public:
	TrainingView() : TownView("Town.Training") {}

	bool msgFocus(const FocusMessage &msg) override;
	bool msgKeypress(const KeypressMessage &msg) override;

protected:
	void noticeDone() override;
	void timeout() override;
};

} // End of namespace Town
} // End of namespace Wizardry

#endif
