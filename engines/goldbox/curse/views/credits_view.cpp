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

#include "goldbox/curse/views/credits_view.h"
#include "goldbox/curse/curse_frames.h"
#include "goldbox/vm_interface.h"

namespace Goldbox {
namespace Curse {
namespace Views {

namespace {

// Where each line of the credits ("credits.<n>" in the strings) goes.
struct Credit {
	uint8 col;
	uint8 row;
	uint8 color;
};

const Credit kCredits[] = {
	{  2,  1, 10 },
	{  6,  2, 10 },
	{  9,  2, 11 },
	{ 20,  2, 10 },
	{ 24,  2, 11 },
	{ 10,  4, 10 },
	{ 11,  5, 14 },
	{ 21,  5, 10 },
	{ 25,  5, 14 },
	{ 14,  6, 11 },
	{ 11,  7, 11 },
	{  1,  9, 10 },
	{ 18,  9, 14 },
	{  2, 11, 14 },
	{  2, 12, 11 },
	{  2, 14, 14 },
	{  2, 15, 11 },
	{  2, 16, 11 },
	{  2, 17, 11 },
	{  2, 19, 14 },
	{  2, 20, 11 },
	{  2, 21, 11 },
	{  2, 22, 11 },
	{ 22, 11, 14 },
	{ 22, 12, 11 },
	{ 22, 13, 11 },
	{ 22, 14, 11 },
	{ 22, 15, 11 },
	{ 22, 16, 11 },
	{ 22, 18, 14 },
	{ 22, 19, 11 },
	{ 22, 20, 11 },
	{ 22, 21, 11 },
	{ 22, 22, 11 },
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
	delaySeconds(10);
}

void CreditsView::timeout() {
	replaceView("StartMenu");
}

} // namespace Views
} // namespace Curse
} // namespace Goldbox
