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

#ifndef WIZARDRY_UI_DATA_PAGES_H
#define WIZARDRY_UI_DATA_PAGES_H

#include "wizardry/game/items.h"
#include "wizardry/game/maze.h"
#include "wizardry/game/monsters.h"
#include "wizardry/game/treasure.h"
#include "wizardry/gfx/text_window.h"
#include "wizardry/resources/messages.h"
#include "wizardry/resources/picture_file.h"
#include "wizardry/resources/scenario_file.h"

namespace Wizardry {

/**
 * Pages of the debug gallery that show the data of the scenario: one
 * item, one monster, one reward, one character (Wizardry IV and V), one
 * person (Wizardry V) and the list of spells. They
 * only draw; the first row of the window is the heading, and the last
 * row is left free for the gallery's line of keys.
 */
class DataPages {
public:
	static void drawItem(TextWindow &window, const MessageFile &messages, const ItemList &items, uint id);
	static void drawMonster(TextWindow &window, const MessageFile &messages, const MonsterList &monsters, uint id);
	/** A reward table: its chest and traps, then each entry, gold or a range of items */
	static void drawReward(TextWindow &window, const MessageFile &messages, const RewardList &rewards, uint id);

	/** Wizardry IV: the number of character records, the adventurers */
	static uint characterCount(const ScenarioFile &scenario);

	/**
	 * Wizardry IV: an adventurer's record, with the picture of word 28
	 * and the next of its party (word 62)
	 * @param pictureRight  Column after the picture, which ends on the
	 * row above the last
	 */
	static void drawCharacter(TextWindow &window, const MessageFile &messages, const ItemList &items,
		const ScenarioFile &scenario, const PictureFile &pictures, uint id, int pictureRight);

	/** Wizardry V: a record of PLAYER.DATA, one of @p count */
	static void drawCharacterWizardry5(TextWindow &window, const MessageFile &messages, const ItemList &items,
		const byte *record, uint id, uint count);

	/**
	 * Wizardry V: a person (record type 6), named by message 11000 + id.
	 * Word 3 is the monster met; the reactions and the sixteen-word
	 * scripts after them are shown as numbers.
	 * @param first  First line shown
	 * @returns the number of lines
	 */
	static uint drawPerson(TextWindow &window, const MessageFile &messages, const ScenarioFile &scenario, uint id,
		uint first);

	/**
	 * Wizardry V: a record of any type as words, from byte @p first on,
	 * with the name of an item or a monster. The layouts are still to be
	 * read.
	 */
	static void drawRecord(TextWindow &window, const MessageFile &messages, const ScenarioFile &scenario,
		RecordType type, uint id, uint first);

	/** How many bytes of a record drawRecord() shows at a time */
	static uint recordBytesPerPage(const TextWindow &window);

	/**
	 * The spells by number, from the first one given, as many as fit in
	 * two columns
	 */
	static void drawSpells(TextWindow &window, const MessageFile &messages, int first);

	/** How many spells drawSpells() shows at a time */
	static int spellsPerPage(const TextWindow &window);
};

} // End of namespace Wizardry

#endif
