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

#ifndef GOLDBOX_CLASSIC_VIEWS_MOUSE_HOTSPOTS_H
#define GOLDBOX_CLASSIC_VIEWS_MOUSE_HOTSPOTS_H

#include "common/array.h"
#include "common/keyboard.h"
#include "common/rect.h"

namespace Goldbox {
namespace Classic {
namespace Views {

/** A clickable area and the key the original reads for it. */
struct MouseHotspot {
	Common::Rect _rect;
	Common::KeyState _key;
};

/**
 * The clickable areas of a dialog, like the Amiga version's gadgets: a
 * click is answered with the key of the area it was pressed and released
 * on. Areas are in the dialog's own pixel coordinates.
 */
class MouseHotspots {
public:
	/** Drop the areas, to add them again; a press stays until released. */
	void clear();
	void add(const Common::Rect &rect, const Common::KeyState &key);
	/** Index of the area at pos, -1 for none. */
	int find(const Common::Point &pos) const;

	/** Mouse down: remember the area under pos; false if there is none. */
	bool press(const Common::Point &pos);
	/**
	 * Mouse up: true and the area's key if pos is on the pressed area.
	 * Either way the press ends.
	 */
	bool release(const Common::Point &pos, Common::KeyState &key);
	int pressed() const { return _pressed; }
	void cancel() { _pressed = -1; }

	/** The key a hotkey letter or digit is typed with. */
	static Common::KeyState keyForChar(char c);

private:
	Common::Array<MouseHotspot> _spots;
	int _pressed = -1;
};

} // namespace Views
} // namespace Classic
} // namespace Goldbox

#endif
