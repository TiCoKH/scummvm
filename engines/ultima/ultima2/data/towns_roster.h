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

#ifndef ULTIMA_ULTIMA2_DATA_TOWNS_ROSTER_H
#define ULTIMA_ULTIMA2_DATA_TOWNS_ROSTER_H

#include "common/array.h"
#include "common/str.h"
#include "common/stream.h"
#include "ultima/ultima2/data/towns_items.h"
#include "ultima/ultima2/data/towns_world.h"

namespace Ultima {
namespace Ultima2 {
namespace Data {

constexpr int TOWNS_ROSTER_SIZE = 4;
constexpr int TOWNS_NAME_LENGTH = 8;
constexpr int TOWNS_FOOD_UNIT = 100;	// Food is kept in hundredths
constexpr int TOWNS_ON_FOOT = 0xec;		// Shape without a vehicle

/** Shapes of a character in a vehicle */
enum TownsVehicle {
	TVEHICLE_FRIGATE = 1,
	TVEHICLE_HORSE = 2,
	TVEHICLE_PLANE = 3,
	TVEHICLE_ROCKET = 4
};

enum TownsCheatMode {
	TCHEAT_NONE = 0,
	TCHEAT_ZOMBIE = 1,
	TCHEAT_DUNGEON_MASTER = 2,
	TCHEAT_ULTIMA_MASTER = 3,
	TCHEAT_RICHMAN = 4
};

enum TownsLoadResult {
	TLOAD_OK,
	TLOAD_MISSING,
	TLOAD_DAMAGED
};

/** Character record of the FM Towns version */
struct TownsCharacter {
	Common::String _name;		// Empty for an unused slot
	int _mode = 0;				// TownsCheatMode at the start of the game
	int _cheatMode = 0;			// In use, not saved
	int _japanese = 0;
	int _shape = 0;
	int _sprite = 0;
	int _torches = 0;

	int _strength = 0;
	int _agility = 0;
	int _stamina = 0;
	int _charisma = 0;
	int _wisdom = 0;
	int _intelligence = 0;

	int _race = 0;				// Letters, see TownsRace, TownsClass and TownsSex
	int _class = 0;
	int _sex = 0;

	int _magic = 0;
	int _hits = 0;
	int _maxHits = 0;
	int _experience = 0;
	int _food = 0;
	int _gold = 0;
	int _keys = 0;
	int _world = 0;
	int _tools = 0;

	int _readyArmour = 0;
	int _readyWeapon = 0;
	int _armour[TOWNS_ARMOUR_COUNT] = {};
	int _weapons[TOWNS_WEAPON_COUNT] = {};
	int _items[TOWNS_ITEM_COUNT] = {};
	int _spells[TOWNS_SPELL_COUNT] = {};

	int _moves = 0;
	int _mapKind = 0;
	int _worldX = 0;			// Where to go back to from a place
	int _worldY = 0;
	int _dungeonX = 0;
	int _dungeonY = 0;
	int _x = 0;
	int _y = 0;

	int _torch = 0;
	int _readySpell = 0;
	int _vehicle = 0;
	int _seed = 0;
	int _fuel = 0;
	int _found = 0;
	int _gatePhase = 0;
	int _armsParalyzed = 0;
	int _legsParalyzed = 0;
	int _sleeping = 0;
	int _gateX = 0;
	int _gateY = 0;
	int _gateTime = 0;

	bool isEmpty() const { return _name.empty(); }

	/** True if all values used as an index are in range */
	bool isValid() const;

	/**
	 * Complete a new character, which has its attributes, race, sex and class,
	 * with the bonuses and the starting equipment
	 */
	void setStartingValues();
	/** Give the character everything it needs, for a cheat mode */
	void refill();

	/** Image of the character on foot */
	int getSprite() const;
	/** Set the cheat mode at the start of a game. Some names turn it on as well. */
	void startCheatMode();
	int getCheatMode() const { return _cheatMode; }
};

/**
 * ROSTER1.UT2, the text file the FM Towns version keeps on its user disk.
 * It is saved as a ScummVM savegame file in the same format, which is used
 * from then on instead of a ROSTER1.UT2 in the game folder.
 */
class TownsRoster {
public:
	/** Read the file. All slots are empty if it is missing or damaged. */
	TownsLoadResult load();
	/** A damaged file is copied first. Without a copy it isn't replaced. */
	bool save();

	bool isEmpty() const;
	const TownsCharacter &operator[](int slot) const { return _characters[slot]; }
	TownsCharacter &operator[](int slot) { return _characters[slot]; }

	/** Choose the character that is played */
	void select(int slot) { _current = slot; }
	int currentSlot() const { return _current; }
	TownsCharacter &current() { return _characters[_current]; }

private:
	TownsCharacter _characters[TOWNS_ROSTER_SIZE];
	int _current = 0;
	bool _isDamaged = false;	// The savegame file has more than was loaded

	void clear();
	bool load(Common::SeekableReadStream &stream);
	void save(Common::WriteStream &stream) const;
	static Common::String getSaveName();
	/** The values in the order of the file */
	static Common::Array<int *> getFields(TownsCharacter &c);
	static bool readValue(Common::SeekableReadStream &stream, Common::String &value);
	static bool readCharacter(Common::SeekableReadStream &stream, TownsCharacter &c);
	static void writeCharacter(Common::WriteStream &stream, int slot, TownsCharacter c);
};

} // namespace Data
} // namespace Ultima2
} // namespace Ultima

#endif
