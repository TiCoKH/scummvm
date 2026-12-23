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
#ifndef GOLDBOX_SECRET_VIEWS_DIALOGS_SECRET_STORE_DIALOG_H
#define GOLDBOX_SECRET_VIEWS_DIALOGS_SECRET_STORE_DIALOG_H

#include "goldbox/classic/views/dialogs/store_dialog.h"

namespace Goldbox {
namespace Secret {
namespace Views {
namespace Dialogs {

/** ShopMainMenu: the script sets the price level, and a sale is announced. */
class SecretStoreDialog : public Classic::Views::Dialogs::StoreDialog {
public:
	SecretStoreDialog(const Common::String &name) : StoreDialog(name) {}

protected:
	uint32 itemPrice(const Data::Items::CharacterItem &item) const override;
	void onPurchased(const Data::ADnDCharacter &character,
		const Data::Items::CharacterItem &item) override;
};

} // namespace Dialogs
} // namespace Views
} // namespace Secret
} // namespace Goldbox

#endif // GOLDBOX_SECRET_VIEWS_DIALOGS_SECRET_STORE_DIALOG_H
