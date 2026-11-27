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

#include "goldbox/curse/views/title_view.h"
#include "goldbox/gfx/backend/gfx_backend.h"
#include "goldbox/vm_interface.h"

namespace Goldbox {
namespace Curse {
namespace Views {

TitleView::~TitleView() {
	freePictures();
}

void TitleView::freePictures() {
	for (uint i = 0; i < ARRAYSIZE(_pics); ++i) {
		delete _pics[i];
		_pics[i] = nullptr;
	}
}

bool TitleView::msgFocus(const FocusMessage &msg) {
	freePictures();
	Data::DaxFileManager &dax = VmInterface::getDaxManager();
	for (uint i = 0; i < ARRAYSIZE(_pics); ++i)
		_pics[i] = g_engine->getGfx().loadTitlePicture(dax, i + 1);
	_step = 0;
	return true;
}

bool TitleView::msgKeypress(const KeypressMessage &msg) {
	timeout();
	return true;
}

void TitleView::draw() {
	Surface s = getSurface();
	switch (_step) {
	case 0:
		s.clear();
		if (_pics[0])
			_pics[0]->draw(&s, 0, 0);
		delaySeconds(5);
		break;
	case 1:
		if (_pics[1])
			_pics[1]->draw(&s, 0, 0);
		if (_pics[2])
			_pics[2]->draw(&s, 6 * FONT_W, 11 * FONT_H);
		delaySeconds(10);
		break;
	case 2:
		if (_pics[3])
			_pics[3]->draw(&s, 0, 11 * FONT_H);
		delaySeconds(10);
		break;
	default:
		break;
	}
}

void TitleView::timeout() {
	if (++_step > 2) {
		freePictures();
		replaceView("Credits");
		return;
	}
	redraw();
}

} // namespace Views
} // namespace Curse
} // namespace Goldbox
