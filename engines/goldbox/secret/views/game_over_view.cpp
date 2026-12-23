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

#include "goldbox/secret/views/game_over_view.h"
#include "goldbox/classic/classic_engine.h"
#include "goldbox/vm_interface.h"

namespace Goldbox {
namespace Secret {
namespace Views {

bool GameOverView::msgKeypress(const KeypressMessage &msg) {
	(void)msg;
	Classic::g_engine->leaveDefeatedGame();
	return true;
}

void GameOverView::draw() {
	Surface s = getSurface();
	s.clear();
	s.drawWindow(1, 1, 38, 22, 0);
	s.writeStringC(2, 6, 10, VmInterface::getString("gameover.rejoice1"));
	s.writeStringC(2, 7, 10, VmInterface::getString("gameover.rejoice2"));
	s.writeStringC(0, 24, 13, VmInterface::getString("prompts.anykey"));
}

} // namespace Views
} // namespace Secret
} // namespace Goldbox
