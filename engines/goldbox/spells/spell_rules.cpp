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

#include "goldbox/spells/spell_rules.h"
#include "goldbox/data/adnd_character.h"
#include "goldbox/data/rules/rules.h"
#include "goldbox/data/spells/spell.h"
#include "goldbox/engine.h"

namespace Goldbox {
namespace Spells {

// Magic.CalcSpellDuration, in minutes (a Word, no 8-bit wrap).
// Six spell IDs use special dice formulas; all others use the table.
uint16 SpellRules::duration(uint8 spellId, uint8 casterLevel,
		bool inCombat) const {
	switch (spellId) {
	case 0x28: // 40: 1d6 * 10
		return static_cast<uint16>(
			(Goldbox::g_engine ? Goldbox::g_engine->rollDice(1, 6) : 3) * 10);

	case 0x39: // 57: 5d4
	case 0x3D: // 61: 5d4
		return static_cast<uint16>(
			Goldbox::g_engine ? Goldbox::g_engine->rollDice(5, 4) : 10);

	case 0x3B: // 59: 1d4 * 10 + 40
		return static_cast<uint16>(
			(Goldbox::g_engine ? Goldbox::g_engine->rollDice(1, 4) : 2) * 10 + 40);

	case 0x3F: // 63: combat = 2d10*10, non-combat = (1d10+10)*10
		if (inCombat)
			return static_cast<uint16>(
				(Goldbox::g_engine ? Goldbox::g_engine->rollDice(2, 10) : 10) * 10);
		else
			return static_cast<uint16>(
				((Goldbox::g_engine ? Goldbox::g_engine->rollDice(1, 10) : 5) + 10) * 10);

	case 0x43: // 67: 24 hours
		return 1440;

	default: {
		const Common::Array<Goldbox::Data::Spells::SpellEntry> &entries =
			Goldbox::Data::Rules::getSpellEntries();
		if (spellId >= entries.size())
			return 0;
		const Goldbox::Data::Spells::SpellEntry &entry = entries[spellId];
		return static_cast<uint16>(entry.fixedDuration +
			entry.perLvlDuration * casterLevel);
	}
	}
}

uint8 SpellRules::castingLevel(const Goldbox::Data::PlayerCharacter *caster,
		uint8 spellId, bool fromMagicItem) const {
	const Common::Array<Goldbox::Data::Spells::SpellEntry> &entries =
		Goldbox::Data::Rules::getSpellEntries();
	if (spellId >= entries.size())
		return 0;

	const Goldbox::Data::Spells::SpellClass spellClass =
		entries[spellId].spellClass;
	const Goldbox::Data::ADnDCharacter *adnd =
		dynamic_cast<const Goldbox::Data::ADnDCharacter *>(caster);

	uint8 level = 0;
	switch (spellClass) {
	case Goldbox::Data::Spells::SC_CLERIC:
		level = adnd ? adnd->levels[Goldbox::Data::C_CLERIC] : 0;
		break;
	case Goldbox::Data::Spells::SC_MAGICUSER:
		level = adnd ? adnd->levels[Goldbox::Data::C_MAGICUSER] : 0;
		break;
	case Goldbox::Data::Spells::SC_ITEM:
		level = 12;
		break;
	default:
		break;
	}

	if (fromMagicItem && spellClass != Goldbox::Data::Spells::SC_ITEM)
		level = 6;
	return level;
}

uint8 SpellRules::range(uint8 spellId, uint8 casterLevel,
		bool fromMagicItem) const {
	const Common::Array<Goldbox::Data::Spells::SpellEntry> &entries =
		Goldbox::Data::Rules::getSpellEntries();
	if (spellId >= entries.size())
		return 0;
	const Goldbox::Data::Spells::SpellEntry &entry = entries[spellId];

	uint8 cells;
	if (fromMagicItem)
		cells = static_cast<uint8>(entry.perLvlRange * 6 + entry.fixedRange);
	else
		cells = static_cast<uint8>(entry.fixedRange +
			entry.perLvlRange * casterLevel);

	if (cells == 0 && entry.areaOfEffect != 0)
		cells = 1;
	if (cells == 0xFF)
		cells = 1;
	return cells;
}

const SpellRules &SpellRules::standard() {
	static const SpellRules rules;
	return rules;
}

} // namespace Spells
} // namespace Goldbox
