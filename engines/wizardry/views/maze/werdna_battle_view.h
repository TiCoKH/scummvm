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

#ifndef WIZARDRY_VIEWS_MAZE_WERDNA_BATTLE_VIEW_H
#define WIZARDRY_VIEWS_MAZE_WERDNA_BATTLE_VIEW_H

#include "common/ptr.h"
#include "wizardry/game/werdna_battle.h"
#include "wizardry/ui/battle_pictures.h"
#include "wizardry/views/town/town_view.h"

namespace Wizardry {
namespace InMaze {

/**
 * A fight of Wizardry IV: Werdna gives his order, then the round is told
 * line by line.
 */
class WerdnaBattleView : public Town::TownView {
private:
	enum State {
		kAnnounceParty,   ///< who the adventurers are, for a moment
		kInquisition,     ///< no one expects it, for a moment
		kAnnounce,        ///< who surprised whom, for a moment
		kOptions,         ///< Werdna's choices
		kWhichEnemy,      ///< which adventurer to fight
		kSpellName,       ///< typing the name of a spell
		kSpellPick,       ///< several known spells fit the name typed: which one
		kRefusal,         ///< why the spell cannot be cast, until a key
		kBoon,            ///< HAMAN or MAHAMAN: which boon of the gods
		kUseWhich,        ///< which of Werdna's items to use
		kConfirm,         ///< fight, or take the order back
		kTelling,         ///< the round, a line at a time
		kSinking,         ///< the pictures of those out of the fight sinking, a row at a time
		kSacrifice,       ///< Kadorto's verdict on Hawkwind's offering, for a moment
		kHerald,          ///< the herald's trumpet, for a moment, then another fight
		kOver             ///< how it ended, until RETURN
	};

	Common::ScopedPtr<WerdnaBattle> _battle;
	int _kind = Werdna::kPartyFixed;   ///< global 31
	bool _wandering = false;           ///< global 20
	bool _rearm = false;               ///< ran from a kind 3 party
	bool _ranAway = false;             ///< ran from any party
	BattlePictures _pictures;
	Common::Array<int> _shownPictures;   ///< CINIT 19's bytes 596: who the pictures show
	bool _picturesSent = false;
	State _state = kAnnounce;
	Common::Array<Common::String> _partyLines;
	Common::String _options;
	Common::String _typed;
	Common::String _refusal;
	Common::Array<int> _matches;   ///< the spells of the pick list
	Common::Array<uint> _usable;   ///< Werdna's items that can be used
	MessageLines _lines;
	uint _line = 0;
	Common::Array<Common::String> _ending;

	/** CINIT 19: the pictures of the able adventurers among the first four */
	Common::Array<int> ablePictures() const;
	/** Shows them, when they change */
	void loadPictures();
	/** After the party is named: the Inquisition, or straight on */
	void partyNamed();
	void announce();
	/** Text lines that stay a while */
	void showLines(State state, uint first, uint count, uint frames);
	void showNightmares();
	/** Poison and waking up, then the round begins */
	void nextRound();
	/** The pictures of those out of the fight sink first, under what was told last */
	void sinkPictures();
	void beginRound();
	void askWerdna();
	void orderSpell(int spell);
	void typeSpell(uint16 ascii);
	void confirm();
	void playRound();
	void tellRound();
	/** After the telling: a boon to choose, or the next round */
	void roundTold();
	/** How long a line of the fight stays: the delay set with T in the maze */
	uint lineFrames() const;
	void finish();

protected:
	void drawBackground(Screens &screens) override;
	void drawTown(Screens &screens) override;
	void choose(int result, uint16 ascii) override;
	void timeout() override;

public:
	WerdnaBattleView() : TownView("WerdnaBattle") {}

	/**
	 * Starts a fight against a party of adventurers over the current view
	 * @param firstAdventurer  The character record of the first of them
	 * @param kind  A Werdna::PartyKind: below kPartyFixed the others
	 *              are drawn from the tables of the level
	 * @param wandering  Global 20: met by a patrol (RUNNER 58), not
	 *                   waiting on a square
	 * @returns false if there is nobody to fight
	 */
	static bool start(int firstAdventurer, int kind, bool wandering);

	/**
	 * CUTIL 43: Werdna ran from a party whose fates are not kept (global
	 * 31 = 3), so the patrol of his square lies in wait again. Asked once.
	 */
	static bool takeRearm();

	/**
	 * CUTIL 43: Werdna ran away, so SPECIALS 95 puts him back on the square
	 * before. Asked once.
	 */
	static bool takeRanAway();
};

} // End of namespace InMaze
} // End of namespace Wizardry

#endif
