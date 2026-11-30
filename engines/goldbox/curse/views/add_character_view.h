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

#ifndef GOLDBOX_CURSE_VIEWS_ADD_CHARACTER_VIEW_H
#define GOLDBOX_CURSE_VIEWS_ADD_CHARACTER_VIEW_H

#include "goldbox/classic/views/add_character_view.h"
#include "goldbox/classic/views/dialogs/horizontal_menu.h"
#include "goldbox/core/menu_item.h"
#include "goldbox/curse/curse_saves.h"
#include "goldbox/curse/data/curse_party_rules.h"

namespace Goldbox {
namespace Curse {
namespace Views {

/**
 * AddCharacterMenu: "Add from where?" (Curse, Pool or Hillsfar) first, then
 * the characters of that source, converted as they join.
 */
class AddCharacterView : public Classic::Views::AddCharacterView {
public:
	AddCharacterView();
	~AddCharacterView() override;

	bool msgFocus(const FocusMessage &msg) override;
	bool msgUnfocus(const UnfocusMessage &msg) override;
	bool msgKeypress(const KeypressMessage &msg) override;
	void handleMenuResult(const MenuResultMessage &result) override;
	void draw() override;
	void timeout() override;

protected:
	Data::ADnDCharacter *loadEntry(int index, const Common::String &name,
		Common::String &errorMessage) override;
	bool admitCharacter(const Data::ADnDCharacter &character) override;
	bool partyComplete() const override;

private:
	void showSourceMenu();
	void pickSource(const MenuResultMessage &result);

	PartyJoinState _join;
	Common::String _message;  ///< a refusal on the bottom line, keys held
	uint _messageFrames = 0;

	Goldbox::MenuItemList _sourceItems;
	Classic::Views::Dialogs::HorizontalMenu *_sourceMenu = nullptr;
	Common::Array<ImportEntry> _entries;
	int _source = -1; ///< ImportSource, -1 while the source menu is up
};

} // namespace Views
} // namespace Curse
} // namespace Goldbox

#endif // GOLDBOX_CURSE_VIEWS_ADD_CHARACTER_VIEW_H
