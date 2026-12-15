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
#include "wizardry/game/random.h"

namespace Wizardry {

class MessageData;
class Party;
struct Character;

/**
 * Wizardry V: where the party is, and what lasts while it is in the maze
 */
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

	/** The flags of the level the party is on */
	uint16 *levelFlags();
	const uint16 *levelFlags() const;
	/** Sets or clears a flag of the level the party is on */
	void setFlag(uint flag, bool on);

	/** Everything above, for a save made in the maze */
	void synchronize(Common::Serializer &s);
};

/**
 * Wizardry V: what the original writes back into its scenario file, the
 * levels as changed (REWARDS 11, 12), the flags kept for good (global
 * 1816), the people met (ROLLER 4) and the people killed (global 1848)
 */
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

	/**
	 * A new game: no level changed, the flags as the scenario's header
	 * (global 1759, the file's first bytes) has them
	 */
	void reset(const ScenarioData &scenario);

	/** A level as loaded, with what changed on it */
	void apply(BlockMaze &level, int number) const;
	/** REWARDS 11, 12 and 10: a changed level kept; level 8's flags are kept for good with it */
	void keep(const BlockMaze &level, int number, const BlockMazeState &state);
	/** REWARDS 82: the level's flags as kept for good, unless a restart brought them */
	void enterLevel(BlockMazeState &state) const;
	/** Sets a flag of the level the party is on; for good as well if @p kept */
	void setFlag(BlockMazeState &state, uint flag, bool kept);
	/**
	 * RUNNER 75: a flag of a level (from 0) cleared, set or toggled
	 * (@p how 0 to 2); copied to the flags kept for good if @p kept
	 */
	void changeFlag(BlockMazeState &state, uint level, uint flag, uint how, bool kept);

	/**
	 * A person's record (type 6) as last written back, else as in the
	 * scenario
	 * @returns false if there is no such person
	 */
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

/**
 * REWARDS 83: areas of a level, each spread through open walls from
 * squares of the level's data, within one block
 */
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

	void build(const BlockMaze &level, Dice &dice);
	bool has(uint area, const BlockMaze &level, int x, int y) const;
	void set(uint area, const BlockMaze &level, int x, int y, bool on);
};

/**
 * Wizardry V (globals 35 and 74): monsters of a fight square that come
 * after the party, three at most
 */
struct BlockStalker {
	int16 monster = 0;
	int16 message = 0;     ///< said now and then as it comes near
	int16 life = 0;        ///< commands until it gives up
	int16 delay = 0;       ///< before it sets out
	int16 distance = 0;    ///< steps away; a fight at 0
	int16 direction = 0;   ///< where it comes from
};

