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

#ifndef ULTIMA_ULTIMA3_DATA_TOWNS_BATTLE_H
#define ULTIMA_ULTIMA3_DATA_TOWNS_BATTLE_H

#include "common/array.h"
#include "ultima/ultima3/data/towns_combat.h"
#include "ultima/ultima3/data/towns_party.h"

namespace Ultima {
namespace Ultima3 {
namespace Data {

/** Member of the party or monster in the arena */
struct TownsFighter {
	int _x = -1;
	int _y = -1;
	int _sprite = 0;			// First one of two
	bool _isSecondPicture = false;
	int _hits = 0;				// Only for monsters

	bool isThere() const { return _y >= 0; }
	bool isAt(int x, int y) const { return isThere() && _x == x && _y == y; }
};

enum TownsFighterMove {
	TFIGHTER_MOVED,
	TFIGHTER_ESCAPED,
	TFIGHTER_NO_WAY,
	TFIGHTER_BLOCKED		// By a monster
};

/** What a monster does, besides moving */
enum TownsMonsterTurn {
	TTURN_NOTHING,
	TTURN_ATTACK,
	TTURN_ATTACK_FROM_AFAR,
	TTURN_SHOOT
};

/** Fighters and rules of a combat. The first fighters are the party. */
class TownsBattle {
public:
	static const int kNobody = -1;
	static const int kFighters = TOWNS_PARTY_SIZE + TOWNS_COMBAT_MONSTERS;

	bool _canDispel = true;		// The spells against orcs and skeletons work once

	/** Load the arenas. Returns false if that fails. */
	bool load();
	/** Without isFull each monster is only there in some cases */
	void start(int type, TownsArena arena, bool isFull, const TownsParty &party);
	void clear() { _type = TMONSTER_NONE; }
	bool isActive() const { return _type != TMONSTER_NONE; }

	int type() const { return _type; }
	byte getTile(int x, int y) const;
	static bool isInside(int x, int y);
	const TownsFighter &fighter(int index) const { return _fighters[index]; }
	bool hasMembers() const;
	bool hasMonsters() const;
	/** Return the index of the fighter there, or kNobody */
	int findMember(int x, int y) const;
	int findMonster(int x, int y) const;

	void remove(int index);
	/** Let the pictures of some fighters change */
	void animate();

	TownsFighterMove moveMember(int index, int deltaX, int deltaY);
	/** Whether a member hits with a weapon */
	static bool isHit(const TownsCharacter &c);
	static int getDamage(const TownsCharacter &c, int weapon);
	/** Take hits. A negative amount kills. Returns whether the monster is dead. */
	bool damageMonster(int index, int amount);
	void weakenMonsters();
	int getExperience(int count) const;

	/**
	 * Turn of a monster. Sets who is attacked, and the direction to shoot.
	 */
	TownsMonsterTurn moveMonster(int index, const TownsParty &party, int &target,
		int &deltaX, int &deltaY);
	int getMonsterDamage(const TownsCharacter &c) const;

private:
	static const int kWeakHits = 5;

	Common::Array<byte> _arenas;
	TownsArena _arena = TARENA_GRASS;
	int _type = TMONSTER_NONE;
	TownsFighter _fighters[kFighters];

	/** The pirates fight like thieves */
	const TownsMonsterInfo &getInfo() const;
	int getMonsterHits() const;
	void placeMonster(int index, const TownsPosition &pos);
	int findNearestMember(int x, int y) const;
	bool canMonsterEnter(int x, int y) const;
};

} // namespace Data
} // namespace Ultima3
} // namespace Ultima

#endif
