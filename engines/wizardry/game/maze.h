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

#ifndef WIZARDRY_GAME_MAZE_H
#define WIZARDRY_GAME_MAZE_H

#include "common/serializer.h"
#include "wizardry/game/party.h"
#include "wizardry/game/random.h"
#include "wizardry/game/rules.h"
#include "wizardry/data/message_data.h"

namespace Wizardry {

struct ScenarioData;

enum Facing {
	kNorth, kEast, kSouth, kWest
};

enum Wall {
	kOpen, kWall, kDoor, kHiddenDoor
};

enum SquareType {
	kSquareNormal, kSquareStairs, kSquarePit, kSquareChute, kSquareSpinner,
	kSquareDark, kSquareTransfer, kSquareDamage, kSquareElevator, kSquareRock,
	kSquareFizzle, kSquareSpecial, kSquareEncounter
};

/**
 * One level of the maze of Wizardry I to IV. A level is 20 x 20 squares
 * and wraps round at its edges. Each square has a wall value for each
 * side and a number from 0 to 15, which says what kind of square it is
 * and gives three numbers whose meaning depends on the kind.
 * PascalFormat reads and writes it as the original's record.
 */
class MazeLevel {
public:
	enum {
		kRecordSize = 894,   ///< the original's record, which saves store
		kSize = 20,
		kKinds = 16,
		kAuxCount = 3,
		kEncounterTables = 3,
		kEncounterFields = 5
	};

private:
	byte _walls[4][kSize][kSize];   ///< by Facing
	bool _fightSquares[kSize][kSize];
	byte _squareIndex[kSize][kSize];
	byte _squareTypes[kKinds];
	int16 _aux[kAuxCount][kKinds];
	int16 _encounters[kEncounterTables][kEncounterFields];
	int _squareAuxIndex = -1;   ///< the kind of square _squareAux stands in for
	int16 _squareAux[kAuxCount] = {};

public:
	MazeLevel();

	bool load(const ScenarioData &scenario, int level);

	/**
	 * Saves or loads the level as it is now: encounters and events that
	 * happen only so many times count down in it, as the original writes
	 * them back into its scenario file
	 */
	void synchronize(Common::Serializer &s);

	/**
	 * The wall of a square on one side, as a Wall value
	 */
	uint wall(int x, int y, int side) const;
	void setWall(int x, int y, int side, uint value);

	/** True for a square of a room with guardians */
	bool isFightSquare(int x, int y) const;
	void setFightSquare(int x, int y, bool fight);

	/** The number, 0 to 15, of the kind of a square */
	uint squareIndex(int x, int y) const;
	void setSquareIndex(int x, int y, uint index);
	uint squareType(uint index) const;
	uint squareTypeAt(int x, int y) const { return squareType(squareIndex(x, y)); }

	/** The three numbers of a kind of square */
	int aux(uint which, uint index) const;
	/** The same, never those of setSquareAux */
	int ownAux(uint which, uint index) const;

	// A level changes while it is played: encounters and events that
	// happen only so many times count down, and their squares turn plain
	void setAux(uint which, uint index, int value);
	void setSquareType(uint index, uint type);

	/**
	 * Wizardry IV, RUNNER 74: numbers that aux() gives for a kind of
	 * square while Werdna stands on one square of it; setAux still
	 * changes the kind's own. Not saved with the level.
	 */
	void setSquareAux(uint index, int aux0, int aux1, int aux2);
	void clearSquareAux() { _squareAuxIndex = -1; }

	/**
	 * A number of one of the level's three tables of monsters: first
	 * monster, step, most steps, range, chance in percent of each step
	 */
	int encounterTable(uint table, uint field) const;
	void setEncounterTable(uint table, uint field, int value);
};

/**
 * Which squares of a level still have their guardians. Every room is
 * guarded when the party comes to the level; the guardians of a room are
 * fought once, on stepping into it.
 */
class RoomFights {
private:
	bool _pending[MazeLevel::kSize][MazeLevel::kSize];
	bool _visited[MazeLevel::kSize][MazeLevel::kSize];

	void visit(const MazeLevel &level, int x, int y, uint wall);

public:
	RoomFights();

	/**
	 * Coming to a level, it is decided afresh which rooms are guarded:
	 * up to sixteen rooms picked at random, and the rooms of all fixed
	 * encounters
	 */
	void reset(const MazeLevel &level, Dice &dice);

	/** Guards every square within a distance of a place, but not the place itself */
	void arm(int x, int y, int distance);

	bool isPending(int x, int y) const { return _pending[x][y]; }

