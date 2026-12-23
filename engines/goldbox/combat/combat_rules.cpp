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

#include "goldbox/combat/combat_rules.h"
#include "goldbox/combat/battlefield_map.h"
#include "goldbox/combat/combat_context.h"
#include "goldbox/combat/combat_state.h"
#include "goldbox/combat/tile_property_provider.h"
#include "goldbox/data/adnd_character.h"
#include "goldbox/data/effects/character_effects.h"
#include "goldbox/data/items/base_items.h"
#include "goldbox/data/items/character_item.h"
#include "goldbox/data/rules/rules_types.h"

namespace Goldbox {
namespace Combat {

bool CombatRules::canBackstab(CombatContext &ctx,
		const Data::ADnDCharacter &attacker,
		const Data::PlayerCharacter &target) const {
	(void)ctx;
	(void)target;
	if (attacker.levels[Data::C_THIEF] == 0)
		return false;

	// No armor or leather.
	const Data::Items::CharacterItem *armor =
		attacker.getEquippedItem(Data::Items::Slot::S_BODY_ARMOR);
	if (armor != nullptr && armor->typeIndex != 50)
		return false;

	const Data::Items::CharacterItem *weapon =
		attacker.getEquippedItem(Data::Items::Slot::S_MAIN_HAND);
	return weapon == nullptr || weapon->typeIndex == 7 ||
		weapon->typeIndex == 8 ||
		(weapon->typeIndex >= 35 && weapon->typeIndex <= 37);
}

int CombatRules::backstabFactor(const Data::ADnDCharacter &attacker) const {
	return attacker.levels[Data::C_THIEF] / 4 + 2;
}

bool CombatRules::stopsWhenTargetFalls(
		const Data::Items::CharacterItem &weapon) const {
	(void)weapon;
	return false;
}

bool CombatRules::canPickUpAgain(
		const Data::Items::CharacterItem &weapon) const {
	return (weapon.prop().missileType & 0x14) == 0x14 && weapon.effect3 != 0x89;
}

bool CombatRules::canReact(Data::PlayerCharacter &creature) const {
	const Data::Effects::CharacterEffects *effects = creature.getEffects();
	return !effects || (!effects->hasEffect(75) && !effects->hasEffect(74));
}

bool CombatRules::advances(const CombatContext &ctx,
		const Data::PlayerCharacter &actor) const {
	(void)ctx;
	return actor.combatState->moralFailure ||
		actor.classType != Data::C_MAGICUSER;
}

bool CombatRules::canAffordStep(CombatContext &ctx,
		Data::PlayerCharacter &actor, uint8 direction, uint8 tileId,
		uint16 cost) const {
	(void)direction;
	// A stinking cloud only with an effect that protects from it.
	const TilePropertyProvider *tiles = ctx.map.getTilePropertyProvider();
	if (tiles && tileId == tiles->stinkingCloudTile()) {
		const Data::Effects::CharacterEffects *effects = actor.getEffects();
		if (!effects || (!effects->hasEffect(0x20) && !effects->hasEffect(0x1E) &&
				!effects->hasEffect(0x6F) && !effects->hasEffect(0x7D)))
			return false;
	}
	return cost <= actor.combatState->movePoints;
}

uint8 CombatRules::weaponScore(const Data::ADnDCharacter &character,
		const Data::Items::CharacterItem &item) const {
	using namespace Data::Items;

	const ItemProperty &prop = item.prop();

	uint8 score = prop.dmgSmallMed.dices * prop.dmgSmallMed.sides;

	if (item.bonus > 0)
		score += (uint8)(item.bonus * 8);

	if (prop.dmgSmallMed.bonus > 0)
		score += (uint8)(prop.dmgSmallMed.bonus * 2);

	// Holy water scores 8 against undead.
	if (item.typeIndex == 0x55 && character.combatState &&
			character.combatState->target) {
		const Data::ADnDCharacter *target =
			dynamic_cast<const Data::ADnDCharacter *>(character.combatState->target);
		if (target && target->levelUndead > 0)
			score = 8;
	}

	if (prop.missileType & static_cast<uint8>(MissileFlag::MF_BOW))
		score += (uint8)((prop.range > 0 ? prop.range - 1 : 0) * 2);

	if (prop.hands < 2)
		score += 3;

	if (character.handsEquipped + prop.hands > 3)
		score = 0;

	// An aligned weapon: the second effect holds the alignment.
	if (item.effect3 == 0x84 && (item.effect2 & 3) != character.alignment)
		score = 0;

	if (item.effect2 == 0x53)
		score = 0;

	if (item.cursed)
		score = 0;

	return score;
}

CombatRules::MissileLook CombatRules::missileLook(uint8 itemType) const {
	switch (itemType) {
	case 9:  // Dart
	case 21: // Javelin
	case 28: // Quarrel
	case 31: // Spear
	case 73: // Arrow
		return { MissileLook::kPointed, 13, 10 };
	case 2:  // Hand axe
	case 7:  // Club
	case 20: // Hammer
		return { MissileLook::kTumbling, 16, 50 };
	case 85: // Holy water vial
	case 86: // Flask of oil
		return { MissileLook::kTumbling, 17, 50 };
	case 47: // Sling stone
		return { MissileLook::kTwoFrames, 21, 20 };
	default:
		return { MissileLook::kTwoFrames, 20, 20 };
	}
}

const CombatRules &CombatRules::standard() {
	static const CombatRules rules;
	return rules;
}

} // namespace Combat
} // namespace Goldbox
