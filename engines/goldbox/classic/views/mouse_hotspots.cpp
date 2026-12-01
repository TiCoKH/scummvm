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

#include "goldbox/classic/views/mouse_hotspots.h"

namespace Goldbox {
namespace Classic {
namespace Views {

void MouseHotspots::clear() {
	_spots.clear();
}

void MouseHotspots::add(const Common::Rect &rect, const Common::KeyState &key) {
	MouseHotspot spot;
	spot._rect = rect;
	spot._key = key;
	_spots.push_back(spot);
}

int MouseHotspots::find(const Common::Point &pos) const {
	for (uint i = 0; i < _spots.size(); ++i) {
		if (_spots[i]._rect.contains(pos))
			return (int)i;
	}
	return -1;
}

bool MouseHotspots::press(const Common::Point &pos) {
	_pressed = find(pos);
	return _pressed != -1;
}

bool MouseHotspots::release(const Common::Point &pos, Common::KeyState &key) {
	const int pressed = _pressed;
	_pressed = -1;
	if (pressed == -1 || find(pos) != pressed)
		return false;
	key = _spots[pressed]._key;
	return true;
}

Common::KeyState MouseHotspots::keyForChar(char c) {
	if (c >= 'a' && c <= 'z')
		c = (char)(c - 'a' + 'A');
	if (c >= 'A' && c <= 'Z')
		return Common::KeyState((Common::KeyCode)(Common::KEYCODE_a + (c - 'A')),
			(uint16)(c - 'A' + 'a'));
	if (c >= '0' && c <= '9')
		return Common::KeyState((Common::KeyCode)(Common::KEYCODE_0 + (c - '0')),
			(uint16)c);
	return Common::KeyState(Common::KEYCODE_INVALID, (uint16)(byte)c);
}

} // namespace Views
} // namespace Classic
} // namespace Goldbox
