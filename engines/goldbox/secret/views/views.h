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

#ifndef GOLDBOX_SECRET_VIEWS_VIEWS_H
#define GOLDBOX_SECRET_VIEWS_VIEWS_H

#include "goldbox/secret/views/add_character_view.h"
#include "goldbox/secret/views/credits_view.h"
#include "goldbox/secret/views/modify_character_view.h"
#include "goldbox/secret/views/start_menu_view.h"
#include "goldbox/secret/views/title_view.h"

namespace Goldbox {
namespace Secret {
namespace Views {

struct Views {
	TitleView _title;
	CreditsView _credits;
	StartMenuView _startMenu;
	AddCharacterView _addCharacter; ///< replaces the shared one by name
	ModifyCharacterView _modifyCharacter; ///< as above
};

} // namespace Views
} // namespace Secret
} // namespace Goldbox

#endif // GOLDBOX_SECRET_VIEWS_VIEWS_H
