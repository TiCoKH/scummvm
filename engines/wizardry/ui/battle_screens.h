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
#include "wizardry/ui/battle_pictures.h"
#include "wizardry/ui/screens.h"

namespace Wizardry {

/** Fights and the chests after them */
class BattleScreens : public Screens {
private:
	/** CUTIL 4 and 5 */
	void drawOrder(TextWindow &window, uint index, const Common::String &order);

public:
	using Screens::Screens;
	explicit BattleScreens(const Screens &screens) : Screens(screens) {}

	void drawBattle(const Battle &battle, const BattlePictures &pictures);
	/** COMBAT 1's windows as CINIT 17 finds them */
	void drawBattleWindows();
	/** Wizardry V, CUTIL 43: the monsters, on top of the maze */
	void drawBlockGroups(const BlockBattle &battle);
	/** CUTIL 2: right under the last group */
	TextWindow openBlockMessages(const BlockBattle &battle);
	/** The party with its orders, and the summoned (CUTIL 47) */
	void drawBlockParty(const BlockBattle &battle);

	/** CUTIL 49, 50, CINIT 19; without @p ordersChosen question marks show (CUTIL 39) */
	void drawWerdnaBattle(const WerdnaBattle &battle, const BattlePictures &pictures,
		bool ordersChosen);

	TextWindow battleWindow();
	static void printLines(TextWindow &window, const MessageLines::Screen &lines);

	/** COMBAT 6-8: broken at the last space that fits */
	static void printWrapped(TextWindow &window, const Common::String &text);

	void drawUsableItems(const Character &c, const Common::Array<uint> &slots);

	enum {
		kSpellPickPage = 26,      ///< spells a page of the pick list holds, A to Z
		kMsgSpellPickTitle = 1040,
		kMsgSpellPickLeave = 1041
	};

	/** kSpellPickPage spells at a time */
	void drawSpellPick(const Character &c, const Common::Array<int> &spells,
		uint title = kMsgSpellPickTitle, uint leave = kMsgSpellPickLeave, uint page = 0);

	/** The boons the gods offer for HAMAN or MAHAMAN, numbered from 1 */
	void drawBoons(const Common::Array<int> &boons);

	/** @p options is the '/'-separated list built for this member */
	void drawBattleOptions(const Character &c, const Common::String &options, Menu &menu);

	void drawPicture(const TileImage &picture);

	TextWindow chestWindow();
	void drawChest(Menu &menu);

	/** @p deed is the message with what is to be done */
	void drawChestWho(uint deed);

	/** What came of a deed, under the chest's title (REWARDS 13-27) */
	void drawChestSaid(const Common::String &line);

	/** REWARDS 5, 32, 42 */
	void drawRewardLine(const Common::String &line);

	/** The "trap_picker" option; names in @p marked get a star */
	void drawTrapPicker(const Common::Array<Common::String> &names,
		const Common::Array<Common::String> *marked = nullptr);

	/** The "chest_notes" option */
	void drawChestNotes(int top, const Common::Array<Common::String> &notes);
};

} // End of namespace Wizardry

#endif
