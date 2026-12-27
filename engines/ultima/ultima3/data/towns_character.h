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

#ifndef ULTIMA_ULTIMA3_DATA_TOWNS_CHARACTER_H
#define ULTIMA_ULTIMA3_DATA_TOWNS_CHARACTER_H

#include "common/str.h"
#include "ultima/ultima3/data/towns_items.h"

namespace Ultima {

namespace Shared {
class TownsTextFile;
}

namespace Ultima3 {
namespace Data {

constexpr int TOWNS_NAME_LENGTH = 8;
constexpr int TOWNS_MAX_GOLD = 9999;
constexpr int TOWNS_MAX_EXPERIENCE = 2500;
constexpr int TOWNS_FOOD_UNIT = 100;	// Food is kept in hundredths
constexpr int TOWNS_MAX_FOOD = 9999 * TOWNS_FOOD_UNIT;

/** In the order of the files */
enum TownsMark {
	TMARK_KINGS = 0,
	TMARK_SNAKE = 1,
	TMARK_FIRE = 2,
	TMARK_FORCE = 3,
	TMARK_COUNT = 4
};

enum TownsCard {
	TCARD_DEATH = 0,
	TCARD_MOONS = 1,
	TCARD_SOL = 2,
	TCARD_LOVE = 3,
	TCARD_COUNT = 4
};

/** In the order of the shrines */
enum TownsAttribute {
	TATTRIBUTE_STRENGTH = 0,
	TATTRIBUTE_DEXTERITY = 1,
	TATTRIBUTE_INTELLIGENCE = 2,
	TATTRIBUTE_WISDOM = 3,
	TATTRIBUTE_COUNT = 4
};

/** What Lord British says */
enum TownsKingAnswer {
	TKING_MORE_EXPERIENCE,
	TKING_NO_MORE,
	TKING_SEEK_MARK,
	TKING_GREATER
};

/** Character record of the FM Towns version */
struct TownsCharacter {
	Common::String _name;		// Empty for an unused slot
	int _marks[TMARK_COUNT] = {};
	int _cards[TCARD_COUNT] = {};
	int _torches = 0;
	int _isMember = 0;
	int _status = 0;			// Letter, see TownsStatus

	int _strength = 0;
	int _dexterity = 0;
	int _intelligence = 0;
	int _wisdom = 0;

	int _race = 0;				// Letters, see TownsRace and so on
	int _profession = 0;
	int _sex = 0;

	int _magic = 0;
	int _hits = 0;
	int _maxHits = 0;
	int _experience = 0;
	int _food = 0;
	int _food2 = 0;
	int _gold = 0;
	int _gems = 0;
	int _keys = 0;
	int _powders = 0;

	int _readyArmour = 0;
	int _armours[TOWNS_ARMOUR_COUNT] = {};
	int _readyWeapon = 0;
	int _weapons[TOWNS_WEAPON_COUNT] = {};

	bool isEmpty() const { return _name.empty(); }
	bool isAlive() const { return _status == TSTATUS_GOOD || _status == TSTATUS_POISONED; }
	/** True if all values used as an index are in range */
	bool isValid() const;

	/** Level that is shown, up to 99 */
	int getLevel() const;
	/** Picture outdoors and in combat, the first one of two */
	int getSprite() const;

	/**
	 * Complete a new character, which has its name, attributes, race, sex and
	 * profession, with the starting equipment
	 */
	void setStartingValues();

	/** Take hits. Below 0 the character dies. */
	void damage(int amount);
	void addHits(int amount);
	void addExperience(int amount);
	/** Gets nothing if it would be too much */
	void addGold(int amount);
	/** Returns false if there isn't enough gold */
	bool pay(int amount);
	/** Up to the maximum of the race */
	void raiseAttribute(TownsAttribute attribute, int points);
	/** Get more highest hits from the king, if there is enough experience */
	TownsKingAnswer askKing();
	/** For evading traps and stealing, against a random number up to 128 */
	int getSkill() const;
	/** Get back the magic of a turn */
	void recoverMagic();

	/** Read or write the lines of a character, after the one with its name */
	void synchronize(Shared::TownsTextFile &file);
};

} // namespace Data
} // namespace Ultima3
} // namespace Ultima

#endif
