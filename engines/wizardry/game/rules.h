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

#ifndef WIZARDRY_GAME_RULES_H
#define WIZARDRY_GAME_RULES_H

#include "wizardry/profile.h"

namespace Wizardry {

/** What wins a game when it is brought back to town */
enum Goal {
	kGoalNone,
	kGoalAmulet,   ///< Wizardry I: Werdna's amulet, item 94
	kGoalStaff,    ///< Wizardry II: the Staff of Gnilda, item 124, by one alone
	kGoalOrb,      ///< Wizardry III: the Orb of Earithin, item 1, if it is given up
	kGoalSorn      ///< Wizardry V: item 131, the Sorn slain
};

/**
 * Where the program of one release works differently from the others,
 * worked out once from its profile. The game and the views read these
 * rather than asking which platform they run on.
 */
struct Rules {
	/** Which of the original programs the release runs */
	enum Program {
		kProgramMaze,     ///< Wizardry I to III: the town and the maze of 20 x 20 squares
		kProgramWerdna,   ///< Wizardry IV: Werdna in the maze, no town
		kProgramBlock     ///< Wizardry V: the maze of blocks, with its own records and routines
	};

	/** The game whose rules apply where they differ: 1 to 5 */
	int16 scenario = 1;
	Program program = kProgramMaze;

	bool isWerdna() const { return program == kProgramWerdna; }
	bool isBlockMaze() const { return program == kProgramBlock; }

	/** What wins the game; none in Wizardry IV, which ends in the maze */
	Goal goal = kGoalNone;

	/** The castle can be entered: Wizardry I to III and V */
	bool town = true;
	/** Training creates characters; Wizardry II and III take theirs from another scenario */
	bool createsCharacters = true;
	/** Wizardry III: characters are legacies, the tavern lists only those, training offers L)EGATE */
	bool legacies = false;
	/** Wizardry II: the pieces of the knight's armour the party owns are counted */
	bool knightPieces = false;
	/** The gallery can show the scenario's items and monsters: Wizardry I to IV */
	bool galleryRecords = true;
	/**
	 * Wizardry IV with LINES.24 on the disk (global 2063): the party, the
	 * sheet and its windows sit a row higher
	 */
	bool linesOf24 = false;

	/**
	 * Japanese Wizardry I, the 1985 program: its own screens, menus and
	 * texts. Where its game rules differ they have their own fields.
	 */
	bool japaneseScreens = false;

	/** Japanese Wizardry I and Wizardry II: one partner group fewer comes along */
	bool fewerPartnerGroups = false;

	/** Added to the level for the dice of the crossbow bolt and the exploding box */
	int16 trapDice = 0;

	/** DOS Wizardry II and III: spells pass over the dead without a word */
	bool spellsSkipDead = false;

	/** PC-98 Wizardry II and III: the afraid and the asleep keep a party going */
	bool asleepStillStand = false;

	/** Door edge at depth 2 on the right: Wizardry I's stray 0x80, 0 in DOS II and III */
	uint16 doorEdgeGlyph = 0x80;

	/**
	 * Japanese Wizardry I: a typed spell name is the first spell it fits,
	 * not one of those the character knows
	 */
	bool spellByFirstFit = false;

	/** Japanese Wizardry I: any item with a spell is used in a fight, equipped or not */
	bool anyItemWithSpellInFight = false;

	/**
	 * Japanese Wizardry I: poison and healing items work on everyone
	 * after every step, elsewhere on each one time in eight
	 */
	bool poisonEveryStep = false;

	/** A week at the inn makes a character older; not in Japanese Wizardry I */
	bool restAges = true;

	/** The tavern's character sheet offers I)DENTIFY; not in Japanese Wizardry I */
	bool tavernIdentifies = true;

	/** The shop asks before it buys an equipped item; Japanese Wizardry I does not */
	bool sellEquippedAsks = true;
};

/** The rules of a release */
Rules makeRules(const Profile &profile);

} // End of namespace Wizardry

#endif
