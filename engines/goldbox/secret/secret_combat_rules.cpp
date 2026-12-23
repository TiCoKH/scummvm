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

#include "goldbox/secret/secret_combat_rules.h"
#include "goldbox/combat/battlefield_map.h"
#include "goldbox/combat/combat_context.h"
#include "goldbox/combat/combat_globals.h"
#include "goldbox/combat/combat_params.h"
#include "goldbox/combat/combat_state.h"
#include "goldbox/combat/tile_property_provider.h"
#include "goldbox/data/effects/character_effects.h"
#include "goldbox/data/effects/effect_handler_base.h"
#include "goldbox/data/effects/effect_system.h"
#include "goldbox/data/items/base_items.h"
#include "goldbox/data/items/character_item.h"
#include "goldbox/data/rules/rules_types.h"
#include "goldbox/data/rules/saving_throw.h"
#include "goldbox/data/spells/spell.h"
#include "goldbox/ecl/ecl_memory.h"
#include "goldbox/secret/data/secret_character.h"
#include "goldbox/secret/secret_effects.h"
#include "goldbox/vm_interface.h"

namespace Goldbox {
namespace Secret {

using Data::Items::CharacterItem;
using Data::Items::Slot;

namespace {

const uint16 kAllyAttackedAddr = 0x7F33;

// Item types that matter to the fight.
const uint8 kTypeClub = 3;
const uint8 kTypeDagger = 4;
const uint8 kTypeFirstSword = 17;
const uint8 kTypeLastSword = 19;
const uint8 kTypeFirstSling = 28;
const uint8 kTypeLastSling = 29;
const uint8 kTypeOneTarget = 66;
const uint8 kTypeThrownAlways = 67;

const uint8 kSpentWeaponEffect = 23;
const uint8 kAlignedWeaponEffect = 0x84;
const uint8 kUnusableWeaponEffect = 83;

const uint8 kEffectRunsAway = 11;
const uint8 kEffectCough = 30;
const uint8 kEffectNoStink1 = 57;
const uint8 kEffectNoStink2 = 63;
const uint8 kEffectNoClouds = 99;

// Creatures this fast walk through a cloudkill cloud.
const uint8 kCloudkillMovement = 7;

} // namespace

SecretCombatRules::SecretCombatRules() {
	// Set 1 is what hides a creature from its attackers.
	_options.targetedSet = Data::Effects::ES_START_OF_COMBAT_ROUND;
	_options.targetingSet = kNoEffectSet;
	_options.turnStartSet = Data::Effects::ES_TURN_START_NO_SPELL;
	_options.turnToAttackerLimit = 2;
	_options.backstabArmorPenalty = 4;
	_options.firstMissileWeapon = kTypeFirstSling;
	_options.lastMissileWeapon = kTypeLastSling;
	_options.missilePerAttack = true;
	_options.effectsChangeDamage = true;
	_options.fallenAttackerStops = true;
	_options.quietRoundLimit = 15;
	_options.turnUndead = false;
	_options.aiBandages = true;
	_options.moraleEndsAiEffects = false;
	_options.movementUsesRateSet = false;
	_options.clampMovement = false;
	_options.cloudBlocksCasting = true;
	_options.loyalNpc = 0xB3;
}

bool SecretCombatRules::canBackstab(Combat::CombatContext &ctx,
		const Data::ADnDCharacter &attacker,
		const Data::PlayerCharacter &target) const {
	const SecretCharacter *thief = dynamic_cast<const SecretCharacter *>(&attacker);
	if (!thief)
		return false;
	if (!thief->levels[Data::C_THIEF] &&
			!(thief->oldClassLevels[Data::C_THIEF] && thief->earlierClassActive()))
		return false;

	const CharacterItem *weapon = attacker.getEquippedItem(Slot::S_MAIN_HAND);
	if (weapon) {
		const uint8 type = weapon->typeIndex;
		if (type != kTypeClub && type != kTypeDagger &&
				(type < kTypeFirstSword || type > kTypeLastSword))
			return false;
	}

	return (target.iconDimension & 0x7F) <= 1 &&
		ctx.getTargetRange(&attacker, &target) < 2;
}

int SecretCombatRules::backstabFactor(const Data::ADnDCharacter &attacker) const {
	int level = attacker.levels[Data::C_THIEF];
	const SecretCharacter *thief = dynamic_cast<const SecretCharacter *>(&attacker);
	if (thief && thief->earlierClassActive())
		level += thief->oldClassLevels[Data::C_THIEF];
	return (level - 1) / 4 + 2;
}

bool SecretCombatRules::stopsWhenTargetFalls(const CharacterItem &weapon) const {
	return weapon.typeIndex == kTypeOneTarget;
}

bool SecretCombatRules::canPickUpAgain(const CharacterItem &weapon) const {
	return ((weapon.prop().missileType & 0x14) == 0x14 ||
		weapon.typeIndex == kTypeThrownAlways) &&
		weapon.effect3 != kSpentWeaponEffect;
}

bool SecretCombatRules::canReact(Data::PlayerCharacter &creature) const {
	if (creature.combatState && creature.combatState->fleeing)
		return false;
	const Data::ADnDCharacter *adnd =
		dynamic_cast<const Data::ADnDCharacter *>(&creature);
	return !adnd || !adnd->hasRangedWeapon() || adnd->isEquippedRangedWeapon();
}

bool SecretCombatRules::advances(const Combat::CombatContext &ctx,
		const Data::PlayerCharacter &actor) const {
	// An ally that lost heart holds its place.
	if ((uint8)actor.npc >= 0x80 && actor.combatSide != Data::CS_ENEMY &&
			ctx.globals.handicapValue > (uint8)ctx.globals.moraleModifier +
				VmInterface::rollDice(1, 100))
		return false;

	// So does an unarmored mage.
	if (actor.combatState->moralFailure || actor.classType != Data::C_MAGICUSER)
		return true;
	const SecretCharacter *mage = dynamic_cast<const SecretCharacter *>(&actor);
	return mage && (mage->getEquippedItem(Slot::S_BODY_ARMOR) ||
		mage->earlierClassActive());
}

bool SecretCombatRules::canAffordStep(Combat::CombatContext &ctx,
		Data::PlayerCharacter &actor, uint8 direction, uint8 tileId,
		uint16 cost) const {
	(void)tileId;
	if (cost >= actor.combatState->movePoints)
		return false;
	if (actor.combatState->fleeing)
		return true;
	const Combat::TilePropertyProvider *tiles = ctx.map.getTilePropertyProvider();
	const Data::Effects::CharacterEffects *effects = actor.getEffects();
	if (!tiles || (effects && effects->hasEffect(kEffectNoClouds)))
		return true;

	if (ctx.touchesTile(&actor, direction, tiles->stinkingCloudTile()) &&
			!(effects && (effects->hasEffect(kEffectCough) ||
				effects->hasEffect(kEffectNoStink1) ||
				effects->hasEffect(kEffectNoStink2)))) {
		Data::ADnDCharacter *adnd = dynamic_cast<Data::ADnDCharacter *>(&actor);
		if (!adnd || !Data::Rules::checkSavingThrow(*adnd, &ctx.globals,
				Data::Effects::g_effectHandler, ctx.params.effectBridge,
				Data::Spells::SVS_POISON, 0))
			return false;
	}

	return actor.movement.base >= kCloudkillMovement ||
		!ctx.touchesTile(&actor, direction, tiles->cloudkillTile());
}

uint8 SecretCombatRules::weaponScore(const Data::ADnDCharacter &character,
		const CharacterItem &item) const {
	const Data::Items::ItemProperty &prop = item.prop();
	if (prop.hands + character.handsEquipped >= 3 || item.cursed ||
			item.effect2 == kUnusableWeaponEffect ||
			(item.effect3 == kAlignedWeaponEffect &&
				(item.effect2 & 0x0F) != character.alignment))
		return 0;

	uint8 score = prop.dmgSmallMed.dices * prop.dmgSmallMed.sides;
	if ((int8)item.bonus > 0)
		score += (uint8)(item.bonus * 8);
	if (prop.dmgSmallMed.bonus > 0)
		score += (uint8)(prop.dmgSmallMed.bonus * 2);
	if (prop.missileType & (uint8)Data::Items::MissileFlag::MF_BOW)
		score += (uint8)((prop.fireRate - 1) * 2);
	if (prop.hands <= 1)
		score += 3;
	return score;
}

Combat::CombatRules::MissileLook SecretCombatRules::missileLook(
		uint8 itemType) const {
	switch (itemType) {
	case 5:
	case 7:
	case 12: // Quarrel
	case 30: // Arrow
	case kTypeOneTarget:
		return { MissileLook::kPointed, 13, 10 };
	case 2:
	case kTypeClub:
	case 6:
		return { MissileLook::kTumbling, 16, 50 };
	case kTypeFirstSling:
	case kTypeLastSling:
		return { MissileLook::kTwoFrames, 21, 10 };
	default:
		return { MissileLook::kTwoFrames, 20, 20 };
	}
}

bool SecretCombatRules::canCastSpells(const Data::PlayerCharacter &creature) const {
	return !EffectWork::hasEffect(creature, kFxFeebleminded);
}

bool SecretCombatRules::spellHurtsFriend(Combat::CombatContext &ctx,
		const Data::PlayerCharacter &caster, Data::PlayerCharacter &victim,
		const Data::Spells::SpellEntry &spell) const {
	// A spell that a save negates is worth the risk; monsters take more of it.
	if (spell.savingEffect == Data::Spells::DMG_NEGATES)
		return false;
	const int8 modifier = caster.combatSide == Data::CS_PARTY ? -2 : 8;
	return !Data::Rules::checkSavingThrow(asSecret(victim), &ctx.globals,
		Data::Effects::g_effectHandler, ctx.params.effectBridge, spell.saveType,
		modifier);
}

void SecretCombatRules::allyAttacked(Combat::CombatContext &ctx) const {
	if (ctx.params.eclMemory)
		ctx.params.eclMemory->write8(kAllyAttackedAddr, 1);
}

void SecretCombatRules::battleOver(Combat::CombatContext &ctx) const {
	ctx.updateSideCount();
	const bool enemiesLeft = ctx.globals.sideCount[Data::CS_ENEMY] > 1;
	Data::Effects::EffectSystem effectSystem(Data::Effects::g_effectHandler,
		ctx.params.effectBridge, ctx.params.effectRuntime);
	for (uint i = 0; i < ctx.params.roster.size(); ++i) {
		Data::PlayerCharacter *ch = ctx.params.roster[i];
		Data::Effects::CharacterEffects *effects = ch ? ch->getEffects() : nullptr;
		if (!effects)
			continue;
		if (enemiesLeft && ch->healthStatus == Data::S_OKAY &&
				effects->hasEffect(kEffectRunsAway))
			ch->healthStatus = Data::S_RUNNING;
		effectSystem.removeHpZeroEffects(*ch);
	}
}

const SecretCombatRules &SecretCombatRules::instance() {
	static const SecretCombatRules rules;
	return rules;
}

} // namespace Secret
} // namespace Goldbox
