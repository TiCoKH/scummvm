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
#ifndef WIZARDRY_UI_SCREENS_H
#define WIZARDRY_UI_SCREENS_H

#include "wizardry/game/items.h"
#include "wizardry/game/party.h"
#include "wizardry/game/random.h"
#include "wizardry/game/rules.h"
#include "wizardry/gfx/tile_screen.h"
#include "wizardry/data/message_data.h"
#include "wizardry/ui/menu.h"

namespace Wizardry {

struct ScenarioData;

/**
 * Drawing of the original's screens, with its window positions and message
 * numbers. These classes only draw; they know nothing of the engine, keys or
 * views. Screens has what they share; each of the others draws one part of
 * the game and is made from it.
 */
class Screens {
public:
	enum {
		kNobody = 0xffffffff
	};

protected:
	// Message numbers of Wizardry I
	enum {
		kMsgArmorClassLow = 400,     // "LO"
		kMsgEntering = 500,
		kMsgWhoWill = 800,
		kMsgPressReturn = 900,
		kMsgRaceNames = 9999,        // + race
		kMsgPoison = 401,
		kMsgPartyHeader = 402,
		kMsgWelcome = 420,
		kMsgReturnToLeave = 414,
		kMsgAlignmentNames = 10009,  // + alignment
		kMsgClassNames = 10030,      // + class
		kMsgStatusNames = 10040      // + status
	};

	TileScreen &_screen;
	const MessageData &_messages;
	const Party &_party;
	const ItemList &_items;
	const Rules &_rules;
	Dice *_dice;
	/** The "level_ready" option: the experience table to check names by */
	const ScenarioData *_levelTable = nullptr;

	TextWindow openWindow(int x, int y, int width, int height);
	void printLong(TextWindow &window, int64 value);
	void drawLettered(const Common::Array<uint> &rosterNumbers);
	/** Two columns of ten, lettered from A; an empty name is skipped */
	void drawLettered(const Common::Array<Common::String> &names);
	void printPartyLine(TextWindow &window, uint index, bool sign);
	/** The name, with + after it for "level_ready" when the inn would give a level */
	void printName(TextWindow &window, const Character &c);

	/** A window's top row, a row higher on 24 lines */
	int row24(int row) const { return _rules.linesOf24 ? row - 1 : row; }

	/** Wizardry V's equipping messages are 2000 further on */
	uint equipMessageBase() const { return _rules.isBlockMaze() ? 2000 : 0; }

public:
	/** @param dice  For what Japanese Wizardry I leaves to chance in drawing */
	Screens(TileScreen &screen, const MessageData &messages, const Party &party, const ItemList &items,
		const Rules &rules, Dice *dice = nullptr) :
		_screen(screen), _messages(messages), _party(party), _items(items), _rules(rules), _dice(dice) {}

	/** Marks those who can gain a level, by this table; nullptr for none */
	void markLevelReady(const ScenarioData *scenario) { _levelTable = scenario; }

	/**
	 * What every place in town shows: the main window, the "CASTLE"
	 * heading and the party
	 */
	void drawBackground(bool withParty = true);

	/**
	 * The same for the camp in the maze, with its own heading
	 */
	void drawCampBackground(bool withParty = true);

	/** Wizardry IV: the camp's heading over the maze view, which stays */
	void drawCampHeading();
	/**
	 * The party's window
	 * @param sign  In the maze and in fights: after the hit points a minus
	 *              if poison outweighs healing items, a plus the other way
	 *              (RUNNER 46, CUTIL 43)
	 */
	TextWindow drawParty(bool sign = false);

	/**
	 * A framed window with one line centred in it, as the original
	 * opens them for short notices and for headings
	 */
	void drawPopup(const Common::String &text, int y);

	/**
	 * What is being typed, with the Japanese releases' cursor after it
	 * (KANJIREA 53: glyph 95, an arrow in their font)
	 */
	Common::String withCursor(const Common::String &typed) const;

	void drawTrainingBackground();

	/**
	 * A small window in the middle with one line, for things said in passing
	 */
	void drawNotice(const Common::String &text);
};

} // End of namespace Wizardry

#endif