	/**
	 * Clears the room a square belongs to: every square reached from it
	 * through open sides. Walls and doors end a room, and so do the
	 * squares of fixed encounters.
	 */
	void clearRoom(const MazeLevel &level, int x, int y);
};

/**
 * The squares of each level the party has stood on, for the automap of
 * Llylgamyn Saga: one bit per square, square (x, y) at bit x + 20 * y.
 * Kept for the whole game, not for a party.
 */
class ExploredMap {
public:
	enum {
		kMaxLevels = 64,
		kBytesPerLevel = (MazeLevel::kSize * MazeLevel::kSize + 7) / 8
	};

	ExploredMap() { clear(); }

	void clear();

	/** Level from 1; other levels, as the castle, are not kept */
	void mark(int level, int x, int y);
	bool isKnown(int level, int x, int y) const;

	/** The bits of the first levelCount levels */
	void synchronize(Common::Serializer &s, uint levelCount);

private:
	byte _bits[kMaxLevels][kBytesPerLevel];
};

enum EncounterKind {
	kEncounterNone = -1,
	kEncounterCorridor = 0,   ///< wandering monsters
	kEncounterRoom = 1,       ///< in a room already cleared: twice the gold
	kEncounterGuardians = 2   ///< the guardians of a room, with their chest
};

/**
 * Where the party is, and what lasts while it is in the maze
 */
struct MazeState {
	int16 x = 0, y = 0;
	int16 level = 1;         ///< 1 is the first level below the castle
	int16 facing = kNorth;
	int16 lightDuration = 0;       ///< counts down with every drawing of the view
	int16 monstersIdentified = 0;  ///< the same
	int16 acBonus = 0;             ///< taken off everyone's armour class
	bool spellsFizzle = false;
	bool randomPosition = false;   ///< after a teleporter: put down on a plain square
	bool alarm = false;            ///< an alarm rang: a fight follows at once

	/** Wizardry IV, globals 42, 41, 40: the square the party came from */
	int16 previousX = 0, previousY = 0, previousLevel = 1;

	/**
	 * The deepest level, where the last fight of the scenario is: no
	 * friendly monsters there, and MALOR cannot go to it. It is the
	 * number of levels of the scenario.
	 */
	int16 lastLevel = 10;

	bool toTown = false;   ///< MALOR in camp came out at the castle: back to town

	/** Those of the release, taken on entering the maze */
	Rules rules;

	/** Wizardry III numbers its levels from the bottom up */
	bool isAbove(int first, int second) const {
		return rules.scenario == 3 ? first > second : first < second;
	}

	/**
	 * Wizardry II: a bit for each piece of the Knight of Diamonds some
	 * character has; the guardian of such a piece no longer comes. Below
	 * zero in the other games.
	 */
	int16 knightPieces = -1;

	/**
	 * Where the party is and what lasts, for a save made in the maze. The
	 * rules, the last level and the knight's pieces are set on entering.
	 */
	void synchronize(Common::Serializer &s);
};

/**
 * Rules for walking in the maze
 */
class Maze {
public:
	/**
	 * Moves a position sideways and forward as seen from a facing; the
	 * level wraps round
	 */
	static void offset(int &x, int &y, int facing, int right, int forward);
	/** The same without wrapping round, for Wizardry V's levels of blocks */
	static void shift(int &x, int &y, int facing, int right, int forward);

	/**
	 * One step forward. Only a plain wall stops the party: doors, hidden
	 * ones too, are walked through.
	 * @returns false if a wall is in the way
	 */
	static bool forward(MazeState &state, const MazeLevel &level);

	/**
	 * Turns by quarter turns to the right: 1 right, 2 about, 3 left
	 */
	static void turn(MazeState &state, int by);

	/**
	 * What comes after every step: for each member, one time in eight,
	 * poison hurts and items that heal do so
	 */
	static void poisonAndRegen(Party &party, Dice &dice);

	/**
	 * A pit or another square that hurts. Each member not dead is hit
	 * unless nimble enough; deeper levels are harder to escape.
	 * @param index  The number of the kind of the square
	 */
	static void squareDamage(Party &party, const MazeLevel &level, uint index, int mazeLevel, Dice &dice);

	/**
	 * Leaving the party where it stands: every member is marked as lying
	 * at that place, and the party is empty afterwards
	 */
	static void quitHere(Party &party, const MazeState &state);

	/** True if anyone in the party can still walk, or sleeps or cowers where that counts */
	static bool anyoneAlive(const Party &party, const MazeState &state);

	// ---- a party left in the maze

