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


#ifndef GOLDBOX_GEN2_GEN2_CHARACTER_H
#define GOLDBOX_GEN2_GEN2_CHARACTER_H

#include "goldbox/data/adnd_character.h"

namespace Goldbox {
namespace Gen2 {

/**
 * What the characters of the second-generation games share: the levels of a
 * class given up, the item classes they may use and their identity byte.
 */
class Gen2Character : public Data::ADnDCharacter {
public:
	const char *getRaceName() const override { return "RaceName"; }
	const char *getClassName() const override { return "ClassName"; }
	const char *getGenderName() const override { return "GenderName"; }
	const char *getAlignmentName() const override { return "AlignmentName"; }
	const char *getStatusName() const override { return "StatusName"; }

	void addClericBonusSpells() override;
	void clearMemorizedSpellState() override;
	/** FxEngine.AddEffect: append a node, without calling its handler. */
	void addEffect(uint8 type, uint16 durationMin, uint8 power, bool immediate) override;

	/** CurrentDualClassLevel: a human's first class with levels, else 0. */
	uint8 currentDualClassLevel() const;
	/** EarlierClassActive: the levels of the class given up count again. */
	bool earlierClassActive() const;
	/** The level the sheet shows for a class; 0 when it has none to show. */
	uint8 displayedLevel(uint8 baseClass) const;

	int8 levelAtChange = 0;           ///< Highest level when the class changed
	uint8 oldClassLevels[BASE_CLASS_NUM] = {}; ///< Levels of the class given up
	uint8 randomId = 0;               ///< Tells same-named characters apart
	uint8 classMask = 0;              ///< Item classes the character may use
	Data::SpellSlots druidSlots{};    ///< The ranger's druid spell slots
	uint8 creatureTypeFlags = 0;
	uint8 cureDiseaseUses = 0;

protected:
	uint8 getReadyAllowedClassMask() const override { return classMask; }
	void learnSpell(uint8 spellId);
};

} // namespace Gen2
} // namespace Goldbox

#endif // GOLDBOX_GEN2_GEN2_CHARACTER_H
