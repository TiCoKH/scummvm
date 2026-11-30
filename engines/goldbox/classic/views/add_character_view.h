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

#ifndef GOLDBOX_CLASSIC_VIEWS_ADD_CHARACTER_VIEW_H
#define GOLDBOX_CLASSIC_VIEWS_ADD_CHARACTER_VIEW_H

#include "common/path.h"
#include "goldbox/classic/views/view.h"
#include "goldbox/classic/views/dialogs/vertical_menu.h"

namespace Goldbox {

namespace Data {
class ADnDCharacter;
}

namespace Classic {
namespace Views {

class AddCharacterView : public View {
public:
	AddCharacterView();
	virtual ~AddCharacterView();

	bool msgFocus(const FocusMessage &msg) override;
	bool msgUnfocus(const UnfocusMessage &msg) override;
	void handleMenuResult(const MenuResultMessage &result) override;
	void draw() override;
	void timeout() override;
	void loadRosterList();

protected:
	Goldbox::MenuItemList *_rosterList;
	Dialogs::VerticalMenu *_rosterMenu;
	Common::Array<Common::String> _promptOptions;
	Common::Path _characterDataPath;

	Common::String formatFilename(const Common::String &name);
	void loadCharacter(int index);
	/** Show the roster list and give it the keys. */
	void showRosterMenu();

	/**
	 * Load the character of a roster line; nullptr and a message on failure.
	 * The game's own roster file by default.
	 */
	virtual Data::ADnDCharacter *loadEntry(int index,
		const Common::String &name, Common::String &errorMessage);
	/** Whether a loaded character may join; true by default. */
	virtual bool admitCharacter(const Data::ADnDCharacter &character);
	/** Whether the menu ends after a character joined. */
	virtual bool partyComplete() const;
};

} // namespace Views
} // namespace Classic
} // namespace Goldbox

#endif
