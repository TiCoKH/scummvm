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

#ifndef GOLDBOX_CURSE_DATA_CURSE_IMPORT_H
#define GOLDBOX_CURSE_DATA_CURSE_IMPORT_H

#include "common/array.h"
#include "common/str.h"
#include "common/stream.h"

namespace Goldbox {
namespace Curse {

class CurseCharacter;

/** A Hillsfar character file (.HIL): the fields Curse imports. */
struct HillsfarRecord {
	static const uint32 kSize = 188;

	Common::String name;
	uint8 strength = 0;
	uint8 strException = 0;
	uint8 otherAbilities[5] = {}; ///< Intelligence to Charisma
	uint8 alignment = 0;
	uint8 chimeCharges = 0;
	uint16 age = 0;
	uint8 hpCurrent = 0;
	uint8 hpMax = 0;
	uint8 wandCharges = 0;
	uint8 setsScriptFlag = 0;
	uint32 gold = 0;
	uint8 gender = 0;
	uint8 race = 0;
	uint32 experience = 0;
	uint8 classCode = 0;
	uint8 ringCharges = 0;
	uint8 healingPotions = 0;
	uint8 isCleric = 0;
	uint8 isMage = 0;
	uint8 isFighter = 0;
	uint8 isThief = 0;

	/** False for a stream of another size. */
	bool load(Common::SeekableReadStream &stream);
};

/**
 * MergeHillsfarRecord: the better ability scores, experience, age and money
 * of a Hillsfar character into a Curse or Pool one of the same name, levels
 * from the Hillsfar class flags, automatic training and the Hillsfar hit
 * points.
 */
void mergeHillsfar(CurseCharacter &pc, const HillsfarRecord &rec);

/** LoadChar's Hillsfar character made from scratch, then trained. */
void createFromHillsfar(CurseCharacter &pc, const HillsfarRecord &rec);

/**
 * The items a merge into a Curse character gives for the Hillsfar chime,
 * wand, ring and healing potions, as Curse item records (63 bytes each).
 */
void appendHillsfarItems(const HillsfarRecord &rec, Common::Array<byte> &items);

/** Effects of a Pool .SPC file Curse keeps: the racial ones. */
bool isImportedPoolEffect(uint8 id);

} // namespace Curse
} // namespace Goldbox

#endif // GOLDBOX_CURSE_DATA_CURSE_IMPORT_H