/**
 * Rules for walking in the maze of Wizardry V
 */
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

	/** True where no block is */
	static bool inRock(const BlockMaze &level, int x, int y);

	/** SHOPS 36: the party at the stairs of level 1 */
	static void enter(BlockMazeState &state, Party &party);

	/**
	 * RUNNER 83, 61: one step forward, the place before kept
	 * @returns false if the party ends up in rock
	 */
	static bool step(BlockMazeState &state, const BlockMaze &level);

	/** RUNNER 88: quarter turns to the right */
	static void turn(BlockMazeState &state, int by);

	/** RUNNER 81: what lasts a while runs down with each command */
	static void tickSpells(BlockMazeState &state);

	/** RUNNER 9: nothing gives light in a dark area */
	static void darkness(BlockMazeState &state, const BlockMaze &level, const BlockAreas &areas);

	/**
	 * RUNNER 56, after a step: for each member, one time in eight, the
	 * asleep or afraid may come round, poison hurts and healing works
	 * @param died  Gets the members who died of it
	 */
	static void upkeep(Party &party, Dice &dice, Common::Array<uint> &died);

	/** RUNNER 59: in rock, everyone is lost for good */
	static void lostInRock(Party &party);

	/**
	 * RUNNER 63: after each command, a fight now and then; always in some
	 * rooms, and now and then in others when the door was kicked in
	 */
	static bool encounterDue(const BlockMaze &level, const BlockAreas &areas, const BlockMazeState &state,
		bool kicked, Dice &dice);

	/** RUNNER 58 and 57: the monster from one of the block's encounter tables */
	static int encounterMonster(const BlockMaze &level, const BlockMazeState &state, Dice &dice);
	/** RUNNER 57: the monster from encounter table @p table */
	static int tableMonster(const BlockMaze &level, uint table, Dice &dice);

	/** RUNNER 51: a BlockBattle::RoomKind */
	static int roomKind(const BlockMaze &level, const BlockAreas &areas, const BlockMazeState &state);

	/**
	 * REWARDS 17, 18: the squares of the party's block reached through
	 * open walls, a bit for each y in a byte for each x
	 * @returns how many there are, a dot each on screen
	 */
	static uint search(const BlockMaze &level, const BlockMazeState &state, byte reached[BlockMaze::kBlockSize]);

	/** REWARDS 13: who lies on the squares reached, by roster number */
	static Common::Array<uint> bodiesFound(const Party &party, const BlockMaze &level, const BlockMazeState &state,
		const byte reached[BlockMaze::kBlockSize]);

	/** REWARDS 15: one found joins the party, where the last member is */
	static bool pickUp(Party &party, uint rosterIndex);

	/**
	 * UTILITIE 13, 14: Q)UIT; everyone keeps the place and the maze's
	 * state, and the party breaks up
	 */
	static void quit(Party &party, const BlockMaze &level, const BlockMazeState &state);

	/** GAMEUTIL 23, 24 (1): those out in the maze who can restart, by roster number */
	static Common::Array<uint> outCharacters(const Party &party);

	/** GAMEUTIL 23, 24 (2): those not lost at the place of @p first, it too */
	static Common::Array<uint> samePlace(const Party &party, uint first);

	/**
	 * GAMEUTIL 25 and REWARDS 82: a party restarted, @p first and then
	 * @p others in order, where they quit and with the maze's state kept
	 * @param level  The level they quit on
	 */
	static void restart(Party &party, uint first, const Common::Array<uint> &others, const BlockMaze &level,
		BlockMazeState &state);

	/**
	 * RUNNER 71, SPECIAL 39: a square of kind 7 sets the locks of the
	 * square's sides, and perhaps its own flag
	 * @returns true if b bit 5 asks for RUNNER 9: the light checked
	 * against the dark areas, the view drawn anew
	 */
	static bool exits(const BlockMaze &level, BlockLevels &levels, BlockMazeState &state, uint index);

	/**
	 * REWARDS 20: who of those in good health finds what is there, by a
	 * chance from @p base, level, luck, race and thieving
	 * @returns the member, or -1
	 */
	static int searchRoll(const Party &party, int base, Dice &dice);

	/**
	 * REWARDS 22: a square of kind 8 where the party is, which I)NSPECT's
	 * hidden items finds
	 * @returns its index, or -1
	 */
	static int hiddenItem(const BlockMaze &level, const BlockMazeState &state);

	/**
	 * REWARDS 21: what finding square @p index does to the flags: c bits
	 * 0-7 the flag set to c bit 10, c bits 8-9 the square off as with
	 * RUNNER 71's b bits 6-7
	 */
	static void reveal(const BlockMaze &level, BlockLevels &levels, BlockMazeState &state, uint index);

	/** REWARDS 25: a secret door ahead that can be found */
	static bool secretDoorAhead(const BlockMaze &level, const BlockMazeState &state);

	/** REWARDS 26: the secret door ahead becomes a door */
	static void openSecretDoor(BlockMaze &level, const BlockMazeState &state);

	/**
	 * REWARDS 30: the square of kind 7 whose side ahead is locked
	 * @returns its index, or -1
	 */
	static int lockedSquare(const BlockMaze &level, const BlockMazeState &state);

	/** REWARDS 31: the lock ahead taken off */
	static void unlock(BlockMaze &level, BlockMazeState &state, int square);

	/**
	 * REWARDS 32, 33: the chance in 100 of picking the lock of square
	 * @p square, or opening it with DESTO
	 */
	static int lockChance(const BlockMaze &level, const BlockMazeState &state, int square, const Character &c,
		bool desto);

	/**
	 * RUNNER 73: the walls b of the square at place c, until the level is
	 * loaded again
	 * @returns true where the party stands on it
	 */
	static bool setWalls(BlockMaze &level, const BlockMazeState &state, uint index);

	/** RUNNER 75: a flag changed, if flags a and b both equal c bit 15 */
	static void changeFlag(const BlockMaze &level, BlockLevels &levels, BlockMazeState &state, uint index);

	/** RUNNER 72: the block's first two encounter tables from c */
	static void setEncounterTables(BlockMaze &level, const BlockMazeState &state, uint index);

	/** RUNNER 69: timers from c; spells ended by the bits of a */
	static void antiMagic(const BlockMaze &level, BlockMazeState &state, uint index);

	/**
	 * RUNNER 65, 66: a conveyor or spinner; c low byte times, a way of c
	 * bits 8-11 at random is faced, and with b > 0 the party is carried
	 * 1 to b squares that way (RUNNER 61, 62)
	 * @returns true if the party was carried
	 */
	static bool conveyor(const BlockMaze &level, BlockMazeState &state, uint index, Dice &dice);

	/**
	 * CAMP 42: the square where the party stands that an item is used
	 * at (kind 15, b = 4): item a clears flag c low byte and sets flag c
	 * high byte (CAMP 37)
	 * @returns its index, or -1
	 */
	static int useSite(const BlockMaze &level, const BlockMazeState &state);

	/** SPECIAL 25: a member carries item @p id */
	static bool partyHas(const Party &party, int16 id);

	/** RUNNER 1 after a special: a step back, where a block is */
	static void stepBack(BlockMazeState &state, const BlockMaze &level);

	/**
	 * SPECIAL 43: up to c bits 13-15 members, chosen at random, may fall:
	 * damage of c bits 4-7 dice of 0 to c bits 0-3, poison b, status c
	 * bits 8-11 on a saving throw
	 */
	static void pit(Party &party, const BlockMaze &level, const BlockMazeState &state, uint index, Dice &dice);

	/**
	 * SPECIAL 27: item @p id to a member chosen at random, unless the
	 * party has it and @p always is not set; item 131 is forced on the
	 * first member
	 * @returns the member, or -1
	 */
	static int giveItem(Party &party, int16 id, bool always, Dice &dice);

	/**
	 * RUNNER 77: a fight square; the monster b, or from table c bits
	 * 14-15. Off for now or for good by c bits 12-13. With c bits 7-9
	 * the steps away, it comes after the party (c bits 0-3 times four
	 * commands, c bits 4-6 delay, c bits 10-11 from where)
	 * @returns the monster to fight at once, or -1
	 */
	static int fightSquare(const BlockMaze &level, BlockLevels &levels, BlockMazeState &state, uint index,
		Common::Array<BlockStalker> &stalkers, Dice &dice);

	/**
	 * RUNNER 78, 79: each command the monsters coming after the party
	 * draw nearer, or further where it walks away
	 * @param stepped   The command was a step
	 * @param messages  Gets what is said as they come near
	 * @returns the monster that reaches the party, or -1
	 */
	static int stalk(Common::Array<BlockStalker> &stalkers, const BlockMazeState &state, bool stepped, Dice &dice,
		Common::Array<int16> &messages);

	/**
	 * SPECIAL 28, 30-38: member @p member dives to @p depth in a pool
	 * whose effects start at message @p script ('/' between depths, ','
	 * between effects: + good, - bad or ? either, a kind, then $a.b for b
	 * + 1 to a or #n)
	 * @param lines    Gets what is said, a line at a time
	 * @param monster  Set to the monster fought, or -1
	 */
	static void dive(Party &party, uint member, int16 script, uint depth, const MessageData &messages, Dice &dice,
		Common::Array<Common::String> &lines, int &monster);

	/** SPECIAL 24: nobody is left awake */
	static bool partyOut(const Party &party);

private:
	static void searchFrom(const BlockMaze &level, uint block, int bx, int by, byte reached[BlockMaze::kBlockSize],
		uint &count);
};

} // End of namespace Wizardry

#endif
