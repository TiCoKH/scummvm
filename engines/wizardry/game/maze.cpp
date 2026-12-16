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

#include "wizardry/game/maze.h"
#include "wizardry/data/scenario_data.h"
#include "wizardry/data/format/pascal_format.h"
#include "wizardry/game/specials.h"

namespace Wizardry {

// Squares outside the level are those it wraps round to
static int wrap(int n) {
	return ((n % MazeLevel::kSize) + MazeLevel::kSize) % MazeLevel::kSize;
}

MazeLevel::MazeLevel() {
	memset(_walls, 0, sizeof(_walls));
	memset(_fightSquares, 0, sizeof(_fightSquares));
	memset(_squareIndex, 0, sizeof(_squareIndex));
	memset(_squareTypes, 0, sizeof(_squareTypes));
	memset(_aux, 0, sizeof(_aux));
	memset(_encounters, 0, sizeof(_encounters));
}

bool MazeLevel::load(const ScenarioData &scenario, int level) {
	if (level < 1 || level > (int)scenario.levels.size())
		return false;
	*this = scenario.levels[level - 1];
	return true;
}

void MazeLevel::synchronize(Common::Serializer &s) {
	byte record[kRecordSize];
	if (s.isSaving())
		PascalFormat::writeLevel(*this, record);
	s.syncBytes(record, kRecordSize);
	if (s.isLoading())
		PascalFormat::readLevel(record, *this);
}

uint MazeLevel::wall(int x, int y, int side) const {
	return _walls[side & 3][wrap(x)][wrap(y)];
}

void MazeLevel::setWall(int x, int y, int side, uint value) {
	_walls[side & 3][wrap(x)][wrap(y)] = value & 3;
}

bool MazeLevel::isFightSquare(int x, int y) const {
	return _fightSquares[wrap(x)][wrap(y)];
}

void MazeLevel::setFightSquare(int x, int y, bool fight) {
	_fightSquares[wrap(x)][wrap(y)] = fight;
}

uint MazeLevel::squareIndex(int x, int y) const {
	return _squareIndex[wrap(x)][wrap(y)];
}

void MazeLevel::setSquareIndex(int x, int y, uint index) {
	_squareIndex[wrap(x)][wrap(y)] = index & 15;
}

uint MazeLevel::squareType(uint index) const {
	return _squareTypes[index & 15];
}

int MazeLevel::aux(uint which, uint index) const {
	if ((int)index == _squareAuxIndex && which < kAuxCount)
		return _squareAux[which];
	return ownAux(which, index);
}

int MazeLevel::ownAux(uint which, uint index) const {
	return which < kAuxCount ? _aux[which][index & 15] : 0;
}

void MazeLevel::setAux(uint which, uint index, int value) {
	if (which < kAuxCount)
		_aux[which][index & 15] = (int16)value;
}

void MazeLevel::setSquareAux(uint index, int aux0, int aux1, int aux2) {
	_squareAuxIndex = index;
	_squareAux[0] = aux0;
	_squareAux[1] = aux1;
	_squareAux[2] = aux2;
}

void MazeLevel::setSquareType(uint index, uint type) {
	_squareTypes[index & 15] = type & 15;
}

int MazeLevel::encounterTable(uint table, uint field) const {
	return (table < kEncounterTables && field < kEncounterFields) ? _encounters[table][field] : 0;
}

void MazeLevel::setEncounterTable(uint table, uint field, int value) {
	if (table < kEncounterTables && field < kEncounterFields)
		_encounters[table][field] = (int16)value;
}

int Maze::pickMonster(const MazeLevel &level, Dice &dice) {
	uint table = 0;
	while (dice.roll(4) == 2 && table < 2)
		++table;

	const int first = level.encounterTable(table, 0), step = level.encounterTable(table, 1);
	const int maxSteps = level.encounterTable(table, 2), range = level.encounterTable(table, 3);
	const int stepChance = level.encounterTable(table, 4);

	int steps = 0;
	while ((int)dice.roll(100) < stepChance && steps < maxSteps)
		++steps;

	return first + step * steps + dice.roll(MAX(range, 1));
}

EncounterKind Maze::encounter(const MazeLevel &level, const MazeState &state,
		const RoomFights &rooms, Dice &dice) {
	const bool room = level.isFightSquare(state.x, state.y);
	const bool wandering = dice.roll(99) == 35;

	if (rooms.isPending(state.x, state.y))
		return kEncounterGuardians;
	if (wandering)
		return room ? kEncounterRoom : kEncounterCorridor;
	if (room && dice.roll(8) == 3)
		return kEncounterRoom;
	return kEncounterNone;
}

RoomFights::RoomFights() {
	memset(_pending, 0, sizeof(_pending));
	memset(_visited, 0, sizeof(_visited));
}

// Marks the squares of a room: those of a room joined through open sides
static void floodRoom(const MazeLevel &level, bool marked[MazeLevel::kSize][MazeLevel::kSize], int x, int y) {
	x = (x + MazeLevel::kSize) % MazeLevel::kSize;
	y = (y + MazeLevel::kSize) % MazeLevel::kSize;
	if (marked[x][y] || !level.isFightSquare(x, y))
		return;

	marked[x][y] = true;
	if (level.wall(x, y, kNorth) == kOpen)
		floodRoom(level, marked, x, y + 1);
	if (level.wall(x, y, kEast) == kOpen)
		floodRoom(level, marked, x + 1, y);
	if (level.wall(x, y, kSouth) == kOpen)
		floodRoom(level, marked, x, y - 1);
	if (level.wall(x, y, kWest) == kOpen)
		floodRoom(level, marked, x - 1, y);
}

void RoomFights::reset(const MazeLevel &level, Dice &dice) {
	const int total = MazeLevel::kSize * MazeLevel::kSize;
	memset(_pending, 0, sizeof(_pending));

	for (int room = 0; room < 16; ++room) {
		// A room square not yet marked, searching on from a place at random
		const int start = dice.roll(total);
		int found = -1;
		for (int n = 0; n < total && found < 0; ++n) {
			const int at = (start + n) % total;
			if (level.isFightSquare(at / MazeLevel::kSize, at % MazeLevel::kSize) &&
					!_pending[at / MazeLevel::kSize][at % MazeLevel::kSize])
				found = at;
		}
		if (found < 0)
			break;

		floodRoom(level, _pending, found / MazeLevel::kSize, found % MazeLevel::kSize);
	}

	// The rooms of the fixed encounters are always guarded. A fixed
	// encounter outside any room guards its own square.
	for (int x = 0; x < MazeLevel::kSize; ++x) {
		for (int y = 0; y < MazeLevel::kSize; ++y) {
			if (level.squareTypeAt(x, y) != kSquareEncounter)
				continue;
			if (level.isFightSquare(x, y))
				floodRoom(level, _pending, x, y);
			else
				_pending[x][y] = true;
		}
	}
}

void RoomFights::arm(int x, int y, int distance) {
	for (int dx = -distance; dx <= distance; ++dx) {
		for (int dy = -distance; dy <= distance; ++dy)
			_pending[(x + dx + MazeLevel::kSize * 2) % MazeLevel::kSize][(y + dy + MazeLevel::kSize * 2) % MazeLevel::kSize] = true;
	}
	_pending[x][y] = false;
}

void RoomFights::visit(const MazeLevel &level, int x, int y, uint wall) {
	if (wall != kOpen)
		return;

	x = (x + MazeLevel::kSize) % MazeLevel::kSize;
	y = (y + MazeLevel::kSize) % MazeLevel::kSize;
	if (_visited[x][y] || level.squareTypeAt(x, y) == kSquareEncounter)
		return;

	_visited[x][y] = true;
	_pending[x][y] = false;

	visit(level, x, y + 1, level.wall(x, y, kNorth));
	visit(level, x + 1, y, level.wall(x, y, kEast));
	visit(level, x, y - 1, level.wall(x, y, kSouth));
	visit(level, x - 1, y, level.wall(x, y, kWest));
}

void RoomFights::clearRoom(const MazeLevel &level, int x, int y) {
	memset(_visited, 0, sizeof(_visited));
	visit(level, x, y, kOpen);
}

void ExploredMap::clear() {
	memset(_bits, 0, sizeof(_bits));
}

void ExploredMap::mark(int level, int x, int y) {
	if (level < 1 || level > kMaxLevels || x < 0 || x >= MazeLevel::kSize || y < 0 || y >= MazeLevel::kSize)
		return;
	const int bit = x + MazeLevel::kSize * y;
	_bits[level - 1][bit / 8] |= 1 << (bit % 8);
}

bool ExploredMap::isKnown(int level, int x, int y) const {
	if (level < 1 || level > kMaxLevels || x < 0 || x >= MazeLevel::kSize || y < 0 || y >= MazeLevel::kSize)
		return false;
	const int bit = x + MazeLevel::kSize * y;
	return (_bits[level - 1][bit / 8] >> (bit % 8)) & 1;
}

void ExploredMap::synchronize(Common::Serializer &s, uint levelCount) {
	if (s.isLoading())
		clear();
	for (uint i = 0; i < levelCount; ++i) {
		if (i < kMaxLevels) {
			s.syncBytes(_bits[i], kBytesPerLevel);
		} else {
			byte skip[kBytesPerLevel] = {};
			s.syncBytes(skip, kBytesPerLevel);
		}
	}
}

void MazeState::synchronize(Common::Serializer &s) {
	s.syncAsSint16LE(x);
	s.syncAsSint16LE(y);
	s.syncAsSint16LE(level);
	s.syncAsSint16LE(facing);
	s.syncAsSint16LE(lightDuration);
	s.syncAsSint16LE(monstersIdentified);
	s.syncAsSint16LE(acBonus);
	s.syncAsByte(spellsFizzle);
	s.syncAsByte(alarm);
}

void Maze::offset(int &x, int &y, int facing, int right, int forward) {
	shift(x, y, facing, right, forward);
	x = (x + MazeLevel::kSize) % MazeLevel::kSize;
	y = (y + MazeLevel::kSize) % MazeLevel::kSize;
}

void Maze::shift(int &x, int &y, int facing, int right, int forward) {
	switch (facing & 3) {
	case kNorth:
		x += right;
		y += forward;
		break;
	case kEast:
		x += forward;
		y -= right;
		break;
	case kSouth:
		x -= right;
		y -= forward;
		break;
	default:
		x -= forward;
		y += right;
		break;
	}
}

bool Maze::forward(MazeState &state, const MazeLevel &level) {
	if (level.wall(state.x, state.y, state.facing) == kWall)
		return false;

	int x = state.x, y = state.y;
	offset(x, y, state.facing, 0, 1);
	state.x = x;
	state.y = y;
	return true;
}

void Maze::turn(MazeState &state, int by) {
	state.facing = (state.facing + by) & 3;
}

void Maze::poisonAndRegen(Party &party, bool everyStep, Dice &dice,
		Common::Array<uint> *died) {
	for (uint i = 0; i < party.size(); ++i) {
		Character &c = party.member(i);
		if (!everyStep && dice.roll(8) != 0)
			continue;

		if (c.poison > 0)
			c.hp -= (c.hp < 51) ? c.poison : c.hp / 10;
		c.hp += c.healPoints;

		if (c.hp < 1) {
			c.poison = 0;
			if (c.status < kStatusDead) {
				c.hp = 0;
				c.status = kStatusDead;
				if (died)
					died->push_back(i);
			}
		} else {
			c.hp = MIN(c.hp, c.hpMax);
		}
	}
}

void Maze::squareDamage(Party &party, const MazeLevel &level, uint index, int mazeLevel, Dice &dice) {
	const int bonus = level.aux(0, index), sides = level.aux(1, index), count = level.aux(2, index);

	for (uint i = 0; i < party.size(); ++i) {
		Character &c = party.member(i);
		if (c.status >= kStatusDead)
			continue;
		if (c.attributes[kAgility] >= (int)dice.roll(25) + mazeLevel)
			continue;

		int damage = bonus;
		for (int d = 0; d < count; ++d)
			damage += dice.roll(MAX(sides, 1)) + 1;

		c.hp -= damage;
		// Below zero, not at zero: the original leaves a member alive
		// with no hit points
		if (c.hp < 0) {
			c.hp = 0;
			c.status = kStatusDead;
		}
	}
}

void Maze::quitHere(Party &party, const MazeState &state) {
	for (uint i = 0; i < party.size(); ++i) {
		Character &c = party.member(i);
		c.lostPosition = state.x * 100 + state.y;
		c.lostLevel = state.level;
	}

	// Emptying the party clears "with a party" for everyone
	while (party.size())
		party.remove(party.size() - 1);
}

int Maze::fixedEncounter(MazeLevel &level, const MazeState &state, RoomFights &rooms, Dice &dice) {
	const uint index = level.squareIndex(state.x, state.y);
	const int times = level.aux(0, index);

	if (times == 0 || !rooms.isPending(state.x, state.y))
		return -1;

	int monster = level.aux(2, index);
	if (level.aux(1, index) > 1)
		monster += dice.roll(level.aux(1, index));

	// A number above zero is how often it is still there; below, always
	if (times > 0) {
		level.setAux(0, index, times - 1);
		if (times == 1)
			level.setSquareType(index, kSquareNormal);
	}

	rooms.clearRoom(level, state.x, state.y);
	return monster;
}

void Maze::wipedOut(Party &party, const MazeState &state, Dice &dice) {
	for (uint i = 0; i < party.size(); ++i) {
		Character &c = party.member(i);

		if (c.status < kStatusDead)
			c.status = kStatusDead;
		c.hp = 0;
		c.gold /= 2;

		// Each item not cursed is lost unless luck holds; in Wizardry III
		// the special objects always
		for (int item = c.itemCount - 1; item >= 0; --item) {
			const bool special = state.rules.scenario == 3 && c.items[item].id <= Specials::kShipInBottle;
			if (!c.items[item].cursed && ((int)dice.roll(21) > c.attributes[kLuck] || special))
				c.removeItem(item);
		}

		if ((int)dice.roll(50) < state.level) {
			c.status = kStatusLost;
		} else {
			// The body stays, for another party to find
			c.lostPosition = state.x * 100 + state.y;
			c.lostLevel = state.level;
		}
	}

	while (party.size())
		party.remove(party.size() - 1);
}

Maze::MalorResult Maze::malor(const MessageData &messages, Party &party, MazeState &state, int east,
		int north, int up, Dice &dice, Common::Array<Common::String> &lines) {
	enum {
		kMsgRock = 200,
		kMsgAboveGround = 201,   // and the two after it
		kMsgMoat = 204,          // and the one after it
		kMsgBounced = 206,
		kMsgForbidden = 1802,    // and the one after it
	};

	// Wizardry III climbs: up is a higher level number
	const int level = (state.rules.scenario == 3) ? state.level + up : state.level - up;

	// Never to the level of the last fight; in Wizardry II nor to level 2
	if (level == state.lastLevel || (state.rules.scenario == 2 && level == 2)) {
		lines.push_back(messages.get(kMsgBounced));
		return kMalorBounced;
	}

	const int x = state.x + east, y = state.y + north;
	// Wizardry III: more than four levels over the top is the volcano,
	// and below the ground is rock
	const bool climbs = state.rules.scenario == 3;
	const bool volcano = climbs && level > state.lastLevel + 4;

	// Outside the maze. The original lets a place west of the edge
	// through; here it is rock, like the other sides.
	const bool outside = x < 0 || x >= MazeLevel::kSize || y < 0 || y >= MazeLevel::kSize || level > state.lastLevel;
	if ((level > 0 && outside && !volcano) || (climbs && level < 0)) {
		lines.push_back(messages.get(kMsgRock));
		for (uint i = 0; i < party.size(); ++i) {
			party.member(i).inMaze = false;
			party.member(i).status = kStatusLost;
		}
		return kMalorRock;
	}

	state.x = x;
	state.y = y;
	state.level = level;
	if (level > 0 && !volcano) {
		if (mayEnter(party, state))
			return kMalorMoved;
		lines.push_back(messages.get(kMsgForbidden));
		lines.push_back(messages.get(kMsgForbidden + 1));
		state.x = state.y = state.level = 0;
		return kMalorForbidden;
	}

	state.x = state.y = state.level = 0;
	if (level < 0 || volcano) {
		for (int i = 0; i < 3; ++i)
			lines.push_back(messages.get(kMsgAboveGround + i));
		for (uint i = 0; i < party.size(); ++i)
			party.member(i).status = volcano ? kStatusLost : kStatusDead;
		return kMalorAboveGround;
	}

	if (x == 0 && y == 0)
		return kMalorToCastle;

	lines.push_back(messages.get(kMsgMoat));
	lines.push_back(messages.get(kMsgMoat + 1));
	for (uint i = 0; i < party.size(); ++i) {
		Character &c = party.member(i);
		if (c.status < kStatusDead && c.attributes[kAgility] < (int)dice.roll(25))
			c.status = kStatusDead;
	}
	return kMalorMoat;
}

void Maze::surrenderOrb(Party &party) {
	for (uint i = 0; i < party.size(); ++i) {
		Character &c = party.member(i);
		for (int s = 0; s < c.itemCount; ++s) {
			if (c.items[s].id == Specials::kOrbOfEarithin)
				c.items[s].id = 0;
		}
	}
}

void Maze::awardStar(Character &c) {
	// SHOPS 42 adds 15 in the highest word of the experience
	c.experience = MIN<int64>(c.experience + 1500000000LL, 999999999999LL);
	if (c.attributes[kPiety] < 18)
		++c.attributes[kPiety];
	c.honors |= 1 << kHonorStar;
}

bool Maze::mayEnter(const Party &party, const MazeState &state) {
	if (state.rules.scenario != 3)
		return true;

	// The last one who is not neutral decides
	int outlook = kAlignNeutral;
	for (uint i = 0; i < party.size(); ++i) {
		if (party.member(i).alignment != kAlignNeutral)
			outlook = party.member(i).alignment;
	}

	switch (state.level) {
	case 2:
	case 4:
		return outlook != kAlignEvil;
	case 3:
	case 5:
		return outlook != kAlignGood;
	case 6:
		return outlook != kAlignNeutral &&
			(Specials::anyoneCarries(party, Specials::kOrbOfEarithin) ||
			 Specials::anyoneCarries(party, Specials::kNeutralCrystal) ||
			 Specials::anyoneCarries(party, Specials::kEvilCrystal) ||
			 Specials::anyoneCarries(party, Specials::kGoodCrystal));
	default:
		return true;
	}
}

bool Maze::returnToTown(Party &party, Goal goal) {
	int winningItem = -1;
	if (goal == kGoalAmulet)
		winningItem = 94;
	else if (goal == kGoalStaff)
		winningItem = 124;
	else if (goal == kGoalSorn)
		winningItem = 131;
	bool won = false;

	for (uint i = 0; i < party.size(); ++i) {
		Character &c = party.member(i);
		for (int item = c.itemCount - 1; item >= 0; --item) {
			if (winningItem >= 0 && c.items[item].id == winningItem) {
				c.removeItem(item);
				won = true;
			}
		}
		// The orb stays until it is given up
		if (goal == kGoalOrb && c.carries(Specials::kOrbOfEarithin))
			won = true;
		// SHOPS 46: the afraid and asleep come round
		if (goal == kGoalSorn && c.status < kStatusParalysed)
			c.status = kStatusOk;
		c.poison = 0;
		c.lostPosition = 0;
		c.lostLevel = 0;
	}

	// The staff counts only if one brought it back alone; that one gives
	// up everything else as well
	if (won && goal == kGoalStaff) {
		won = party.size() == 1;
		if (won) {
			Character &c = party.member(0);
			c.itemCount = 0;
			c.experience = MIN<int64>(c.experience + 300000, 999999999999LL);
			c.honors |= 1 << kHonorGnilda;
		}
	} else if (won && goal == kGoalAmulet) {
		for (uint i = 0; i < party.size(); ++i) {
			Character &c = party.member(i);
			c.experience = MIN<int64>(c.experience + 50000, 999999999999LL);
			c.gold = MIN<int64>(c.gold + 50000, 999999999999LL);
			c.honors |= 1 << kHonorChevron;
		}
	} else if (won && goal == kGoalSorn) {
		// SHOPS 47, the dead too
		for (uint i = 0; i < party.size(); ++i) {
			Character &c = party.member(i);
			c.experience = MIN<int64>(c.experience + 100000, 999999999999LL);
			c.honors |= 1 << kHonorGuardian;
		}
	}

	// Those who cannot walk are left to the care of the temple
	for (int i = (int)party.size() - 1; i >= 0; --i) {
		if (party.member(i).status != kStatusOk)
			party.remove(i);
	}

	return won;
}

Common::Array<uint> Maze::outCharacters(const Party &party) {
	Common::Array<uint> result;

	for (uint i = 0; i < party.rosterSize() && result.size() < Party::kMaxListed; ++i) {
		const Character &c = party.rosterEntry(i);
		if (c.status == kStatusOk && c.lostLevel > 0)
			result.push_back(i);
	}

	return result;
}

void Maze::restartParty(Party &party, uint rosterIndex, MazeState &state) {
	const Character &first = party.rosterEntry(rosterIndex);
	party.add(rosterIndex);

	const Common::Array<uint> out = outCharacters(party);
	for (uint i = 0; i < out.size() && !party.isFull(); ++i) {
		const Character &c = party.rosterEntry(out[i]);
		if (out[i] != rosterIndex && party.memberIndexOf(out[i]) < 0 &&
				c.lostPosition == first.lostPosition && c.lostLevel == first.lostLevel)
			party.add(out[i]);
	}

	state = MazeState();
	state.x = first.lostPosition / 100;
	state.y = first.lostPosition % 100;
	state.level = first.lostLevel;
	state.facing = kNorth;
}

Common::Array<uint> Maze::bodiesHere(const Party &party, const MazeLevel &level, const MazeState &state,
		uint *passes) {
	enum {
		kMaxFound = 5
	};

	// Every square the party could walk to without passing a wall or a door
	bool reached[MazeLevel::kSize][MazeLevel::kSize];
	memset(reached, 0, sizeof(reached));
	reached[state.x][state.y] = true;

	// SPECIALS 7 prints a dot for each pass, the last one too
	if (passes)
		*passes = 0;
	for (bool grew = true; grew;) {
		grew = false;
		if (passes)
			++*passes;
		for (int x = 0; x < MazeLevel::kSize; ++x) {
			for (int y = 0; y < MazeLevel::kSize; ++y) {
				if (!reached[x][y])
					continue;
				for (int side = 0; side < 4; ++side) {
					if (level.wall(x, y, side) != kOpen)
						continue;
					int nx = x, ny = y;
					offset(nx, ny, side, 0, 1);
					if (!reached[nx][ny])
						reached[nx][ny] = grew = true;
				}
			}
		}
	}

	Common::Array<uint> found;
	for (uint i = 0; i < party.rosterSize() && found.size() < kMaxFound; ++i) {
		const Character &c = party.rosterEntry(i);
		const int x = c.lostPosition / 100, y = c.lostPosition % 100;
		if (c.status != kStatusLost && !c.inMaze && c.lostLevel == state.level &&
				x < MazeLevel::kSize && y < MazeLevel::kSize && reached[x][y])
			found.push_back(i);
	}

	return found;
}

bool Maze::pickUp(Party &party, uint rosterIndex) {
	if (party.isFull() || !party.size())
		return false;

	// Found where the party is
	Character &c = party.rosterEntry(rosterIndex);
	const Character &leader = party.member(party.size() - 1);
	c.lostPosition = leader.lostPosition;
	c.lostLevel = leader.lostLevel;
	party.add(rosterIndex);
	return true;
}

static Common::String fillIn(const Common::String &text, char mark, const Common::String &with) {
	Common::String result;
	for (uint i = 0; i < text.size(); ++i) {
		if (text[i] == mark)
			result += with;
		else
			result += text[i];
	}
	return result;
}

Common::Array<Common::String> Maze::locateBody(const MessageData &messages, const Party &party,
		const Common::String &name) {
	enum {
		kMsgInMorgue = 909,
		kMsgInThe = 910,
		kMsgNorth = 911,
		kMsgSouth = 912,
		kMsgEast = 913,
		kMsgWest = 914,
		kMsgOfLevel = 915,
		kMsgIs = 918,
		kMsgNotHere = 919
	};

	Common::Array<Common::String> lines;
	lines.push_back(fillIn(messages.get(kMsgIs), '^', name));

	// Those who are lost for good are not found
	for (uint i = 0; i < party.rosterSize(); ++i) {
		const Character &c = party.rosterEntry(i);
		if (c.name != name || c.status == kStatusLost)
			continue;

		if (c.lostPosition == 0 && c.lostLevel == 0) {
			lines.push_back(messages.get(kMsgInMorgue));
		} else {
			// Only the quarter of the level is told
			const int x = c.lostPosition / 100, y = c.lostPosition % 100;
			lines.push_back(messages.get(kMsgInThe) + messages.get(y < 10 ? kMsgSouth : kMsgNorth) +
				messages.get(x < 10 ? kMsgWest : kMsgEast) +
				fillIn(messages.get(kMsgOfLevel), '^', Common::String::format("%d", c.lostLevel)));
		}
		return lines;
	}

	lines.push_back(messages.get(kMsgNotHere));
	return lines;
}

Common::Array<Common::String> Maze::position(const MessageData &messages, const MazeState &state) {
	enum {
		kMsgPosition = 21,
		kMsgFacing = 22,
		kMsgDirections = 23,
		kMsgPlace = 27      // "! EAST " NORTH # DOWN."
	};

	Common::Array<Common::String> lines;
	lines.push_back(messages.get(kMsgPosition));
	lines.push_back("");
	lines.push_back(fillIn(messages.get(kMsgFacing), '^', messages.get(kMsgDirections + (state.facing & 3))));
	lines.push_back("");

	Common::String place = messages.get(kMsgPlace);
	place = fillIn(place, '!', Common::String::format("%d", state.x));
	place = fillIn(place, '"', Common::String::format("%d", state.y));
	place = fillIn(place, '#', Common::String::format("%d", state.level));
	lines.push_back(place);
	return lines;
}

bool Maze::anyoneAlive(const Party &party, const MazeState &state) {
	const int highest = state.rules.asleepStillStand ? kStatusAsleep : kStatusOk;
	for (uint i = 0; i < party.size(); ++i) {
		if (party.member(i).status <= highest)
			return true;
	}

	return false;
}

} // End of namespace Wizardry
