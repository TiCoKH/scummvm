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

#include "goldbox/secret/views/credits_view.h"
#include "goldbox/secret/secret_frames.h"
#include "goldbox/vm_interface.h"

namespace Goldbox {
namespace Secret {
namespace Views {

namespace {

// Where each line of the credits ("credits.<n>" in the strings) goes.
struct Credit {
	uint8 col;
	uint8 row;
	uint8 color;
};

const Credit kCredits[] = {
	{  7,  0,  5 },
	{  2,  3,  5 },
	{  2,  4, 14 },
	{ 22,  4,  5 },
	{  2,  5, 14 },
	{  2,  7,  5 },
	{  2,  8, 14 },
	{  2,  9, 14 },
	{ 22, 10, 14 },
	{  2, 11,  5 },
	{ 22, 11, 14 },
	{  2, 12, 14 },
	{  2, 13, 14 },
	{  2, 14, 14 },
	{  2, 15, 14 },
	{  2, 16, 14 },
	{ 22, 16,  5 },
	{ 22, 17, 14 },
	{  2, 19,  5 },
	{ 12, 19, 14 },
	{  2, 20, 14 },
	{  2, 21, 14 }
};

} // namespace

bool CreditsView::msgKeypress(const KeypressMessage &msg) {
	timeout();
	return true;
}

void CreditsView::draw() {
	Surface s = getSurface();
	s.clear();
	drawCreditsFrame(s);
	for (uint i = 0; i < ARRAYSIZE(kCredits); ++i) {
		s.writeStringC(kCredits[i].col, kCredits[i].row, kCredits[i].color,
			VmInterface::getString(Common::String::format("credits.%u", i + 1)));
	}
	delaySeconds(80);
}

void CreditsView::timeout() {
	replaceView("StartMenu");
}

} // namespace Views
} // namespace Secret
} // namespace Goldbox
