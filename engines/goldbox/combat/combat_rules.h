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

#ifndef GOLDBOX_COMBAT_COMBAT_RULES_H
#define GOLDBOX_COMBAT_COMBAT_RULES_H

#include "common/scummsys.h"
#include "goldbox/data/effects/effect_runtime.h"

namespace Goldbox {

namespace Data {
class ADnDCharacter;
class PlayerCharacter;
namespace Items {
struct CharacterItem;
}
namespace Spells {
struct SpellEntry;
}
} // namespace Data

namespace Combat {

struct CombatContext;

/**
 * The combat rules that differ between the games. The defaults are Pool's; a
 * game overrides what it does its own way.
 */
class CombatRules {
public:
	/** How a missile looks in flight, from the combat icon cells. */
	struct MissileLook {
		enum Kind {
			kPointed,  ///< Cells 13 and 14, turned the way it flies
			kTumbling, ///< The four facings of cell
			kTwoFrames ///< The two frames of cell
		};
		Kind kind;
		uint8 cell;
		uint8 pace; ///< Milliseconds per step
	};

	/** Marks an unused effect set. */
	static const uint8 kNoEffectSet = 0xFF;

	/** Numbers and switches; Pool's by default. */
	struct Options {
		/** Effect sets that may forbid an attack, by the one who carries them. */
		uint8 targetedSet = Data::Effects::ES_DEFENSIVE_PASSIVE;
		uint8 targetingSet = Data::Effects::ES_ATTACKER_OFFENSE;
		/** Run on the actor when its turn starts without a spell under way. */
		uint8 turnStartSet = kNoEffectSet;
		/** A creature attacked fewer times than this turns to its attacker. */
		uint8 turnToAttackerLimit = 3;
		/** Taken off the rear armor class by a backstab. */
		uint8 backstabArmorPenalty = 2;
		/** Main hand weapons that always show their missile. */
		uint8 firstMissileWeapon = 47;
		uint8 lastMissileWeapon = 47;
		/** A stack loses one missile per attack rolled, not per action. */
		bool missilePerAttack = false;
		/** Effect sets 4 and 5 change the damage, before the backstab factor. */
		bool effectsChangeDamage = false;
		/** An attacker felled by its own attack ends its turn. */
		bool fallenAttackerStops = false;
		/** Rounds without an attack that end the fight; 0 for no limit. */
		uint8 quietRoundLimit = 0;
		bool turnUndead = true;
		/** The AI bandages a dying member before it attacks. */
		bool aiBandages = false;
		/** The morale check takes effects 0x4A and 0x4B away. */
		bool moraleEndsAiEffects = true;
		/** Effect set 18 changes the movement too. */
		bool movementUsesRateSet = true;
		/** An overflowing or zero movement becomes 1. */
		bool clampMovement = true;
		/** A stinking cloud keeps those who start the round in it from casting. */
		bool cloudBlocksCasting = false;
		/** The NPC value that stays loyal when the party attacks an ally. */
		uint8 loyalNpc = 0;
	};

	CombatRules() {}
	virtual ~CombatRules() {}

	const Options &options() const { return _options; }

	/** Whether the attacker's class, weapon and armor allow a backstab. */
	virtual bool canBackstab(CombatContext &ctx,
			const Data::ADnDCharacter &attacker,
			const Data::PlayerCharacter &target) const;
	virtual int backstabFactor(const Data::ADnDCharacter &attacker) const;
	/** A weapon whose attacks end when its target falls. */
	virtual bool stopsWhenTargetFalls(const Data::Items::CharacterItem &weapon) const;
	/** Whether a thrown weapon stays on the field for the party to take back. */
	virtual bool canPickUpAgain(const Data::Items::CharacterItem &weapon) const;
	/** Whether a creature strikes at an enemy that leaves its reach. */
	virtual bool canReact(Data::PlayerCharacter &creature) const;
	/** Whether the AI walks towards its target rather than hold its place. */
	virtual bool advances(const CombatContext &ctx,
			const Data::PlayerCharacter &actor) const;
	/** Whether the AI can pay for a step onto a cell of the given cost. */
	virtual bool canAffordStep(CombatContext &ctx, Data::PlayerCharacter &actor,
			uint8 direction, uint8 tileId, uint16 cost) const;
	/** How much the AI likes a weapon; 0 for one it does not use. */
	virtual uint8 weaponScore(const Data::ADnDCharacter &character,
			const Data::Items::CharacterItem &item) const;
	/** Whether the AI compares weapons with the bare hands, not the current attack. */
	virtual bool comparesWithBareHands() const { return false; }
	virtual MissileLook missileLook(uint8 itemType) const;
	/** Whether the creature can cast the spells it has memorized. */
	virtual bool canCastSpells(const Data::PlayerCharacter &creature) const {
		(void)creature;
		return true;
	}
	/** Whether the AI holds an area spell back for a friend it would catch. */
	virtual bool spellHurtsFriend(CombatContext &ctx,
			const Data::PlayerCharacter &caster, Data::PlayerCharacter &victim,
			const Data::Spells::SpellEntry &spell) const {
		(void)ctx;
		(void)caster;
		(void)victim;
		(void)spell;
		return true;
	}
	/** The player attacked an ally. */
	virtual void allyAttacked(CombatContext &ctx) const { (void)ctx; }
	/** The last round is over. */
	virtual void battleOver(CombatContext &ctx) const { (void)ctx; }

	/** Pool's rules. */
	static const CombatRules &standard();

protected:
	Options _options;
};

} // namespace Combat
} // namespace Goldbox

#endif // GOLDBOX_COMBAT_COMBAT_RULES_H
