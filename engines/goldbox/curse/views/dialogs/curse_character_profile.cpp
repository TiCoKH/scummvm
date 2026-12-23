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

	Common::String text;
	for (uint8 i = 0; i < BASE_CLASS_NUM; ++i) {
		const uint8 level = pc->displayedLevel(i);
		if (level == 0)
			continue;
		if (!text.empty())
			text += "/";
		text += Common::String::format("%d", level);
	}
	return text;
}

} // namespace Dialogs
} // namespace Views
} // namespace Curse
} // namespace Goldbox
