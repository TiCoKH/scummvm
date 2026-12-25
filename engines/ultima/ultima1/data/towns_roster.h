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

#ifndef ULTIMA_ULTIMA1_DATA_TOWNS_ROSTER_H
#define ULTIMA_ULTIMA1_DATA_TOWNS_ROSTER_H

#include "common/array.h"
#include "common/str.h"
#include "common/stream.h"

namespace Ultima {
namespace Ultima1 {
namespace Data {

constexpr int TOWNS_ROSTER_SIZE = 4;
constexpr int TOWNS_SAVED_VEHICLES = 17;
constexpr int TOWNS_NAME_LENGTH = 14;
constexpr int TOWNS_MAX_VALUE = 9999;	// Of hits, food, experience and gold

/** Not the numbers of the DOS version */
enum TownsClass {
	TCLASS_FIGHTER,
	TCLASS_CLERIC,
	TCLASS_WIZARD,
	TCLASS_THIEF
};

enum TownsQuestState {
	TQUEST_NONE,
	TQUEST_ACTIVE,
	TQUEST_COMPLETED
};

/**
 * Character record of the FM Towns version
 */
struct TownsCharacter {
	Common::String _name;		// Empty for an unused slot
	int _race = 0;
	int _class = 0;			// TownsClass
	int _sex = 0;

	int _hits = 0;
	int _strength = 0;
	int _agility = 0;
	int _stamina = 0;
	int _charisma = 0;
	int _wisdom = 0;
	int _intelligence = 0;
	int _gold = 0;
	int _experience = 0;
	int _food = 0;

	int _readyWeapon = 0;
	int _readySpell = 0;
	int _readyArmour = 0;
	int _vehicle = 0;
	int _randomSeed = 0;
	int _mapX = 0;
	int _mapY = 0;
	int _soundOn = 0;

	int _quests[8] = {};	// TownsQuestState for each castle
	int _gems[4] = {};		// Red, green, blue and white
	int _armour[6] = {};
	int _weapons[16] = {};
	int _spells[11] = {};
	int _vehicles[8] = {};

	int _enemyVessels = 0;
	int _landmark = 0;
	int _entityCount = 0;
	int _turnCount = 0;
	int _shipFuel = 0;
	int _shipShield = 0;

	// Vehicles left in the world
	int _vehicleTiles[TOWNS_SAVED_VEHICLES] = {};
	int _vehicleX[TOWNS_SAVED_VEHICLES] = {};
	int _vehicleY[TOWNS_SAVED_VEHICLES] = {};
	int _debugMode = 0;

	bool isEmpty() const { return _name.empty(); }

	/** True if all values used as an index are in range */
	bool isValid() const;

	/**
	 * Complete a new character, which has its attributes, race, sex and class,
	 * with the bonuses and the starting equipment
	 */
	void setStartingValues();

	/** Raise an attribute by a tenth. Returns the points gained. */
	int raiseAttribute(int TownsCharacter::*attribute);
	/** In squares, 0 for the weapons that only help with magic */
	int getWeaponRange() const;
	/** First weapon that the character doesn't have, or 0 */
	int findMissingWeapon() const;
	/** Returns false if the king of the castle didn't ask for it */
	bool completeQuest(int castle);
};

/**
 * ROSTER.UT1, the text file the FM Towns version keeps on its user disk.
 * It is saved as a ScummVM savegame file in the same format, which is used
 * from then on instead of a ROSTER.UT1 in the game folder.
 */
class TownsRoster {
public:
	/** Read the file. All slots are empty if it is missing or damaged. */
	bool load();
	bool load(Common::SeekableReadStream &stream);
	/** A damaged file is copied first. Without a copy it isn't replaced. */
	bool save();
	void save(Common::WriteStream &stream) const;

	bool isEmpty() const;
	const TownsCharacter &operator[](int slot) const { return _characters[slot]; }
	TownsCharacter &operator[](int slot) { return _characters[slot]; }

private:
	TownsCharacter _characters[TOWNS_ROSTER_SIZE];
	bool _isDamaged = false;	// The savegame file has more than was loaded

	void clear();
	static Common::String getSaveName();
	/** First value of each field, in the order of the file */
	static Common::Array<int *> getFields(TownsCharacter &c);
	static Common::String readLine(Common::SeekableReadStream &stream);
	static bool readValue(Common::SeekableReadStream &stream, Common::String &value);
	static bool readNumbers(Common::SeekableReadStream &stream, int *dest, int count);
	static bool readCharacter(Common::SeekableReadStream &stream, TownsCharacter &c);
	static void writeCharacter(Common::WriteStream &stream, int slot, TownsCharacter c);
};

} // namespace Data
} // namespace Ultima1
} // namespace Ultima

#endif
