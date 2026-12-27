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

#include "wizardry/data/scenario_data.h"
#include "wizardry/game/items.h"
#include "wizardry/game/maze.h"
#include "wizardry/game/monsters.h"
#include "wizardry/game/treasure.h"
#include "wizardry/gfx/text_window.h"
#include "wizardry/data/message_data.h"
#include "wizardry/resources/picture_file.h"
#include "wizardry/resources/scenario_file.h"

namespace Wizardry {

/** The pages of the debug gallery that show the scenario's data */
class DataPages {
public:
	static void drawItem(TextWindow &window, const MessageData &messages, const ItemList &items, uint id);
	static void drawMonster(TextWindow &window, const MessageData &messages, const MonsterList &monsters, uint id);
	/** A reward table: its chest and traps, then each entry, gold or a range of items */
	static void drawReward(TextWindow &window, const MessageData &messages, const RewardList &rewards, uint id);

	static uint characterCount(const ScenarioData &scenario);

	/** @p pictureRight is the column after the picture */
	static void drawCharacter(TextWindow &window, const MessageData &messages, const ItemList &items,
		const ScenarioData &scenario, const PictureFile &pictures, uint id, int pictureRight);

	/** Wizardry V: a record of PLAYER.DATA, one of @p count */
	static void drawCharacterWizardry5(TextWindow &window, const MessageData &messages, const ItemList &items,
		const byte *record, uint id, uint count);

	/** Wizardry V: a person (record type 6, named by message 11000 + id) */
	static uint drawPerson(TextWindow &window, const MessageData &messages, const ScenarioData &scenario, uint id,
		uint first);

	/** Wizardry V: a record as words, as the layouts are still to be read */
	static void drawRecord(TextWindow &window, const MessageData &messages, const ScenarioFile &scenario,
		RecordType type, uint id, uint first);

	/** How many bytes of a record drawRecord() shows at a time */
	static uint recordBytesPerPage(const TextWindow &window);

	static void drawSpells(TextWindow &window, const MessageData &messages, int first);

	/** How many spells drawSpells() shows at a time */
	static int spellsPerPage(const TextWindow &window);
};

} // End of namespace Wizardry

#endif
