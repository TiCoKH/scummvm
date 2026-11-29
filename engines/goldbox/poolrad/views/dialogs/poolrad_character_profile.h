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

#ifndef GOLDBOX_POOLRAD_VIEWS_DIALOGS_POOLRAD_CHARACTER_PROFILE_H
#define GOLDBOX_POOLRAD_VIEWS_DIALOGS_POOLRAD_CHARACTER_PROFILE_H

#include "goldbox/classic/views/dialogs/character_profile.h"
#include "goldbox/classic/views/dialogs/portrait_display.h"

namespace Goldbox {
namespace Poolrad {
namespace Views {
namespace Dialogs {

/** Pool's character sheet: the portrait in its window at the top right. */
class PoolradCharacterProfile : public Classic::Views::Dialogs::CharacterProfile {
public:
	PoolradCharacterProfile(const Common::String &name) : CharacterProfile(name) {}

protected:
	void drawPortrait() override;

private:
	/** DAX block of each portrait head (1-14). */
	static const uint8 kHeadDaxBlockIds[14];
	/** DAX block of each portrait body (1-12). */
	static const uint8 kBodyDaxBlockIds[12];

	Classic::Views::Dialogs::PortraitDisplay _portraitDisplay;
};

} // namespace Dialogs
} // namespace Views
} // namespace Poolrad
} // namespace Goldbox

#endif // GOLDBOX_POOLRAD_VIEWS_DIALOGS_POOLRAD_CHARACTER_PROFILE_H
