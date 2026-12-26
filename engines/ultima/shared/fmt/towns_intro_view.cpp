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

#include "ultima/shared/fmt/towns_intro_view.h"

#include "common/system.h"
#include "common/textconsole.h"
#include "ultima/shared/fmt/fmt_string_util.h"
#include "ultima/shared/fmt/fmtowns_resources.h"
#include "ultima/shared/fmt/tiff_loader.h"
#include "ultima/shared/fmt/towns_screen.h"
#include "ultima/shared/fmt/towns_sjis_rasterizer.h"

namespace Ultima {
namespace Shared {

// The original waits in loops, so this is an estimate for one unit
static const uint32 DELAY_MILLIS = 100;

static const int PICTURE_X = 31;
static const int PICTURE_Y = 16;
static const int TEXT_COLUMNS = 71;

void TownsIntroView::loadPictures() {
	for (int i = 0; i < kPictures; ++i) {
		const char *name = _script._pictureFiles[i];
		if (TIFFLoader::loadTIFFImage(name, &_pictures[i]) &&
				_pictures[i].format.bytesPerPixel == 2)
			continue;
		warning("TownsIntroView: Could not load %s", name);
		_pictures[i].free();
	}
}

void TownsIntroView::showPicture(int number) {
	TownsScreen &scr = screen();
	const Graphics::Surface &picture = _pictures[number];

	scr.setWritePage(1);
	if (picture.getPixels())
		scr.putPixelBlock((const byte *)picture.getPixels(), picture.pitch * picture.h,
			PICTURE_X, PICTURE_Y, picture.w, picture.h, 16);
	scr.setWritePage(0);
	clearText();
}

void TownsIntroView::clearText() {
	_storyBox->prepare();
	_storyBox->setCursor(0, 0);
	_linesDue = 0;
}

void TownsIntroView::showText(int number) {
	_storyBox->applyFont();
	Common::String text = _resources->text(_script._textKeys[number]);
	if (!FMTownsResources::isJapanese()) {
		for (; _linesDue > 0; --_linesDue)
			_storyBox->advanceLine();
		int column = _storyBox->state().cursorColumn;
		text = wrapWords(text, TEXT_COLUMNS, column);
	}
	_storyBox->printSjis(text.c_str());
}

void TownsIntroView::showNextSteps() {
	const bool isJapanese = FMTownsResources::isJapanese();

	while (_step < _script._stepCount) {
		const IntroStep &step = _script._steps[_step++];
		switch (step._op) {
		case INTRO_PICTURE:
			showPicture(step._value);
			break;
		case INTRO_TEXT:
			showText(step._value);
			break;
		case INTRO_CLEAR:
			clearText();
			break;
		case INTRO_LINE:
			// An English text can fill the box, so its lines must not move up early
			_linesDue = 1;
			for (int i = 0; isJapanese && i < step._value; ++i)
				_storyBox->advanceLine();
			break;
		case INTRO_EMPTY_LINE:
			++_linesDue;
			if (isJapanese)
				_storyBox->advanceLine();
			break;
		case INTRO_WAIT_ENGLISH:
			if (isJapanese)
				break;
			// fall through
		case INTRO_WAIT:
			_nextTime = g_system->getMillis() + step._value * DELAY_MILLIS;
			present();
			return;
		}
	}
	finish();
}

void TownsIntroView::finish() {
	sound().stopTune();
	_isRunning = false;
	replaceView("TownsTitle");
}

void TownsIntroView::start() {
	TownsScreen &scr = screen();
	scr.setupDemoLayout(FMTOWNS_DEFAULT_PALETTE);
	scr.drawMainScreenFrame(0, 24, 640, 400, 0);

	Graphics::Surface header;
	if (!TIFFLoader::loadTIFFImage("HEADTTL.TIF", &header))
		warning("TownsIntroView: Could not load the header");
	scr.drawHeader(header, _resources->text("intro.header"), *_rasterizer);
	header.free();

	loadPictures();
	_storyBox = createBox(29, 362, 592, 52, TEXT_COLUMNS, 2, 15, 15, 10);
	scr.setLegacyDisplayPage(2);
	sound().playCdTrack(_script._cdTrack);

	_step = 0;
	_isRunning = true;
	showNextSteps();
}

void TownsIntroView::freeResources() {
	delete _storyBox;
	_storyBox = nullptr;
	for (Graphics::Surface &picture : _pictures)
		picture.free();
	if (_isRunning)
		sound().stopTune();
	_isRunning = false;
	TownsView::freeResources();
}

TownsIntroView::TownsIntroView(const IntroScript &script) : TownsView("TownsIntro"), _script(script) {
}

TownsIntroView::~TownsIntroView() {
	// sound() belongs to the subclass, which is already gone
	_isRunning = false;
	TownsIntroView::freeResources();
}

bool TownsIntroView::msgKeypress(const Graphics::Views::KeypressMessage &msg) {
	if (_isRunning)
		finish();
	return true;
}

bool TownsIntroView::tick() {
	if (_isRunning && g_system->getMillis() >= _nextTime)
		showNextSteps();
	return TownsView::tick();
}

} // namespace Shared
} // namespace Ultima
