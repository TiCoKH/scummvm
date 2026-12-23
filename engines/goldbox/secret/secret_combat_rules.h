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

#ifndef GOLDBOX_SECRET_SECRET_COMBAT_RULES_H
#define GOLDBOX_SECRET_SECRET_COMBAT_RULES_H

#include "goldbox/combat/combat_rules.h"

namespace Goldbox {
namespace Secret {

/** Silver Blades' combat rules, where they differ from Pool's. */
class SecretCombatRules : public Combat::CombatRules {
public:
	SecretCombatRules();

	/** IsBackstab: thieves by either class, next to a man-sized target. */
	bool canBackstab(Combat::CombatContext &ctx,
			const Data::ADnDCharacter &attacker,
			const Data::PlayerCharacter &target) const override;
	int backstabFactor(const Data::ADnDCharacter &attacker) const override;
	bool stopsWhenTargetFalls(const Data::Items::CharacterItem &weapon) const override;
	bool canPickUpAgain(const Data::Items::CharacterItem &weapon) const override;
	bool canReact(Data::PlayerCharacter &creature) const override;
	bool advances(const Combat::CombatContext &ctx,
			const Data::PlayerCharacter &actor) const override;
	/** AiCanStep: the clouds on the way and what they cost. */
	bool canAffordStep(Combat::CombatContext &ctx, Data::PlayerCharacter &actor,
			uint8 direction, uint8 tileId, uint16 cost) const override;
	uint8 weaponScore(const Data::ADnDCharacter &character,
			const Data::Items::CharacterItem &item) const override;
	bool comparesWithBareHands() const override { return true; }
	MissileLook missileLook(uint8 itemType) const override;
	/** The feebleminded cannot. */
	bool canCastSpells(const Data::PlayerCharacter &creature) const override;
	/** DecideCastSpell: only one that fails its save counts. */
	bool spellHurtsFriend(Combat::CombatContext &ctx,
			const Data::PlayerCharacter &caster, Data::PlayerCharacter &victim,
			const Data::Spells::SpellEntry &spell) const override;
	void allyAttacked(Combat::CombatContext &ctx) const override;
	/** CombatDoneCleanup. */
	void battleOver(Combat::CombatContext &ctx) const override;

	static const SecretCombatRules &instance();
};

} // namespace Secret
} // namespace Goldbox

#endif // GOLDBOX_SECRET_SECRET_COMBAT_RULES_H
