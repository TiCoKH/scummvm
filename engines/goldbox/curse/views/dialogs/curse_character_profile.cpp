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

#include "goldbox/curse/views/dialogs/curse_character_profile.h"
#include "goldbox/curse/data/curse_character.h"

namespace Goldbox {
namespace Curse {
namespace Views {
namespace Dialogs {

Common::String CurseCharacterProfile::levelText() const {
	const CurseCharacter *pc = static_cast<const CurseCharacter *>(_adnd);

	// ClassCal.CurrentDualClassLevel: a human's first class with levels.
	uint8 dualLevel = 0;
	if (pc->race == ::Goldbox::Data::R_HUMAN) {
		int i = 0;
		while (i < 7 && pc->levels.levels[i] == 0)
			++i;
		dualLevel = pc->levels.levels[i];
	}

	Common::String text;
	for (int i = 0; i < 8; ++i) {
		const uint8 level = pc->levels.levels[i];
		const uint8 old = pc->oldClassLevels[i];
		if (level == 0 && (old == 0 || old >= dualLevel))
			continue;
		if (!text.empty())
			text += "/";
		text += Common::String::format("%d", level + old);
	}
	return text;
}

} // namespace Dialogs
} // namespace Views
} // namespace Curse
} // namespace Goldbox
