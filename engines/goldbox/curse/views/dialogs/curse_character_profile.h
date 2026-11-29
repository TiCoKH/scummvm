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

#ifndef GOLDBOX_CURSE_VIEWS_DIALOGS_CURSE_CHARACTER_PROFILE_H
#define GOLDBOX_CURSE_VIEWS_DIALOGS_CURSE_CHARACTER_PROFILE_H

#include "goldbox/classic/views/dialogs/character_profile.h"

namespace Goldbox {
namespace Curse {
namespace Views {
namespace Dialogs {

/**
 * Curse's character sheet: no portrait, and a dual-classed human's levels
 * include the class given up while it still counts.
 */
class CurseCharacterProfile : public Classic::Views::Dialogs::CharacterProfile {
public:
	CurseCharacterProfile(const Common::String &name) : CharacterProfile(name) {}

protected:
	Common::String levelText() const override;
};

} // namespace Dialogs
} // namespace Views
} // namespace Curse
} // namespace Goldbox

#endif // GOLDBOX_CURSE_VIEWS_DIALOGS_CURSE_CHARACTER_PROFILE_H
