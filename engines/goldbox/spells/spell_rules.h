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

#ifndef GOLDBOX_SPELLS_SPELL_RULES_H
#define GOLDBOX_SPELLS_SPELL_RULES_H

#include "common/scummsys.h"

namespace Goldbox {
namespace Data {
class PlayerCharacter;
}

namespace Spells {

class SpellRegistry;

/** How a game's spells scale with their caster; Pool's rules by default. */
class SpellRules {
public:
	SpellRules() {}
	virtual ~SpellRules() {}

	/** How long the spell's effect lasts, in minutes. */
	virtual uint16 duration(uint8 spellId, uint8 casterLevel, bool inCombat) const;
	/** The level the caster has for the spell. */
	virtual uint8 castingLevel(const Data::PlayerCharacter *caster, uint8 spellId,
			bool fromMagicItem) const;
	/** How far the spell reaches, in cells. */
	virtual uint8 range(uint8 spellId, uint8 casterLevel, bool fromMagicItem) const;
	/** Put the game's own spell handlers in place. */
	virtual void setupSpells(SpellRegistry &registry) const { (void)registry; }

	/** Pool's rules. */
	static const SpellRules &standard();
};

} // namespace Spells
} // namespace Goldbox

#endif // GOLDBOX_SPELLS_SPELL_RULES_H
