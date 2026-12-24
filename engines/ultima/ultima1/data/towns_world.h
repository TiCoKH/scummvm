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

#ifndef ULTIMA_ULTIMA1_DATA_TOWNS_WORLD_H
#define ULTIMA_ULTIMA1_DATA_TOWNS_WORLD_H

#include "common/array.h"
#include "ultima/ultima1/data/towns_roster.h"

namespace Ultima {
namespace Ultima1 {
namespace Data {

enum TownsTile {
	TTILE_WATER = 1,
	TTILE_GRASS = 2,
	TTILE_WOODS = 3,
	TTILE_MOUNTAINS = 5,
	TTILE_DUNGEON = 6,
	TTILE_CITY = 7,
	TTILE_CASTLE = 8,
	TTILE_COAST = 10,
	TTILE_LANDMARK = 13,
	TTILE_FIRST_SHORE = 18,
	TTILE_LAST_SHORE = 32,
	TTILE_FIRST_MONSTER = 0x8b,
	TTILE_LAST_MONSTER = 0x99,
	TTILE_FIRST_VEHICLE = 0xa5,
	TTILE_LAST_VEHICLE = 0xab
};

enum TownsVehicle {
	TVEHICLE_FOOT = 0,
	TVEHICLE_HORSE = 1,
	TVEHICLE_CART = 2,
	TVEHICLE_RAFT = 3,
	TVEHICLE_FRIGATE = 4,
	TVEHICLE_AIRCAR = 5,
	TVEHICLE_SHUTTLE = 6,
	TVEHICLE_TIME_MACHINE = 7
};

/** Result of a step, in the order of the game's messages */
enum TownsMoveResult {
	TMOVE_WATER = 0,
	TMOVE_MOUNTAINS = 1,
	TMOVE_AIRCAR_WOODS = 2,
	TMOVE_FRIGATE_LAND = 3,
	TMOVE_RAFT_LAND = 4,
	TMOVE_MONSTER = 5,
	TMOVE_VEHICLE = 6,
	TMOVE_SILENT = 7,			// Not possible, without a message
	TMOVE_OK = 8
};

struct TownsEntity {
	int _tile;
	int _x;
	int _y;
	int _sprite;
	int _hits;
};

/**
 * Overworld of the FM Towns version. Its map has other tile numbers than the
 * DOS one, as it has separate tiles for the shores.
 */
class TownsWorld {
public:
	/** Load the map and put the character's vehicles in it */
	bool load(const TownsCharacter &character);

	/**
	 * Store the vehicles in the character, which saves them. The one in use
	 * is left where the character is.
	 */
	void storeVehicles(TownsCharacter &character) const;

	/** Terrain at a position, which wraps around the edges */
	byte getTerrain(int x, int y) const;
	/** Tile of the entity at a position, or else the terrain */
	int getTile(int x, int y) const;
	const Common::Array<TownsEntity> &entities() const { return _entities; }
	/** Vehicle or monster at a position, or nullptr */
	TownsEntity *findEntity(int x, int y);
	void removeEntity(int x, int y);

	/** Board the vehicle at the character's position, if there is one */
	bool boardVehicle(TownsCharacter &character);
	/** Leave the vehicle in use, unless this isn't a place for it */
	bool leaveVehicle(TownsCharacter &character);

	/** Vehicles that a city sells, if there is a place for them next to it */
	Common::Array<int> getVehicleGoods(int cityX, int cityY, int turnCount) const;
	/** Put a new vehicle next to the city */
	void deliverVehicle(int vehicle, int cityX, int cityY);
	/** Put a time machine in the northwest of the world */
	void deliverTimeMachine();
	/** Vehicles of one kind that the character has, with the one in use */
	int countVehicles(int vehicle, const TownsCharacter &character) const;

	TownsMoveResult checkMove(int x, int y, int vehicle) const;

	/** Sometimes add a monster out of sight, unless there are enough of them */
	void spawnMonster(const TownsCharacter &character);
	/** Move a monster towards the character, if it can keep up */
	void moveMonster(uint index, const TownsCharacter &character);
	/** Remove a monster that could attack. Returns false if there is none. */
	bool removeAttacker(int x, int y);
	void removeMonsters(int continent);
	/** How far a monster can attack, or 0 if the position is too far away */
	static int getReach(const TownsEntity &monster, int x, int y);
	/** For the damage by a monster, and the reward for destroying an entity */
	static int getPower(int tile);

	static int wrapX(int x);
	static int wrapY(int y);
	/** One of the four continents */
	static int getContinent(int x, int y);
	static bool isWater(int tile);
	static bool isVehicle(int tile);
	static bool isMonster(int tile);
	/** Sprite of a vehicle facing east. The one facing west is 2 higher. */
	static int getVehicleSprite(int vehicle);

private:
	static const int kMaxMonsters = 11;

	Common::Array<byte> _map;
	Common::Array<TownsEntity> _entities;

	/** Find a place for a new vehicle next to a city */
	bool findParkingPlace(int vehicle, int cityX, int cityY, int &x, int &y) const;
	void addVehicle(int vehicle, int x, int y, int hits = 0);
	void addEntity(int tile, int x, int y, int sprite, int hits);
	bool stepMonster(TownsEntity &monster, int deltaX, int deltaY, int vehicle);
	/** Monsters stay away from the borders between the continents */
	static bool isInland(int x, int y);
	static void storeVehicle(TownsCharacter &character, int index, int tile, int x, int y);
};

} // namespace Data
} // namespace Ultima1
} // namespace Ultima

#endif
