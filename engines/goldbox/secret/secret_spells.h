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

#ifndef GOLDBOX_SECRET_SECRET_SPELLS_H
#define GOLDBOX_SECRET_SECRET_SPELLS_H

#include "goldbox/spells/spell_rules.h"

namespace Goldbox {
namespace Secret {

/** How Silver Blades' spells scale, and what each does (Magic). */
class SecretSpellRules : public Spells::SpellRules {
public:
	/** CalcSpellDuration. */
	uint16 duration(uint8 spellId, uint8 casterLevel, bool inCombat) const override;
	/** GetCasterLevel: paladins and rangers cast too. */
	uint8 castingLevel(const Data::PlayerCharacter *caster, uint8 spellId,
			bool fromMagicItem) const override;
	/** CalcSpellRange: the range per level is in quarters of a cell. */
	uint8 range(uint8 spellId, uint8 casterLevel, bool fromMagicItem) const override;
	/** InitSpellFns. */
	void setupSpells(Spells::SpellRegistry &registry) const override;

	static const SecretSpellRules &instance();
};

} // namespace Secret
} // namespace Goldbox

#endif // GOLDBOX_SECRET_SECRET_SPELLS_H
