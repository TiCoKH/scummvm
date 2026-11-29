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

#include "goldbox/poolrad/views/dialogs/poolrad_character_profile.h"
#include "goldbox/classic/classic_engine.h"
#include "goldbox/data/adnd_character.h"

namespace Goldbox {
namespace Poolrad {
namespace Views {
namespace Dialogs {

const uint8 PoolradCharacterProfile::kHeadDaxBlockIds[14] = {
	0x00, 0x08, 0x09, 0x0D,
	0x10, 0x12, 0x16, 0x22,
	0x2D, 0x33, 0x35, 0x39,
	0x43, 0x44
};

const uint8 PoolradCharacterProfile::kBodyDaxBlockIds[12] = {
	0x01, 0x02, 0x03, 0x04,
	0x07, 0x08, 0x12, 0x05,
	0x1A, 0x21, 0x23, 0x25
};

void PoolradCharacterProfile::drawPortrait() {
	drawWindow(28, 1, 38, 11);
	if (!_adnd)
		return;
	// ViewChar: the portrait only when portraits are on (Alter > Pics).
	if (Classic::g_engine && !Classic::g_engine->portraitsOn())
		return;

	_portraitDisplay.loadHead(kHeadDaxBlockIds[_adnd->portrait.head - 1]);
	_portraitDisplay.loadBody(kBodyDaxBlockIds[_adnd->portrait.body - 1]);

	Surface s = getSurface();
	_portraitDisplay.render(&s, 28, 1);
}

} // namespace Dialogs
} // namespace Views
} // namespace Poolrad
} // namespace Goldbox
