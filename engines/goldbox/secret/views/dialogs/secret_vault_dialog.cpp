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
#include "goldbox/secret/views/dialogs/secret_vault_dialog.h"
#include "common/textconsole.h"
#include "goldbox/engine.h"
#include "goldbox/runtime/treasure_pool.h"
#include "goldbox/secret/secret_vault.h"
#include "goldbox/vm_interface.h"

namespace Goldbox {
namespace Secret {
namespace Views {
namespace Dialogs {

using namespace Classic::Views::Dialogs;

namespace {

ShopBaseConfig vaultConfig() {
	ShopBaseConfig config;
	config.type = SHOP_VAULT;
	return config;
}

} // namespace

SecretVaultDialog::SecretVaultDialog(const Common::String &name) :
		TreasureDialog(name, vaultConfig()) {
}

void SecretVaultDialog::beginSession(const Classic::LocationContext &caller,
		uint16 selectedCharId) {
	Runtime::TreasurePool &pool = VmInterface::getTreasurePool();
	// A file that can't be read is not overwritten.
	_damaged = !loadVault(Goldbox::g_engine->resolveSavePath(), pool);
	if (_damaged)
		warning("The vault file is damaged");
	pool.setKeepsDrops(!_damaged);
	_open = true;
	TreasureDialog::beginSession(caller, selectedCharId);
}

void SecretVaultDialog::activate() {
	// No combat summary and no loot picture.
	ShopBaseDialog::activate();
}

void SecretVaultDialog::actionExit() {
	commitExit();
}

void SecretVaultDialog::resetServiceChildren() {
	if (_open) {
		_open = false;
		Runtime::TreasurePool &pool = VmInterface::getTreasurePool();
		if (!_damaged && !saveVault(Goldbox::g_engine->resolveSavePath(), pool))
			warning("Cannot write the vault file");
		pool.setKeepsDrops(false);
		pool.clear();
	}
	TreasureDialog::resetServiceChildren();
}

} // namespace Dialogs
} // namespace Views
} // namespace Secret
} // namespace Goldbox
