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

#ifndef ULTIMA_ULTIMA1_DATA_TOWNS_LOCATION_H
#define ULTIMA_ULTIMA1_DATA_TOWNS_LOCATION_H

#include "common/array.h"

namespace Ultima {
namespace Ultima1 {
namespace Data {

constexpr int TOWNS_MAX_PEOPLE = 15;

enum TownsPersonType {
	TPERSON_NONE = 0,
	TPERSON_GUARD = 17,
	TPERSON_JESTER = 19,		// The bard in the cities
	TPERSON_KING = 20,
	TPERSON_MERCHANT = 21,
	TPERSON_PRINCESS = 22,
	TPERSON_WENCH = 50
};

struct TownsPerson {
	int _type;
	int _x;
	int _y;
	int _hits;
	int _sprite;
};

/** Landmarks of the world, in the order of their numbers */
enum TownsLandmark {
	TLANDMARK_NONE = -1,
	TLANDMARK_PILLARS_OF_PROTECTION,
	TLANDMARK_TOWER_OF_KNOWLEDGE,
	TLANDMARK_PILLARS_OF_THE_ARGONAUTS,
	TLANDMARK_PILLAR_OF_OZYMANDIAS,
	TLANDMARK_SIGN_POST,
	TLANDMARK_SOUTHERN_SIGN_POST,
	TLANDMARK_EASTERN_SIGN_POST,
	TLANDMARK_GRAVE_OF_THE_LOST_SOUL
};

/** What is at a position in a city or castle */
enum TownsObstacle {
	TOBSTACLE_NONE,
	TOBSTACLE_WALL,			// Also water and outside of the map
	TOBSTACLE_PERSON
};

/**
 * City or castle of the FM Towns version. The 32 cities share eight maps and
 * the eight castles two, which are all in one file.
 */
class TownsLocation {
public:
	/**
	 * Number of the city (1 to 32), castle (33 to 40), landmark (41 to 48)
	 * or dungeon (49 to 84) there, or 0
	 */
	static int find(int worldX, int worldY);
	static bool isCastle(int number) {
		return number > kCities && number <= kCities + kCastles;
	}
	static bool isDungeon(int number) { return number > kCities + kCastles + kLandmarks; }
	/** Landmark with a number from find(), or TLANDMARK_NONE */
	static TownsLandmark getLandmark(int number) {
		return number > kCities + kCastles && !isDungeon(number) ?
			(TownsLandmark)(number - kCities - kCastles - 1) : TLANDMARK_NONE;
	}

	/** Load the map and put the people in it */
	bool enter(int number);
	void leave();
	bool isActive() const { return _number != 0; }
	bool isInCastle() const { return isCastle(_number); }

	/** Number of the city's shops (0 to 7), for their names and goods */
	int shopIndex() const { return _mapIndex - kCastleMaps; }

	/** Number of the castle (0 to 7), for its quest */
	int castleIndex() const { return _number - kCities - 1; }

	int startX() const;
	int startY() const;

	byte getTile(int x, int y) const;
	bool isOutside(int x, int y) const { return getTile(x, y) == 0; }
	TownsObstacle getObstacle(int x, int y) const;
	bool isPersonNear(TownsPersonType type, int x, int y) const;
	Common::Array<TownsPerson> &people() { return _people; }
	/** Person at a position, or nullptr */
	TownsPerson *findPerson(int x, int y);
	void removePerson(int x, int y);
	/** The first king can't be hurt */
	bool isLordBritish(const TownsPerson &person) const {
		return person._type == TPERSON_KING && castleIndex() == 0;
	}

	/** After an attack by the player the guards strike back */
	bool isHostile() const { return _isHostile; }
	void setHostile() { _isHostile = true; }

	/** Get the key for one of the two doors (0 or 1) in a castle */
	void findKey(int door) { _keyLock = kFirstLock + door; }
	bool hasKey() const { return _keyLock != 0; }
	/** Whether a locked door can be opened from there */
	bool isAtLock(int x, int y) const;
	/** Open the door there. Returns false if the key is for the other one. */
	bool openDoor(int x, int y);

	/** Let the player take a number of things from the castle's storerooms */
	void allowItems(int count) { _allowedItems = count; }
	/** Use up one of these. Returns false if there are none left. */
	bool takeAllowedItem();

private:
	static const int kCities = 32;
	static const int kCastles = 8;
	static const int kLandmarks = 8;
	static const int kCastleMaps = 2;
	static const int kCityMaps = 8;
	static const int kRowsPerMap = 30;
	static const int kFirstLock = 0x49;	// Tile below the door

	Common::Array<byte> _map;
	Common::Array<TownsPerson> _people;
	int _number = 0;
	int _mapIndex = 0;		// Castles first
	bool _isHostile = false;
	int _keyLock = 0;		// Tile where the key fits, or 0
	int _allowedItems = 0;
};

} // namespace Data
} // namespace Ultima1
} // namespace Ultima

#endif
