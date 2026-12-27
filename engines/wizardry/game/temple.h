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

#ifndef WIZARDRY_GAME_TEMPLE_H
#define WIZARDRY_GAME_TEMPLE_H

#include "wizardry/game/party.h"

namespace Wizardry {

/** Rules of the Temple of Cant of Wizardry I */
class Temple {
public:
	enum Outcome {
		kHealed,
		kNowAshes,   ///< the dead could not be raised
		kNowLost,    ///< ashes could not be raised: gone for good
		kLives       ///< Wizardry V: raised from death or ashes
	};

	static bool isPatient(const Character &c);

	/** At most 20 */
	static Common::Array<uint> patients(const Party &party);

	static int64 donation(const Character &c);

	/** Pools the party's gold if the payer has too little */
	static bool collect(Party &party, uint payer, int64 amount);

	static Outcome ritual(Character &c);

	/** Wizardry V (SHOPS 10): as donation(), and 50 for the afraid */
	static int64 donationWizardry5(const Character &c);
	/** Wizardry V (SHOPS 10): a person killed counts as dead */
	static int64 donationPerson(int level);

	/** Wizardry V (SHOPS 11, 12) */
	static Outcome ritualWizardry5(Character &c);
};

} // End of namespace Wizardry

#endif
