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


#ifndef GOLDBOX_SECRET_VIEWS_MODIFY_CHARACTER_VIEW_H
#define GOLDBOX_SECRET_VIEWS_MODIFY_CHARACTER_VIEW_H

#include "goldbox/classic/views/dialogs/horizontal_menu.h"
#include "goldbox/classic/views/view.h"
#include "goldbox/core/menu_item.h"
#include "goldbox/data/player_character.h"

namespace Goldbox {
namespace Secret {

class SecretCharacter;

namespace Views {

namespace Dialogs {
class SecretCharacterProfile;
}

/**
 * ModifyCharacterMenu: Up and Down pick an ability, the name or the hit
 * points on the sheet; Add and Subtract change it.
 */
class ModifyCharacterView : public Classic::Views::View {
public:
	ModifyCharacterView();
	~ModifyCharacterView() override;

	bool msgFocus(const FocusMessage &msg) override;
	void draw() override;
	bool msgKeypress(const KeypressMessage &msg) override;
	void handleMenuResult(const MenuResultMessage &result) override;

private:
	SecretCharacter *_character = nullptr;
	Dialogs::SecretCharacterProfile *_sheet = nullptr;
	Classic::Views::Dialogs::HorizontalMenu *_menu = nullptr;
	Goldbox::MenuItemList _menuItems;
	int _field = 0;
	uint _cursor = 0;

	// The values on entry, for Exit.
	Data::AbilityScores _savedAbilities;
	Data::StatHP _savedHitPoints;
	Common::String _savedName;

	void selectField(int field);
	void changeField(int change);
	/** A key while the name is lit. */
	void editName(const KeypressMessage &msg);
	void finish(bool keep);
};

} // namespace Views
} // namespace Secret
} // namespace Goldbox

#endif // GOLDBOX_SECRET_VIEWS_MODIFY_CHARACTER_VIEW_H
