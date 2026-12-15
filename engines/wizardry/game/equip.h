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
#include "wizardry/game/random.h"

namespace Wizardry {

/**
 * A character's battle figures and what equipment does to them, as in
 * Wizardry I. Nothing here is kept from one time to the next: saving
 * throws, hit bonus, damage, armour class and number of attacks are worked
 * out afresh from level, class, race and the items equipped.
 */
class Equip {
public:
	enum {
		kKindCount = 6,
		kPowerCount = 30
	};

	/** The kinds of equipment, in the order they are asked for */
	static const int16 kKinds[kKindCount];

	/**
	 * The figures of a character with nothing equipped, and what comes
	 * from items merely carried (healing, protection, resistance).
	 * @param unequip  Whether to take everything off, as before equipping
	 */
	static void begin(Character &c, const ItemList &items, bool unequip);

	/**
	 * Adds what an equipped item gives. An item made for another
	 * alignment turns on its owner and counts as cursed.
	 */
	static void applyItem(Character &c, uint slot, const ItemList &items);

	/**
	 * Ends the working out
	 * @param anyApplied  Whether applyItem() was called at all: a ninja
	 *                    with nothing on is harder to hit
	 */
	static void end(Character &c, bool anyApplied);

	/**
	 * Works out the figures from what is equipped now
	 */
	static void recalc(Character &c, const ItemList &items);

	/**
	 * Wizardry V (UTILITIE 15, 23, 29): as begin(), with V's figures.
	 * Only items not cursed and of the owner's alignment count when
	 * merely carried.
	 */
	static void beginWizardry5(Character &c, const ItemList &items, bool unequip);

	/** Wizardry V (UTILITIE 24) */
	static void applyItemWizardry5(Character &c, uint slot, const ItemList &items);

	/** Wizardry V: a ninja with nothing on (end of UTILITIE 15) */
	static void endWizardry5(Character &c, bool anyApplied);

	/** Wizardry V (UTILITIE 30): recalc() with V's figures */
	static void recalcWizardry5(Character &c, const ItemList &items);

	/**
	 * The places in the pack with items of a kind that the class can use
	 */
	static Common::Array<uint> candidates(const Character &c, int kind, const ItemList &items);

	/**
	 * True if the item in a place of the pack has a power the character
	 * can invoke
	 */
	static bool hasPower(const Character &c, uint slot, const ItemList &items);

	/** What invoking a power has to say afterwards */
	enum PowerText {
		kPowerSilent,
		kPowerBalance,    ///< messages 1810-1813: a crystal alone breaks
		kPowerPerish,     ///< 1820-1823: a crystal of the other side
		kPowerExtremes,   ///< 1830-1833: a crystal for the neutral
		kPowerScrying     ///< 1840 on: the orb
	};

	/**
	 * Invokes the special power of an item: it may break into another
	 * item first, then the power takes effect.
	 * @param member  Place of the character in the party
	 */
	static PowerText invokePower(Party &party, uint member, uint slot, const ItemList &items, Dice &dice);

	/** What a power does, once the item is invoked */
	static PowerText applyPower(Party &party, uint member, int power, Dice &dice);

	/**
	 * Wizardry V (UTILITIE 18): the item may break first, then its power
	 * takes effect. It has nothing to say.
	 */
	static void invokePowerWizardry5(Party &party, uint member, uint slot, const ItemList &items, Dice &dice);

	/**
	 * Wizardry V's powers 1 to 36
	 * @param spell  The item's spell, for powers 21 and 22
	 */
	static void applyPowerWizardry5(Party &party, uint member, int power, int spell, Dice &dice);

	enum IdentifyResult {
		kAlreadyKnown,   ///< nothing happens
		kIdentified,
		kNoClue,
		kTouched         ///< Wizardry V: said instead of either
	};

	/**
	 * A bishop tries to identify an item of the pack. It works if a roll
	 * of 0 to 99 is above 90 - 5 x level. Whether it works or not, below
	 * 35 - 3 x level the bishop touches the item, and a cursed one takes
	 * hold.
	 * @param cursed  Set if a curse took hold: the item must be equipped
	 */
	static IdentifyResult identify(Character &c, uint slot, const ItemList &items, Dice &dice, bool &cursed);

	/**
	 * Wizardry V (CAMP 53): it works below 20 x (level - the item's
	 * identify level + 1), within 5 and 75. A bishop below twice the
	 * identify level may touch it: that frightens an unharmed bishop.
	 */
	static IdentifyResult identifyWizardry5(Character &c, uint slot, const ItemList &items, Dice &dice,
		bool &cursed);
};

} // End of namespace Wizardry

#endif
