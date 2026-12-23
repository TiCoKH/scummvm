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
#include "goldbox/secret/views/dialogs/secret_store_dialog.h"
#include "goldbox/classic/classic_engine.h"
#include "goldbox/data/adnd_character.h"
#include "goldbox/data/items/character_item.h"
#include "goldbox/ecl/ecl_memory.h"
#include "goldbox/ecl/game_config.h"
#include "goldbox/game_profile.h"
#include "goldbox/vm_interface.h"

namespace Goldbox {
namespace Secret {
namespace Views {
namespace Dialogs {

uint32 SecretStoreDialog::itemPrice(const Data::Items::CharacterItem &item) const {
	const ECL::AddressSpace *mem = Classic::g_engine->getEclMemory();
	if (!mem)
		return item.value;
	// A bit per level: 1 is a sixteenth of the value, 0x10 the value and
	// 0x80 eight times it.
	const uint8 level = mem->read8(Classic::g_engine->profile().gameConfig()
		.getVmGlobalLayout().field(kVmGlobalFieldShopPriceMultiplier).vmAddr);
	if (level == 0 || (level & (level - 1)) != 0)
		return item.value;
	return static_cast<uint32>(item.value) * level / 16;
}

void SecretStoreDialog::onPurchased(const Data::ADnDCharacter &character,
		const Data::Items::CharacterItem &item) {
	showMessage(Common::String::format(
		VmInterface::getString(item.stackSize > 0 ? "store.buys" : "store.buysone").c_str(),
		character.name.c_str(), item.getDisplayName().c_str()));
}

} // namespace Dialogs
} // namespace Views
} // namespace Secret
} // namespace Goldbox
