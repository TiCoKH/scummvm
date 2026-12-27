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

#ifndef WIZARDRY_GAME_EQUIP_H
#define WIZARDRY_GAME_EQUIP_H

#include "wizardry/game/items.h"
#include "wizardry/game/party.h"

namespace Wizardry {

/** A character's battle figures and what equipment does to them, as in Wizardry I */
class Equip {
public:
	enum {
		kKindCount = 6
	};

	/** The kinds of equipment, in the order they are asked for */
	static const int16 kKinds[kKindCount];

	/** The figures with nothing equipped, and what items merely carried give */
	static void begin(Character &c, const ItemList &items, bool unequip);

	/** An item of another alignment turns on its owner and counts as cursed */
	static void applyItem(Character &c, uint slot, const ItemList &items);

	/** A ninja with nothing on is harder to hit */
	static void end(Character &c, bool anyApplied);

	static void recalc(Character &c, const ItemList &items);

	/** Wizardry V (UTILITIE 15, 23, 29) */
	static void beginWizardry5(Character &c, const ItemList &items, bool unequip);

	/** Wizardry V (UTILITIE 24) */
	static void applyItemWizardry5(Character &c, uint slot, const ItemList &items);

	/** Wizardry V: a ninja with nothing on (end of UTILITIE 15) */
	static void endWizardry5(Character &c, bool anyApplied);

	/** Wizardry V (UTILITIE 30): recalc() with V's figures */
	static void recalcWizardry5(Character &c, const ItemList &items);

	static Common::Array<uint> candidates(const Character &c, int kind, const ItemList &items);

	static bool hasPower(const Character &c, uint slot, const ItemList &items);

	/** What invoking a power has to say afterwards */
	enum PowerText {
		kPowerSilent,
		kPowerBalance,    ///< messages 1810-1813: a crystal alone breaks
		kPowerPerish,     ///< 1820-1823: a crystal of the other side
		kPowerExtremes,   ///< 1830-1833: a crystal for the neutral
		kPowerScrying     ///< 1840 on: the orb
	};

	/** The item may break first, then the power takes effect */
	static PowerText invokePower(Party &party, uint member, uint slot, const ItemList &items);

	static PowerText applyPower(Party &party, uint member, int power);

	/** Wizardry V (UTILITIE 18) */
	static void invokePowerWizardry5(Party &party, uint member, uint slot, const ItemList &items);

	/** @p spell is the item's, for powers 21 and 22 */
	static void applyPowerWizardry5(Party &party, uint member, int power, int spell);

	enum IdentifyResult {
		kAlreadyKnown,   ///< nothing happens
		kIdentified,
		kNoClue,
		kTouched         ///< Wizardry V: said instead of either
	};

	/** Works above 90 - 5 x level; below 35 - 3 x level a cursed item takes hold */
	static IdentifyResult identify(Character &c, uint slot, const ItemList &items, bool &cursed);

	/** Wizardry V (CAMP 53) */
	static IdentifyResult identifyWizardry5(Character &c, uint slot, const ItemList &items,
		bool &cursed);
};

} // End of namespace Wizardry

#endif
