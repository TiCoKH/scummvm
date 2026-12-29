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

#ifndef WIZARDRY_GAME_BLOCK_WALK_H
#define WIZARDRY_GAME_BLOCK_WALK_H

#include "common/array.h"
#include "common/serializer.h"
#include "wizardry/game/block_maze.h"

namespace Wizardry {

class MessageData;
class Party;
struct Character;
struct Rules;

/** Where the party is in Wizardry V's maze, and what lasts while it is there */
struct BlockMazeState {
	int16 x = 0, y = 0;        ///< globals 11 and 10
	int16 level = 1;           ///< global 9; 0 is the castle
	int16 facing = 0;          ///< global 8: 0 north, turning right adds one
	int16 previousX = 0, previousY = 0, previousLevel = 1;   ///< globals 51 to 56
	int16 light = 0;           ///< global 44: the view is four squares deep, not two
	int16 protectTime = 0;     ///< global 46: the protection ends with it
	int16 protect = 0;         ///< global 47
	int16 identify = 0;        ///< global 43
	int16 levitate = 0;        ///< global 42
	int16 timers[3] = {};      ///< globals 41, 40 and 36, counting down alike
	bool windowsOff = false;   ///< global 30: O)FF
	bool partyShown = true;    ///< global 29: S)TATUS
	uint16 flags[BlockMaze::kLevels][BlockMaze::kFlagWords] = {};   ///< global 988: the levels' flags
	/** Global 1020: the locks of the square's sides (RUNNER 71); 1 and 2 locked, 3 shut */
	uint8 locks[4] = {};
	bool flagsKept = false;    ///< REWARDS 82: a restart brought the level's flags along

	uint16 *levelFlags();
	const uint16 *levelFlags() const;
	void setFlag(uint flag, bool on);

	void synchronize(Common::Serializer &s);
};

/** Wizardry V: what the original writes back into its scenario file */
class BlockLevels {
public:
	enum {
		kPersonSize = 512,
		kMostPeople = 32,
		/** Bit 63 of global 1848 marks the magic word as asked */
		kMostKilled = 63
	};

private:
	BlockMaze _changed[BlockMaze::kLevels];
	bool _isChanged[BlockMaze::kLevels];
	uint16 _flags[BlockMaze::kLevels][BlockMaze::kFlagWords];
	Common::Array<byte> _people[kMostPeople];
	uint64 _killed;

public:
	BlockLevels();

	void reset(const ScenarioData &scenario);

	/** A level as loaded, with what changed on it */
	void apply(BlockMaze &level, int number) const;
	/** REWARDS 11, 12 and 10: a changed level kept; level 8's flags are kept for good with it */
	void keep(const BlockMaze &level, int number, const BlockMazeState &state);
	/** REWARDS 82: the level's flags as kept for good, unless a restart brought them */
	void enterLevel(BlockMazeState &state) const;
	/** Sets a flag of the level the party is on; for good as well if @p kept */
	void setFlag(BlockMazeState &state, uint flag, bool kept);
	/** RUNNER 75: clears, sets or toggles a flag (@p how 0 to 2) */
	void changeFlag(BlockMazeState &state, uint level, uint flag, uint how, bool kept);

	/** A person's record (type 6) as last written back, else as in the scenario */
	bool person(const ScenarioData &scenario, uint number, byte *record) const;
	/** A person's level, or 0 if there is no such person */
	int personLevel(const ScenarioData &scenario, uint number) const;
	/** ROLLER 4: a person's record written back */
	void keepPerson(uint number, const byte *record);

	/** Global 1848: whether a person was killed */
	bool killed(uint number) const;
	/** REWARDS 77: a person killed, unless one of a gang */
	void killPerson(const ScenarioData &scenario, uint number);
	/** SHOPS 11: a person raised in the temple */
	void raisePerson(uint number);

	/** @returns false for a save that does not fit */
	bool synchronize(Common::Serializer &s);
};

/** REWARDS 83: areas of a level, spread through open walls within one block */
class BlockAreas {
public:
	enum Area {
		kAreaFight,        ///< 732: fights may come
		kAreaFightOften,   ///< 860: and come more often
		kAreaUnknown,      ///< 604: not known yet
		kAreaDark,         ///< 476: nothing is seen there
		kAreaCount
	};

private:
	byte _bits[kAreaCount][BlockMaze::kBlocks][BlockMaze::kBlockSize];

