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
#ifndef WIZARDRY_UI_BATTLE_SCREENS_H
#define WIZARDRY_UI_BATTLE_SCREENS_H

#include "wizardry/game/battle.h"
#include "wizardry/game/block_battle.h"
#include "wizardry/game/werdna_battle.h"
#include "wizardry/ui/screens.h"

namespace Wizardry {

/**
 * Fights and the chests after them
 */
class BattleScreens : public Screens {
private:
	/**
	 * CUTIL 4 and 5: what a member is to do, over the status column of
	 * the party's window; nothing if empty
	 */
	void drawOrder(TextWindow &window, uint index, const Common::String &order);

public:
	using Screens::Screens;
	explicit BattleScreens(const Screens &screens) : Screens(screens) {}

	/**
	 * The fight: the list of monsters, the window for what is told and
	 * asked, the picture of the first group, and the party
	 * @param picture  Picture of the monsters, or nullptr
	 */
	void drawBattle(const Battle &battle, const TileImage *picture);
	/**
	 * COMBAT 1's windows as CINIT 17 finds them, over the maze: the list
	 * of monsters still empty, the messages, and the party
	 */
	void drawBattleWindows();
	/** Wizardry V, COMBAT 1: the groups above, the messages below them */
	void drawBlockBattle(const BlockBattle &battle, const TileImage *picture);

	/**
	 * A fight of Wizardry IV: Werdna's groups and Werdna himself above,
	 * the pictures of up to four adventurers side by side, the adventurers
	 * below (CUTIL 49, 50, CINIT 19)
	 * @param ordersChosen  The adventurers' orders are shown; until then
	 *                      those able to act show question marks (CUTIL 39)
	 */
	void drawWerdnaBattle(const WerdnaBattle &battle, const Common::Array<TileImage> &pictures,
		bool ordersChosen);

	/**
	 * The window in which the fight is told, as it is, to print into
	 */
	TextWindow battleWindow();
	/** A screen of the fight's story */
	static void printLines(TextWindow &window, const MessageLines::Screen &lines);

	/**
	 * COMBAT 6-8: a line, centred and broken at the last space that fits;
	 * whole only if shorter than the window is wide
	 */
	static void printWrapped(TextWindow &window, const Common::String &text);

	/**
	 * The items that can be used in a fight, numbered by their places in
	 * the pack; nothing if there are none
	 */
	void drawUsableItems(const Character &c, const Common::Array<uint> &slots);

	enum {
		kSpellPickPage = 26,      ///< spells a page of the pick list holds, A to Z
		kMsgSpellPickTitle = 1040,
		kMsgSpellPickLeave = 1041
	};

	/**
	 * The known spells a typed name fits, lettered from A, each with the
	 * castings left of its level. A long list goes in two columns, a
	 * page of kSpellPickPage at a time.
	 */
	void drawSpellPick(const Character &c, const Common::Array<int> &spells,
		uint title = kMsgSpellPickTitle, uint leave = kMsgSpellPickLeave, uint page = 0);

	/** The boons the gods offer for HAMAN or MAHAMAN, numbered from 1 */
	void drawBoons(const Common::Array<int> &boons);

	/**
	 * A member's choices, in the message window
	 * @param options  The '/'-separated list built for this member
	 */
	void drawBattleOptions(const Character &c, const Common::String &options, Menu &menu);

	/**
	 * A picture where the monsters' picture goes, over what is drawn
	 */
	void drawPicture(const TileImage &picture);

	/**
	 * The window of the chest, as it is, to print into
	 */
	TextWindow chestWindow();
	void drawChest(Menu &menu);

	/**
	 * "Who will open?" and the like
	 * @param deed  Message with what is to be done
	 */
	void drawChestWho(uint deed);

	/** What came of a deed, under the chest's title (REWARDS 13-27) */
	void drawChestSaid(const Common::String &line);

	/**
	 * A line of the treasure or the experience, in a window at the top
	 * (REWARDS 5, 32, 42)
	 */
	void drawRewardLine(const Common::String &line);

	/**
	 * The "trap_picker" option: the trap names in two columns, each
	 * with its letter, below the chest's question
	 * @param marked  Names to mark with a star, or nullptr
	 */
	void drawTrapPicker(const Common::Array<Common::String> &names,
		const Common::Array<Common::String> *marked = nullptr);

	/**
	 * The "chest_notes" option: the trap name each member was told,
	 * by party number, in two columns
	 * @param notes  One per member, empty for none
	 */
	void drawChestNotes(int top, const Common::Array<Common::String> &notes);
};

} // End of namespace Wizardry

#endif
