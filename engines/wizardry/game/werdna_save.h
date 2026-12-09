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

#ifndef WIZARDRY_GAME_WERDNA_SAVE_H
#define WIZARDRY_GAME_WERDNA_SAVE_H

#include "common/array.h"
#include "wizardry/game/character.h"
#include "wizardry/game/maze.h"
#include "wizardry/game/party.h"

namespace Wizardry {

/**
 * One save game of Wizardry IV: a block of WERDNA.DATA as SHOPS 7 writes
 * it. The words the engine does not model are carried through unchanged.
 */
class WerdnaSaveGame {
public:
	enum {
		kBlockSize = 512,
		kLevelStateSize = 1024,   ///< saved with the game on level 5
		kLevelStateLevel = 5
	};

private:
	byte _block[kBlockSize] = {};
	Common::Array<byte> _levelState;

	int word(uint index) const;
	void setWord(uint index, int value);

public:
	/** The record SHOPS 7 builds for a new game */
	static WerdnaSaveGame newGame();

	/**
	 * As SHOPS 7 decides: no name, or Werdna not well, and the game
	 * starts anew
	 */
	bool isNewGame() const;

	Character werdna() const;
	void setWerdna(const Character &werdna);

	/** The place, facing, light, identify timer and AC bonus */
	MazeState place() const;
	void setPlace(const MazeState &state);

	/** The windows of O)FF and the party of S)TATUS */
	bool windowsShown() const;
	bool partyShown() const;
	void setWindows(bool windows, bool party);

	/** The ghost of Trebor no longer hunts Werdna */
	bool ghostGone() const;

	/** Global 2059: the jeweled fruit blew open the wall on level 2 */
	bool wallBlown() const;
	void setWallBlown();

	/** Global 2036[17]: no adventurers come (item power 41) */
	bool noPatrols() const;

	/**
	 * Global 2036[18]: how many more guard and encounter squares the
	 * insect fumes keep empty on level 6 (item power 40)
	 */
	int insectFumes() const;
	void setInsectFumes(int count);

	enum {
		kFlagCount = 19,
		kFoundItemCount = 5,
		kBoxPlaces = 19
	};

	/** Global 2012: what became of the items 1 to 5 */
	enum FoundState {
		kItemMissing = 0,
		kItemCarried = 1,
		kItemOnAltar = 2   ///< the stones 1 to 3 laid on the ziggurat's altar
	};

	/** Global 2036, elements 1 to 19: what Werdna's items and the maze have set */
	int flag(uint element) const;
	void setFlag(uint element, int value);

	/** Global 2017: the item in a place (1 to 19) of the black box, or 0 */
	int boxItem(uint place) const;
	void setBoxItem(uint place, int id);

	/** Global 2012: a FoundState for each of the items 1 to 5 */
	int itemFound(uint item) const;
	void setItemFound(uint item, int state);

	/** The other globals the record keeps that items change: 30, 69 and 70 */
	int global(uint number) const;
	void setGlobal(uint number, int value);

	Common::Array<SummonedGroup> groups() const;
	void setGroups(const Common::Array<SummonedGroup> &groups);

	const byte *block() const { return _block; }
	void setBlock(const byte *block);

	/** The level-5 state, or empty */
	const Common::Array<byte> &levelState() const { return _levelState; }
	void setLevelState(const Common::Array<byte> &state) { _levelState = state; }

	/**
	 * SHOPS 7: the level-5 state (CXP 1,4: 1024 bytes), the scenario's
	 * record for its padding with the level as play left it over it
	 * @param level   The level, or nullptr to keep the record as it is
	 * @param record  The scenario's record of the level, or nullptr
	 */
	static Common::Array<byte> makeLevelState(const MazeLevel *level, const byte *record, uint recordSize);
	/**
	 * SHOPS 7 loading: the level-5 state back into the level (CXP 1,5)
	 * @returns false if the game holds none
	 */
	bool readLevelState(MazeLevel &level) const;
};

/**
 * WERDNA.DATA: save games 1 to 8 in blocks 0 to 7, the level-5 state of
 * save game n in blocks 6 + 2n and 7 + 2n. It is read from the game's
 * folder until the first save, which writes a copy to the save folder;
 * from then on the copy is used.
 */
class WerdnaSaveFile {
public:
	enum {
		kSlots = 8,
		kBlocks = 24
	};

private:
	Common::Array<byte> _data;

	static Common::String copyName();
	bool flush() const;
	const byte *slotBlock(int slot) const;

public:
	bool open();

	/** False for a slot out of 1 to 8 */
	bool read(int slot, WerdnaSaveGame &game) const;
	bool write(int slot, const WerdnaSaveGame &game);

	/** M)OVE SAVE GAMES: one slot over another, the level-5 state too */
	bool move(int from, int to);

	/** CAMP 24, total oblivion: the eight save games are zeroed */
	bool wipeGames();
};

} // End of namespace Wizardry

#endif
