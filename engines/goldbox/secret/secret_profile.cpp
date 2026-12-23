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

#include "goldbox/secret/secret_profile.h"
#include "goldbox/data/items/character_item.h"
#include "goldbox/secret/data/secret_character.h"
#include "goldbox/secret/data/secret_rules_provider.h"
#include "goldbox/secret/data/secret_tile_props.h"
#include "goldbox/secret/secret_combat_rules.h"
#include "goldbox/secret/secret_effect_handler.h"
#include "goldbox/secret/secret_spells.h"

namespace Goldbox {
namespace Secret {

namespace {

// Item types with a plural ending of their own, and the silver fragment.
const uint8 kTypeDart = 5;
const uint8 kTypeQuarrel = 12;
const uint8 kTypeArrow = 30;
const uint8 kTypeScrollBundle = 73;
const uint8 kFragmentSilver = 93;

} // namespace

Data::ADnDCharacter *SecretProfile::createCharacter() const {
	return new SecretCharacter();
}

Data::Rules::RulesProvider &SecretProfile::rules() const {
	return SecretRulesProvider::instance();
}

const Combat::TilePropertyProvider &SecretProfile::tileProperties() const {
	return SecretTilePropertyProvider::instance();
}

const Combat::CombatRules &SecretProfile::combatRules() const {
	return SecretCombatRules::instance();
}

const Spells::SpellRules &SecretProfile::spellRules() const {
	return SecretSpellRules::instance();
}

Data::Effects::EffectHandlerBase *SecretProfile::createEffectHandler() const {
	return new SecretEffectHandler();
}

GameProfile::CreationFlow SecretProfile::creationFlow() const {
	static const int kRaceOrder[] = {
		Data::R_ELF, Data::R_HALF_ELF, Data::R_DWARF, Data::R_GNOME,
		Data::R_HALFLING, Data::R_HUMAN
	};
	CreationFlow flow;
	flow.selectOption = true;
	flow.askReroll = true;
	flow.pickPortrait = false;
	flow.askSave = true;
	flow.askOverwrite = true;
	flow.raceOrder = kRaceOrder;
	return flow;
}

bool SecretProfile::itemName(const Data::Items::CharacterItem &item,
		Common::String &name) const {
	const uint8 fragments[3] = { item.nameCode1, item.nameCode2, item.nameCode3 };
	const bool bundle = item.typeIndex == kTypeScrollBundle;
	const bool ammunition = item.typeIndex == kTypeArrow
		|| item.typeIndex == kTypeDart || item.typeIndex == kTypeQuarrel;

	// The fragments to show, a bit each; hidden has them the other way round.
	uint8 shown = 0;
	for (int i = 0; i < 3; ++i) {
		if (fragments[i] && !(item.hidden & (1 << (2 - i))))
			shown |= 1 << i;
	}

	name.clear();
	if (item.stackSize > 0 && !bundle)
		name = Common::String::format("%u ", item.stackSize);
	bool plural = item.stackSize < 2;
	for (int i = 2; i >= 0; --i) {
		const uint8 bit = 1 << i;
		if (!(shown & bit))
			continue;
		if (bundle && i == 1)
			name += Common::String::format("%u", item.stackSize);
		else
			name += item.getNameComponent(i);
		if (!plural && (shown == bit
				|| (i == 0 && (shown > 4 || bundle))
				|| (i == 1 && !(shown & 1))
				|| (i == 2 && ammunition && fragments[2] != kFragmentSilver))) {
			name += 's';
			plural = true;
		}
		name += ' ';
	}
	name.trim();
	return true;
}

} // namespace Secret
} // namespace Goldbox
