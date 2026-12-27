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

#ifndef WIZARDRY_GAME_TRAINING_H
#define WIZARDRY_GAME_TRAINING_H

#include "wizardry/game/character.h"

namespace Wizardry {

enum Race {
	kRaceNone, kRaceHuman, kRaceElf, kRaceDwarf, kRaceGnome, kRaceHobbit
};

enum {
	kClassCount = 8,
	kClassNone = 8,       ///< class of a character still being made
	kAlignNone = 0
};

/** Rules of the training grounds of Wizardry I */
class Training {
public:
	static const int16 *raceBase(int race);

	static void newCharacter(Character &c);

	/** 5 to 9, and twice a chance of 1 in 20 of ten more */
	static int rollBonus();

	static bool isEligible(int classType, const int16 *attributes, int alignment);

	/** The original uses this for a change of class too */
	static void setClass(Character &c, int classType);

	static void finish(Character &c, int classType, const int16 *attributes);

	/** Wizardry V (CASTLE 28): 686 weeks old, no gold, no hit points */
	static void newCharacterWizardry5(Character &c);
	/** Wizardry V (CASTLE 30): 7 to 10, and twice a chance of ten more */
	static int rollBonusWizardry5();
	/** Wizardry V (CASTLE 14) */
	static void setClassWizardry5(Character &c, int classType);
	/** Wizardry V (CASTLE 32): the hit points and two items of the class */
	static void finishWizardry5(Character &c, int classType, const int16 *attributes);
	/** Wizardry V (CASTLE 36, GAMEUTIL 30): # $ % & ? ^ in a name become * */
	static void cleanNameWizardry5(Common::String &name);

	enum {
		kLegateGood = 1 << 0,
		kLegateNeutral = 1 << 1,
		kLegateEvil = 1 << 2
	};

	/** Wizardry III, the Rite of Passage; the alignments to choose from, or 0 */
	static uint legate(Character &c);
};

} // End of namespace Wizardry

#endif
