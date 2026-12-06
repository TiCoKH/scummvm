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

#ifndef WIZARDRY_VIEWS_GALLERY_H
#define WIZARDRY_VIEWS_GALLERY_H

#include "wizardry/game/block_maze.h"
#include "wizardry/game/maze.h"
#include "wizardry/resources/scenario_file.h"
#include "wizardry/views/tile_view.h"

namespace Wizardry {

/**
 * A debug view, reached with M on the title: pages through the pictures
 * of the release, its character set and messages, and the data of the
 * scenario (items, monsters, rewards, spells and maze levels), all drawn through
 * the tile screen.
 */
class Gallery : public TileView {
private:
	enum Page {
		kPagePictures,
		kPageCharset,
		kPageMessages,
		kPageItems,
		kPageMonsters,
		kPageRewards,
		kPageCharacters, ///< Wizardry IV's adventurers, Wizardry V's PLAYER.DATA
		kPagePeople,     ///< Wizardry V's people, record type 6
		kPageSpells,
		kPageMaze,      ///< the whole level in the tiles of the automap
		kPageRecords,   ///< Wizardry V's records as words
		kPageCount
	};

	int _page = kPagePictures;
	uint _picture = 1;
	uint _firstMessage = 0;
	uint _item = 0;
	uint _monster = 0;
	uint _reward = 0;
	uint _character = 0;
	uint _person = 0;
	uint _personFirst = 0;   ///< first line shown
	uint _personLines = 0;   ///< lines of the person, from the last drawing
	int _firstSpell = 1;
	int _mazeLevel = 1;
	int _mazeX = 0, _mazeY = 0;
	int _mazeFacing = kNorth;
	int _recordType = kRecordItem;
	uint _record = 0;
	uint _recordFirst = 0;   ///< first byte shown
	uint _recordPage = 0;    ///< bytes shown at a time, from the last drawing
	Common::Array<MazeLevel> _levels;   ///< the levels as the scenario has them, when no game has loaded them
	Common::Array<BlockMaze> _blockLevels;   ///< Wizardry V's
	int _blockLevelPlaced = 0;   ///< the V level the cursor was put on
	Common::Array<byte> _players;   ///< Wizardry V's PLAYER.DATA
	bool _playersRead = false;

	const Common::Array<MazeLevel> &levels();
	const Common::Array<BlockMaze> &blockLevels();
	uint levelCount();
	const Common::Array<byte> &players();
	/** The characters of the character page: IV's records or V's PLAYER.DATA */
	uint characterCount();
	void drawMaze(TextWindow &window);

	/** True on a page that has something to show in this release */
	bool pageShown(int page);

	/** Moves an index by a step, wrapping round within a count */
	static uint step(uint value, int by, uint count);

	void drawPictures(TextWindow &window);
	void drawCharset(TextWindow &window);
	void drawMessages(TextWindow &window);

protected:
	void drawTiles(TextWindow &window) override;

public:
	Gallery() : TileView("Gallery", true) {}

	bool msgKeypress(const KeypressMessage &msg) override;
};

} // End of namespace Wizardry

#endif