	/** REWARDS 84 */
	void fill(const BlockMaze &level, uint block, int bx, int by, uint area, bool often);

public:
	BlockAreas();

	void build(const BlockMaze &level, const Rules &rules);
	bool has(uint area, const BlockMaze &level, int x, int y) const;
	void set(uint area, const BlockMaze &level, int x, int y, bool on);
};

/** Wizardry V (globals 35 and 74): monsters that come after the party, three at most */
struct BlockStalker {
	int16 monster = 0;
	int16 message = 0;     ///< said now and then as it comes near
	int16 life = 0;        ///< commands until it gives up
	int16 delay = 0;       ///< before it sets out
	int16 distance = 0;    ///< steps away; a fight at 0
	int16 direction = 0;   ///< where it comes from
};

/** Rules for walking in the maze of Wizardry V */
class BlockWalk {
public:
	enum {
		kStartX = 129,   ///< SHOPS 36: block 0 of level 1, square 1,1
		kStartY = 129,
		kMaxFound = 10,  ///< REWARDS 14: bodies found at most
		kMaxListed = 20  ///< GAMEUTIL 23: lettered A to T
	};

	/** RUNNER 13: moves a place sideways and forward as seen from a facing */
	static void offset(int &x, int &y, int facing, int right, int forward);

	/** RUNNER 86: a wall of a square; rock all round where no block is */
	static uint wall(const BlockMaze &level, int x, int y, int direction);

	static bool inRock(const BlockMaze &level, int x, int y);

	/** SHOPS 36: the party at the stairs of level 1 */
	static void enter(BlockMazeState &state, Party &party);

	/** RUNNER 83, 61: false if the party ends up in rock */
	static bool step(BlockMazeState &state, const BlockMaze &level);

	/** RUNNER 88: quarter turns to the right */
	static void turn(BlockMazeState &state, int by);

	/** RUNNER 81: what lasts a while runs down with each command */
	static void tickSpells(BlockMazeState &state);

	/** RUNNER 9: nothing gives light in a dark area */
	static void darkness(BlockMazeState &state, const BlockMaze &level, const BlockAreas &areas);

	/** RUNNER 56, after a step: waking, poison and healing, one time in eight each */
	static void upkeep(Party &party, Common::Array<uint> &died);

	/** RUNNER 59: in rock, everyone is lost for good */
	static void lostInRock(Party &party);

	/** RUNNER 63: a random fight, more likely in rooms and behind kicked doors */
	static bool encounterDue(const BlockMaze &level, const BlockAreas &areas, const BlockMazeState &state,
		bool kicked);

	/** RUNNER 58 and 57: the monster from one of the block's encounter tables */
	static int encounterMonster(const BlockMaze &level, const BlockMazeState &state);
	/** RUNNER 57: the monster from encounter table @p table */
	static int tableMonster(const BlockMaze &level, uint table);

	/** RUNNER 51: a BlockBattle::RoomKind */
	static int roomKind(const BlockMaze &level, const BlockAreas &areas, const BlockMazeState &state);

	/** REWARDS 17, 18: the squares reached through open walls, bit y of byte x */
	static uint search(const BlockMaze &level, const BlockMazeState &state, byte reached[BlockMaze::kBlockSize]);

	/** REWARDS 13: who lies on the squares reached, by roster number */
	static Common::Array<uint> bodiesFound(const Party &party, const BlockMaze &level, const BlockMazeState &state,
		const byte reached[BlockMaze::kBlockSize]);

	/** REWARDS 15: one found joins the party, where the last member is */
	static bool pickUp(Party &party, uint rosterIndex);

	/** UTILITIE 13, 14: Q)UIT leaves the party where it is */
	static void quit(Party &party, const BlockMaze &level, const BlockMazeState &state);

	/** GAMEUTIL 23, 24 (1): those out in the maze who can restart, by roster number */
	static Common::Array<uint> outCharacters(const Party &party);

	/** GAMEUTIL 23, 24 (2): those not lost at the place of @p first, it too */
	static Common::Array<uint> samePlace(const Party &party, uint first);

	/** GAMEUTIL 25 and REWARDS 82: a party restarted where it quit */
	static void restart(Party &party, uint first, const Common::Array<uint> &others, const BlockMaze &level,
		BlockMazeState &state);