	/**
	 * The characters a party left in the maze can be restarted with:
	 * those in good health who lie in the maze, at most 20
	 */
	static Common::Array<uint> outCharacters(const Party &party);

	/**
	 * Puts together the party of a character left in the maze: everyone
	 * in good health who lies at the same place joins, up to six, and the
	 * party is there again, facing north.
	 * @param party  An empty party
	 */
	static void restartParty(Party &party, uint rosterIndex, MazeState &state);

	/**
	 * The characters lying in the room the party stands in: every square
	 * reached through open sides counts. At most five.
	 * @param passes  If given, how many passes over the level the search
	 *                of the room took
	 */
	static Common::Array<uint> bodiesHere(const Party &party, const MazeLevel &level, const MazeState &state,
		uint *passes = nullptr);

	/**
	 * A character found lying in the maze joins the party as it is
	 * @returns false if the party is full
	 */
	static bool pickUp(Party &party, uint rosterIndex);

	/**
	 * KANDI: where the body of a character lies. The first line is "^ IS...".
	 */
	static Common::Array<Common::String> locateBody(const MessageData &messages, const Party &party,
		const Common::String &name);

	/**
	 * DUMAPIC: which way the party faces, and where it is from the stairs
	 * to the castle
	 */
	static Common::Array<Common::String> position(const MessageData &messages, const MazeState &state);

	enum MalorResult {
		kMalorMoved,        ///< somewhere else in the maze
		kMalorBounced,      ///< not to the last level: back where the party was
		kMalorToCastle,     ///< level 0 at the stairs: home
		kMalorMoat,         ///< level 0 elsewhere: those who fail an agility roll drown
		kMalorAboveGround,  ///< above the city (III: the volcano): everyone dies
		                    ///< (III: is lost), and is home
		kMalorRock,         ///< outside the maze: everyone is lost
		kMalorForbidden     ///< Wizardry III: a level the party may not enter; home
	};

	/**
	 * MALOR cast in camp: the party moves by the steps chosen. The
	 * position and the party are changed as the result says.
	 * @param lines  Receives what is told of it
	 */
	static MalorResult malor(const MessageData &messages, Party &party, MazeState &state, int east, int north, int up,
		Dice &dice, Common::Array<Common::String> &lines);

	/**
	 * A fixed encounter on the party's square, if it is still there: its
	 * guardians are met as long as the room has not been cleared. Some
	 * are there only so many times.
	 * @returns the monster, or -1 for no fight
	 */
	static int fixedEncounter(MazeLevel &level, const MazeState &state, RoomFights &rooms, Dice &dice);

	/**
	 * The party is wiped out: everyone is dead at least, loses half the
	 * gold and, by luck, items; the bodies lie where they fell, unless
	 * they are lost altogether, which is likelier the deeper it happened.
	 * The party is empty afterwards.
	 */
	static void wipedOut(Party &party, const MazeState &state, Dice &dice);

	enum Goal {
		kGoalNone,
		kGoalAmulet,   ///< Wizardry I: Werdna's amulet, item 94
		kGoalStaff,    ///< Wizardry II: the Staff of Gnilda, item 124, by one alone
		kGoalOrb,      ///< Wizardry III: the Orb of Earithin, item 1, if it is given up
		kGoalSorn      ///< Wizardry V: item 131, the Sorn slain
	};

	/**
	 * The party comes back to the castle. Those who cannot walk leave the
	 * party, to wait for the temple.
	 * @returns true if the goal was brought back; the item is taken away,
	 * and the party rewarded
	 */
	static bool returnToTown(Party &party, Goal goal);

	/** Wizardry III: the orb is given up; a broken item is left in its place */
	static void surrenderOrb(Party &party);

	/** Wizardry III: the Star of Llylgamyn, with a point of piety */
	static void awardStar(Character &c);

	/**
	 * Wizardry III: whether the party may come to the level it is on.
	 * Levels 2 and 4 are closed to evil, 3 and 5 to good; level 6 wants
	 * someone not neutral and the orb or a crystal.
	 */
	static bool mayEnter(const Party &party, const MazeState &state);

	/**
	 * Picks the monster of an encounter from the level's tables: the
	 * first table three times in four, tougher monsters now and then
	 */
	static int pickMonster(const MazeLevel &level, Dice &dice);

	/**
	 * Whether a step brings a fight, and of what kind: the guardians of a
	 * room not yet cleared for certain; otherwise about one step in a
	 * hundred anywhere, and one in eight in a room
	 */
	static EncounterKind encounter(const MazeLevel &level, const MazeState &state,
		const RoomFights &rooms, Dice &dice);
};

} // End of namespace Wizardry

#endif
