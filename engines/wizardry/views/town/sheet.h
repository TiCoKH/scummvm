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

#ifndef WIZARDRY_VIEWS_TOWN_SHEET_H
#define WIZARDRY_VIEWS_TOWN_SHEET_H

#include "wizardry/game/block_spells.h"
#include "wizardry/views/town/town_view.h"

namespace Wizardry {
namespace Town {

/**
 * The character sheet, as opened from the tavern and from the training
 * grounds: statistics, spells and the pack, and what can be done with them.
 */
class SheetView : public TownView {
public:
	enum Mode {
		kFromTraining,   ///< read the spell books, or leave
		kFromTavern,     ///< also equip, trade, drop, pool gold and identify
		kFromCamp        ///< all of that, and for the healthy casting spells and using items
	};

private:
	enum State {
		kMenu,
		kDropWhich,
		kTradeWho,
		kTradeGold,
		kTradeItem,
		kSpellName,     ///< typing the name of a spell to cast
		kSpellTarget,   ///< whom the spell is for
		kSpellPick,     ///< several known spells fit the name typed: which one
		kUseWhich,      ///< which item to use
		kIdentifyWhich, ///< which item the bishop looks at
		kMalor,         ///< MALOR: the steps to go
		kMalorSaid,     ///< what came of it, for a moment
		kKandiName,     ///< KANDI: whom to look for
		kFavour,        ///< Wizardry V: IHALON, which favour
		kReport,        ///< what KANDI or DUMAPIC tells, until RETURN
		kBlackBox,      ///< Wizardry IV: items in and out of the black box
		kTextPages,     ///< Wizardry IV: the text an item shows, until a key
		kOblivionAsk,   ///< Wizardry IV: MALOR below level 12, Y/N
		kOblivion,      ///< Wizardry IV: the save games are gone, until a key
		kSaid           ///< a notice in the small window, then on
	};

	Mode _mode = kFromTavern;
	uint _rosterIndex = 0;
	State _state = kMenu;
	State _afterSaid = kMenu;
	Common::String _said;
	Common::String _input;
	uint _receiver = 0;   ///< party member who gets what is traded
	int _spell = 0;
	BlockSpells _blockSpells;   ///< Wizardry V
	bool _fromItem = false;   ///< the spell is an item's: nothing is used up
	Common::Array<int> _matches;   ///< the spells of the pick list
	uint _pickPage = 0;            ///< page of a long pick list
	uint _firstPage = 0;   ///< kTextPages: the first line's message

	/** Casts a spell named or picked, asking for the target if needed */
	void chooseSpell(int spell);
	bool _equipAfter = false; ///< a curse took hold: the equipping follows the notice
	int _usedAt = -1;         ///< Wizardry V: the square an item was used at; the maze follows the notice
	int _malor[3] = {};       ///< MALOR: steps east, north and up
	int _malorResult = 0;     ///< Maze::MalorResult
	Common::Array<int> _favours;   ///< IHALON: what may be chosen
	uint _favourTarget = 0;

	/** After MALOR: into the maze again, home, or lost */
	void malorDone();
	Common::Array<Common::String> _report;

	bool fullMenu() const;
	void castSpell(uint target);
	void sayText(const Common::String &text, State next);

	Character &character();
	void say(uint message, State next);

	/** U)SE as Wizardry IV has it */
	void useWerdnaItem(uint slot);

	/** CAMP 20: Werdna's MALOR */
	void werdnaMalor();

	/** CAMP 25: Wizardry V's U)SE */
	void useBlockItem(ItemSlot &slot);

	/** The keys of one state; true to redraw */
	bool chooseMenu(int result);
	bool chooseSpellName(uint16 ascii);
	bool chooseKandiName(uint16 ascii);
	bool chooseMalor(int result);
	bool chooseIdentifyWhich(uint16 ascii);
	bool chooseUseWhich(uint16 ascii);
	bool chooseDropWhich(uint16 ascii);
	bool chooseBlackBox(uint16 ascii);
	bool chooseOblivionAsk(uint16 ascii);
	bool chooseTradeWho(uint16 ascii);
	bool chooseTradeGold(uint16 ascii);
	bool chooseTradeItem(uint16 ascii);

protected:
	void drawBackground(Screens &screens) override;
	void drawTown(Screens &screens) override;
	void choose(int result, uint16 ascii) override;
	void timeout() override;

public:
	SheetView() : TownView("Town.Sheet") {}

	/**
	 * Opens the sheet of a character of the roster over the current view
	 */
	static void open(uint rosterIndex, Mode mode);

	/** Wizardry IV's camp behind the sheet: the maze view and the heading */
	static void drawWerdnaCamp(Screens &screens);
};

} // End of namespace Town
} // End of namespace Wizardry

#endif
