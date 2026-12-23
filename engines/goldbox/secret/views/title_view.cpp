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

#include "goldbox/secret/views/title_view.h"
#include "goldbox/gfx/backend/gfx_backend.h"
#include "goldbox/secret/title_music.h"
#include "goldbox/vm_interface.h"

namespace Goldbox {
namespace Secret {
namespace Views {

namespace {

// What each step shows: a full screen, then a smaller picture over it.
struct TitleStep {
	uint8 screen;
	uint8 overlay; ///< 0 for none
	uint8 col;
	uint8 row;
	uint8 seconds;
};

// SOUND.DAX: the driver, then the instruments and the song.
const uint8 kMusicBlock = 2;

const TitleStep kSteps[] = {
	{ 1, 0, 0, 0, 15 },
	{ 2, 0, 0, 0, 50 },
	{ 2, 3, 2, 5, 50 },
	{ 2, 4, 5, 5, 60 }
};

} // namespace

TitleView::~TitleView() {
	freePictures();
}

void TitleView::freePictures() {
	for (uint i = 0; i < ARRAYSIZE(_pics); ++i) {
		delete _pics[i];
		_pics[i] = nullptr;
	}
}

void TitleView::startMusic() {
	if (g_engine->getSoundMode() == kSoundOff || !g_engine->isSoundEnabled())
		return;
	const Data::DaxBlockPtr song = VmInterface::getDaxManager().load(
		Data::DaxFamily::kSound, kMusicBlock);
	if (!song || !_music.start(song->_data))
		warning("Silver Blades: no title music");
}

bool TitleView::msgFocus(const FocusMessage &msg) {
	View::msgFocus(msg);
	freePictures();
	Data::DaxFileManager &dax = VmInterface::getDaxManager();
	for (uint i = 0; i < ARRAYSIZE(_pics); ++i)
		_pics[i] = g_engine->getGfx().loadTitlePicture(dax, i + 1);
	_step = 0;
	startMusic();
	return true;
}

bool TitleView::msgKeypress(const KeypressMessage &msg) {
	cancelDelay();
	freePictures();
	replaceView("StartMenu");
	return true;
}

void TitleView::draw() {
	if (_step >= ARRAYSIZE(kSteps))
		return;
	const TitleStep &step = kSteps[_step];
	Surface s = getSurface();
	s.clear();
	const Goldbox::Gfx::Pic *screen = _pics[step.screen - 1];
	if (screen)
		screen->draw(&s, 0, 0);
	const Goldbox::Gfx::Pic *overlay = step.overlay ? _pics[step.overlay - 1] : nullptr;
	if (overlay)
		overlay->draw(&s, step.col * FONT_W, step.row * FONT_H);
	delaySeconds(step.seconds);
}

void TitleView::timeout() {
	if (++_step >= ARRAYSIZE(kSteps)) {
		freePictures();
		replaceView("Credits");
		return;
	}
	redraw();
}

} // namespace Views
} // namespace Secret
} // namespace Goldbox
