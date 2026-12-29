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

enum Goal {
	kGoalNone,
	kGoalAmulet,   ///< Wizardry I: Werdna's amulet, item 94
	kGoalStaff,    ///< Wizardry II: the Staff of Gnilda, item 124, by one alone
	kGoalOrb,      ///< Wizardry III: the Orb of Earithin, item 1, if it is given up
	kGoalSorn      ///< Wizardry V: item 131, the Sorn slain
};

/** Where a release's program differs from the others, worked out from its profile */
struct Rules {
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
	/** Wizardry IV with LINES.24 on the disk (global 2063): windows sit a row higher */
	bool linesOf24 = false;

	/** Japanese Wizardry I: its own screens, menus and texts */
	bool japaneseScreens = false;

	/** Japanese Wizardry I and Wizardry II: one partner group fewer comes along */
	bool fewerPartnerGroups = false;

	/** Added to the level for the dice of the crossbow bolt and the exploding box */
	int16 trapDice = 0;

	/** DOS Wizardry II and III, and the C64: spells pass over the dead without a word */
	bool spellsSkipDead = false;

	/** PC-98 Wizardry II and III: the afraid and the asleep keep a party going */
	bool asleepStillStand = false;

	/** The far edge of a door on the right, two or three squares ahead; 0 where it does not show */
	uint16 doorEdgeGlyph = 0x80;

	/** Japanese Wizardry I: a typed name takes the first spell it fits, known or not */
	bool spellByFirstFit = false;

	/** Japanese Wizardry I: any item with a spell is used in a fight, equipped or not */
	bool anyItemWithSpellInFight = false;

	/** Japanese Wizardry I: elsewhere one step in eight for each member */
	bool poisonEveryStep = false;

	/** A week at the inn makes a character older; not in Japanese Wizardry I */
	bool restAges = true;

	/** The tavern's character sheet offers I)DENTIFY; not in Japanese Wizardry I */
	bool tavernIdentifies = true;

	/** PC-98 and C64 Wizardry V: 35 to 69 of 100 fight areas have fights more often, not 33 or 50 */
	bool moreFightAreas = false;

	/** PC-98 and C64 Wizardry V: each group behind the Sorn always has one more, not half the time */
	bool sornGroupsGrow = false;

	/** Wizardry V: how many groups show their picture in a fight; the C64 only one */
	uint fightPictures = 2;

	/** The shop asks before it buys an equipped item; Japanese Wizardry I does not */
	bool sellEquippedAsks = true;
};

Rules makeRules(const Profile &profile);

} // End of namespace Wizardry

#endif
