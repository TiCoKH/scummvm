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

#ifndef GOLDBOX_GEN2_VIEWS_ADD_CHARACTER_VIEW_H
#define GOLDBOX_GEN2_VIEWS_ADD_CHARACTER_VIEW_H

#include "goldbox/classic/views/add_character_view.h"
#include "goldbox/classic/views/dialogs/horizontal_menu.h"
#include "goldbox/core/menu_item.h"
#include "goldbox/gen2/gen2_party_rules.h"
#include "goldbox/gen2/gen2_saves.h"

namespace Goldbox {
namespace Gen2 {
namespace Views {

/**
 * AddCharacterMenu: "Add from where?" first, the game itself or an earlier
 * one, then the characters of that source, converted as they join.
 */
class AddCharacterView : public Classic::Views::AddCharacterView {
public:
	/** sources: the names of the games to add from, Exit comes after them. */
	AddCharacterView(const Common::StringArray &sources);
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

	/** LoadCharlist: the characters of a source that are not in the party. */
	virtual void listSource(int source, const Common::Path &dir,
		const Common::StringArray &party, Common::Array<ImportEntry> &entries) = 0;
	/** LoadChar: a listed file; nullptr and a message on failure. */
	virtual Data::ADnDCharacter *loadSourceFile(int source, const Common::Path &dir,
		const Common::String &file, Common::String &errorMessage) = 0;

private:
	void showSourceMenu();
	void pickSource(const MenuResultMessage &result);

	PartyJoinState _join;
	Common::String _message;  ///< a refusal on the bottom line, keys held
	uint _messageFrames = 0;

	Goldbox::MenuItemList _sourceItems;
	Classic::Views::Dialogs::HorizontalMenu *_sourceMenu = nullptr;
	Common::Array<ImportEntry> _entries;
	int _sourceCount;
	int _source = -1; ///< -1 while the source menu is up
};

} // namespace Views
} // namespace Gen2
} // namespace Goldbox

#endif // GOLDBOX_GEN2_VIEWS_ADD_CHARACTER_VIEW_H