	/** RUNNER 71, SPECIAL 39: a square of kind 7 sets locks; true if b bit 5 asks for RUNNER 9 */
	static bool exits(const BlockMaze &level, BlockLevels &levels, BlockMazeState &state, uint index);

	/** REWARDS 20: who finds what is there, or -1 */
	static int searchRoll(const Party &party, int base);

	/** REWARDS 22: the hidden item (kind 8) of the party's square, or -1 */
	static int hiddenItem(const BlockMaze &level, const BlockMazeState &state);

	/** REWARDS 21: c bits 0-7 the flag, bit 10 its value, bits 8-9 the square off */
	static void reveal(const BlockMaze &level, BlockLevels &levels, BlockMazeState &state, uint index);

	/** REWARDS 25: a secret door ahead that can be found */
	static bool secretDoorAhead(const BlockMaze &level, const BlockMazeState &state);

	/** REWARDS 26: the secret door ahead becomes a door */
	static void openSecretDoor(BlockMaze &level, const BlockMazeState &state);

	/** REWARDS 30: the square of kind 7 whose side ahead is locked, or -1 */
	static int lockedSquare(const BlockMaze &level, const BlockMazeState &state);

	/** REWARDS 31: the lock ahead taken off */
	static void unlock(BlockMaze &level, BlockMazeState &state, int square);

	/** REWARDS 32, 33: the chance in 100 of picking a lock, or opening it with DESTO */
	static int lockChance(const BlockMaze &level, const BlockMazeState &state, int square, const Character &c,
		bool desto);

	/** RUNNER 73: true where the party stands on the square changed */
	static bool setWalls(BlockMaze &level, const BlockMazeState &state, uint index);

	/** RUNNER 75: a flag changed, if flags a and b both equal c bit 15 */
	static void changeFlag(const BlockMaze &level, BlockLevels &levels, BlockMazeState &state, uint index);

	/** RUNNER 72: the block's first two encounter tables from c */
	static void setEncounterTables(BlockMaze &level, const BlockMazeState &state, uint index);

	/** RUNNER 69: timers from c; spells ended by the bits of a */
	static void antiMagic(const BlockMaze &level, BlockMazeState &state, uint index);

	/** RUNNER 65, 66: spins c low byte times (ways c bits 8-11), carrying 1 to b squares */
	static bool conveyor(const BlockMaze &level, BlockMazeState &state, uint index);

	/** CAMP 42: the square an item is used at (kind 15, b = 4), or -1 */
	static int useSite(const BlockMaze &level, const BlockMazeState &state);

	/** SPECIAL 25: a member carries item @p id */
	static bool partyHas(const Party &party, int16 id);

	/** RUNNER 1 after a special: a step back, where a block is */
	static void stepBack(BlockMazeState &state, const BlockMaze &level);

	/** SPECIAL 43: c bits 13-15 members, 4-7 dice of 0-3 sides, 8-11 status; b poison */
	static void pit(Party &party, const BlockMaze &level, const BlockMazeState &state, uint index);

	/** SPECIAL 27: to a random member, or -1; item 131 is forced on the first */
	static int giveItem(Party &party, int16 id, bool always);

	/**
	 * RUNNER 77: monster b, or table c bits 14-15; off by 12-13; stalking by 0-11.
	 * The monster to fight at once, or -1
	 */
	static int fightSquare(const BlockMaze &level, BlockLevels &levels, BlockMazeState &state, uint index,
		Common::Array<BlockStalker> &stalkers);

	/** RUNNER 78, 79: the monster that reaches the party, or -1 */
	static int stalk(Common::Array<BlockStalker> &stalkers, const BlockMazeState &state, bool stepped,
		Common::Array<int16> &messages);

	/**
	 * SPECIAL 28, 30-38. Effects from message @p script: '/' splits depths, ',' effects;
	 * + good, - bad, ? either, then a kind and $a.b or #n
	 */
	static void dive(Party &party, uint member, int16 script, uint depth, const MessageData &messages,
		Common::Array<Common::String> &lines, int &monster);

	/** SPECIAL 24: nobody is left awake */
	static bool partyOut(const Party &party);

private:
	static void searchFrom(const BlockMaze &level, uint block, int bx, int by, byte reached[BlockMaze::kBlockSize],
		uint &count);
};

} // End of namespace Wizardry

#endif
