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

#ifndef GOLDBOX_CLASSIC_VIEWS_SHARED_VIEWS_H
#define GOLDBOX_CLASSIC_VIEWS_SHARED_VIEWS_H

#include "goldbox/classic/views/mainmenu_view.h"
#include "goldbox/classic/views/create_character_view.h"
#include "goldbox/classic/views/add_character_view.h"
#include "goldbox/classic/views/view_character_view.h"
#include "goldbox/classic/views/modify_character_view.h"
#include "goldbox/classic/views/in_game_view.h"
#include "goldbox/classic/views/combat_view.h"
#include "goldbox/classic/views/game_over_view.h"

namespace Goldbox {
namespace Classic {
namespace Views {

/**
 * The views every game has. A game adds its own (title, credits, ending...)
 * in ClassicEngine::createViews(); the shared code finds a view by its name.
 */
struct SharedViews {
	MainmenuView _mainmenu;
	CreateCharacterView _createcharacter;
	AddCharacterView _addcharacter;
	ViewCharacterView _viewcharacter;
	ModifyCharacterView _modifycharacter;
	InGameView _ingame;
	CombatView _combat;
	GameOverView _gameOver;
};

} // namespace Views
} // namespace Classic
} // namespace Goldbox

#endif // GOLDBOX_CLASSIC_VIEWS_SHARED_VIEWS_H
