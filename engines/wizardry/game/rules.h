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

/**
 * Where the program of one release works differently from the others,
 * worked out once from its profile. The game and the views read these
 * rather than asking which platform they run on.
 */
struct Rules {
	/** The game whose rules apply where they differ: 1 to 5 */
	int16 scenario = 1;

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

	/** A week at the inn makes a character older; not in Japanese Wizardry I */
	bool restAges = true;

	/** The tavern's character sheet offers I)DENTIFY; not in Japanese Wizardry I */
	bool tavernIdentifies = true;

	/** The shop asks before it buys an equipped item; Japanese Wizardry I does not */
	bool sellEquippedAsks = true;
};

/**
 * The rules of a release
 * @param profile  nullptr for the Apple II release
 */
Rules makeRules(const Profile *profile, GameType game);

} // End of namespace Wizardry

#endif
