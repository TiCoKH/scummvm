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

#ifndef WIZARDRY_VIEWS_MAZE_BLOCK_BATTLE_VIEW_H
#define WIZARDRY_VIEWS_MAZE_BLOCK_BATTLE_VIEW_H

#include "common/ptr.h"
#include "wizardry/game/block_battle.h"
#include "wizardry/game/block_chest.h"
#include "wizardry/views/town/town_view.h"

namespace Wizardry {
namespace InMaze {

/**
 * A fight of Wizardry V (COMBAT 1): orders member by member, then the
 * round told line by line
 */
class BlockBattleView : public Town::TownView {
private:
	enum State {
		kFriendly,     ///< friendly monsters: fight or leave
		kAnnounce,     ///< who surprised whom, for a moment
		kAdvance,      ///< groups coming forward, a line at a time
		kOptions,      ///< a member's choices
		kWhichGroup,   ///< which group to fight, ambush or cast on
		kSpellName,    ///< typing the name of a spell
		kSpellRefused, ///< not known, or none of its level left, until a key
		kSpellPerson,  ///< whom of the party to cast on
		kUseWhich,     ///< which item's spell to use
		kConfirm,      ///< fight, or take the orders back
		kTelling,      ///< the round, a line at a time
		kBoon,         ///< MAHAMAN: which boon, in the midst of the round
		kOver,         ///< what was won, or the party's end, until RETURN
		kChest,        ///< the chest's options
		kChestWho,     ///< who of the party deals with it
		kTrapName,     ///< the trap's name typed to disarm it
		kChestTell     ///< what came of it, a line at a time
	};

	BlockSpells _spells;
	Common::ScopedPtr<BlockBattle> _battle;
	TileImage _picture;
	int _pictureMonster = -1;   ///< the picture loaded
	State _state = kAnnounce;
	uint _member = 0;
	bool _ambush = false;
	bool _mayCast = false;
	bool _spellTarget = false;   ///< kWhichGroup is for a spell
	bool _dispelTarget = false;  ///< or for dispelling
	Common::String _input;
	int _spell = 0;
	bool _fromItem = false;   ///< the spell is an item's
	uint _itemSlot = 0;
	uint _refusal = 0;
	int _reachable = 1;
	Common::String _options;
	MessageLines _lines;
	Party _partyBefore;            ///< as it was when the round began, shown until it is told
	uint _line = 0;
	Common::Array<Common::String> _ending;
	bool _wiped = false;   ///< nobody is left standing
	uint _page = 0;        ///< of the lines of the ending, a window full at a time
	Common::ScopedPtr<BlockChest> _chest;
	const Reward *_reward = nullptr;   ///< handed out after the experience, or the chest
	int _goldFactor = 1;
	bool _chestFirst = false;
	int _deed = BlockChest::kOpen;
	uint _chestMember = 0;
	Common::Array<Common::String> _notes;   ///< "chest_notes": the name each member was told
	bool _notesShown = false;               ///< SPACE shows and hides them
	BlockChest::Result _chestResult = BlockChest::kAgain;
	TileImage _chestPicture;
	bool _chestShown = false;   ///< REWARDS 38: the chest in place of the monsters

	void nextRound();
	/** After the advance: the surprise, or the orders */
	void beginOrders();
	/** The front group's picture */
	void loadPicture();
	void askMember(uint member);
	void fightOrder(bool ambush);
	void dispelOrder();
	/** CUTIL 19 to 24 */
	void spellOrder();
	void spellTarget();
	/** The spell ordered, or the item's */
	void orderCast(int target);
	/** CUTIL 8 and 9: the broken items dropped, those with a spell listed */
	Common::Array<uint> usableItems();
	void playRound();
	void tellRound();
	/** After the lines told: the boon, or the next round */
	void toldRound();
	uint lineFrames() const;
	void finish();
	/** REWARDS 86: back to the square the party came from */
	void ranAway();
	/** MALOR: the square the spell picked */
	void teleported();
	/** Block @p block's square (@p x, @p y) on the level the party is on */
	void placeAt(uint block, int x, int y);
	void victory();
	/** REWARDS 44: the deed chosen, then who does it */
	void chestDeed(uint member);
	/** After the lines of the chest: its options again, or on */
	void chestDone();
	/** REWARDS 34: the treasure, unless nobody is standing */
	void handOut();

	void chooseOptions(uint16 ascii);
	void chooseUseWhich(uint16 ascii);
	void chooseWhichGroup(uint16 ascii);
	void chooseSpellName(uint16 ascii);
	void chooseOver(uint16 ascii);
	void chooseChest(uint16 ascii);
	void chooseChestWho(uint16 ascii);

protected:
	void drawBackground(Screens &screens) override;
	void drawTown(Screens &screens) override;
	const Party &shownParty() const override;
	void choose(int result, uint16 ascii) override;
	void timeout() override;

public:
	BlockBattleView() : TownView("BlockBattle") {}

	/** RUNNER 51: a fight over the maze view */
	static void start(int monsterId, int roomKind);
};

} // End of namespace InMaze
} // End of namespace Wizardry

#endif
