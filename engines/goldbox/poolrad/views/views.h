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

#ifndef GOLDBOX_POOLRAD_VIEWS_VIEWS_H
#define GOLDBOX_POOLRAD_VIEWS_VIEWS_H

#include "goldbox/poolrad/views/title_view.h"
#include "goldbox/poolrad/views/credits_view.h"
#include "goldbox/poolrad/views/codewheel_view.h"
#include "goldbox/poolrad/views/amiga/amiga_intro_view.h"
#include "goldbox/engine.h"
#include "goldbox/classic/views/mainmenu_view.h"
#include "goldbox/classic/views/create_character_view.h"
#include "goldbox/classic/views/add_character_view.h"
#include "goldbox/classic/views/view_character_view.h"
#include "goldbox/classic/views/modify_character_view.h"
#include "goldbox/classic/views/in_game_view.h"
#include "goldbox/classic/views/combat_view.h"
#include "goldbox/classic/views/game_over_view.h"
#include "goldbox/poolrad/views/win_game_view.h"

namespace Goldbox {
namespace Poolrad{
namespace Views {

struct Views {
	Views() {
		// The Amiga version only: its intro program.
		if (g_engine->getPlatform() == Common::kPlatformAmiga)
			_amigaIntro = new AmigaIntroView();
	}
	~Views() {
		delete _amigaIntro;
	}

	TitleView _title;
	AmigaIntroView *_amigaIntro = nullptr;
	CreditsView _credits;
	CodewheelView _codewheel;
	MainmenuView _mainmenu;
	CreateCharacterView _createcharacter;
	AddCharacterView _addcharacter;
	ViewCharacterView _viewcharacter;
	ModifyCharacterView _modifycharacter;
	InGameView _ingame;
	CombatView _combat;
	GameOverView _gameOver;
	WinGameView _winGame;
};

} // namespace Views
} // namespace Poolrad
} // namespace Goldbox

#endif
