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
#ifndef GOLDBOX_SECRET_VIEWS_DIALOGS_SECRET_VAULT_DIALOG_H
#define GOLDBOX_SECRET_VIEWS_DIALOGS_SECRET_VAULT_DIALOG_H

#include "goldbox/classic/views/dialogs/treasure_dialog.h"

namespace Goldbox {
namespace Secret {
namespace Views {
namespace Dialogs {

/** PoolVault: the money and items the party leaves in the vault. */
class SecretVaultDialog : public Classic::Views::Dialogs::TreasureDialog {
public:
	SecretVaultDialog(const Common::String &name);

	/** Read the vault, then open it. */
	void beginSession(const Classic::LocationContext &caller,
		uint16 selectedCharId) override;
	void activate() override;

protected:
	void actionExit() override;
	bool hasDetectSpell() const override { return false; }
	/** Leaving writes the vault back. */
	void resetServiceChildren() override;

private:
	bool _open = false;
	bool _damaged = false;
};

} // namespace Dialogs
} // namespace Views
} // namespace Secret
} // namespace Goldbox

#endif // GOLDBOX_SECRET_VIEWS_DIALOGS_SECRET_VAULT_DIALOG_H
