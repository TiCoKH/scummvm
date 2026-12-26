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

#include "ultima/ultima2/views/fmt/towns_intro.h"

#include "common/system.h"
#include "common/textconsole.h"
#include "common/util.h"
#include "ultima/shared/fmt/fmt_string_util.h"
#include "ultima/shared/fmt/fmtowns_resources.h"
#include "ultima/shared/fmt/tiff_loader.h"
#include "ultima/shared/fmt/towns_screen.h"
#include "ultima/shared/fmt/towns_sjis_rasterizer.h"

namespace Ultima {
namespace Ultima2 {
namespace Views {

// The original waits in loops, so this is an estimate for one unit
static const uint32 DELAY_MILLIS = 100;

static const int PICTURE_X = 31;
static const int PICTURE_Y = 16;
static const int TEXT_COLUMNS = 71;

enum IntroOp {
	INTRO_PICTURE,
	INTRO_TEXT,
	INTRO_LINE,			// Start a new line
	INTRO_WAIT,
	INTRO_WAIT_ENGLISH	// Not in the original. The English text is longer.
};

struct IntroStep {
	IntroOp _op;
	int _value;
};

static const char *const TEXT_KEYS[] = {
	"intro.slide1_1", "intro.slide1_2", "intro.slide1_3", "intro.slide1_4",
	"intro.slide1_5", "intro.slide1_6",
	"intro.slide2_1", "intro.slide2_2", "intro.slide2_3", "intro.slide2_4",
	"intro.slide3_1", "intro.slide3_2", "intro.slide3_3", "intro.slide3_4",
	"intro.slide3_5", "intro.slide3_6",
	"intro.slide4_1", "intro.slide4_2", "intro.slide4_3", "intro.slide4_4"
};

static const IntroStep STEPS[] = {
	{ INTRO_PICTURE, 0 },
	{ INTRO_TEXT, 0 }, { INTRO_WAIT, 50 }, { INTRO_LINE, 1 },
	{ INTRO_TEXT, 1 }, { INTRO_WAIT, 50 }, { INTRO_LINE, 1 },
	{ INTRO_TEXT, 2 }, { INTRO_WAIT, 50 }, { INTRO_LINE, 1 },
	{ INTRO_TEXT, 3 }, { INTRO_WAIT, 50 }, { INTRO_LINE, 2 },
	{ INTRO_TEXT, 4 }, { INTRO_WAIT_ENGLISH, 50 },
	{ INTRO_TEXT, 5 }, { INTRO_WAIT, 100 },

	{ INTRO_PICTURE, 1 },
	{ INTRO_TEXT, 6 }, { INTRO_WAIT, 50 }, { INTRO_LINE, 1 },
	{ INTRO_TEXT, 7 }, { INTRO_LINE, 1 }, { INTRO_WAIT, 50 }, { INTRO_LINE, 1 },
	{ INTRO_TEXT, 8 }, { INTRO_LINE, 1 }, { INTRO_WAIT, 50 },
	{ INTRO_TEXT, 9 }, { INTRO_LINE, 1 }, { INTRO_WAIT, 100 },

	{ INTRO_PICTURE, 2 },
	{ INTRO_TEXT, 10 }, { INTRO_WAIT, 50 }, { INTRO_LINE, 1 },
	{ INTRO_TEXT, 11 }, { INTRO_LINE, 1 }, { INTRO_WAIT, 50 },
	{ INTRO_TEXT, 12 }, { INTRO_LINE, 1 }, { INTRO_WAIT, 50 },
	{ INTRO_TEXT, 13 }, { INTRO_LINE, 1 }, { INTRO_WAIT, 50 },
	{ INTRO_TEXT, 14 }, { INTRO_LINE, 1 }, { INTRO_WAIT, 50 },
	{ INTRO_TEXT, 15 }, { INTRO_LINE, 1 }, { INTRO_WAIT, 100 },

	{ INTRO_PICTURE, 3 },
	{ INTRO_TEXT, 16 }, { INTRO_WAIT, 50 }, { INTRO_LINE, 1 },
	{ INTRO_TEXT, 17 }, { INTRO_LINE, 1 }, { INTRO_WAIT, 50 }, { INTRO_LINE, 1 },
	{ INTRO_TEXT, 18 }, { INTRO_WAIT, 20 }, { INTRO_LINE, 1 },
	{ INTRO_TEXT, 19 }, { INTRO_WAIT, 200 }
};

void TownsIntro::loadPictures() {
	for (int i = 0; i < kPictures; ++i) {
		const Common::String name = Common::String::format("UT2_%d.TIF", i + 1);
		if (Shared::TIFFLoader::loadTIFFImage(name, &_pictures[i]) &&
				_pictures[i].format.bytesPerPixel == 2)
			continue;
		warning("TownsIntro: Could not load %s", name.c_str());
		_pictures[i].free();
	}
}

void TownsIntro::showPicture(int number) {
	Shared::TownsScreen &scr = screen();
	const Graphics::Surface &picture = _pictures[number];

	scr.setWritePage(1);
	if (picture.getPixels())
		scr.putPixelBlock((const byte *)picture.getPixels(), picture.pitch * picture.h,
			PICTURE_X, PICTURE_Y, picture.w, picture.h, 16);
	scr.setWritePage(0);

	_storyBox->prepare();
	_storyBox->setCursor(0, 0);
	_isLineDue = false;
}

void TownsIntro::showText(int number) {
	_storyBox->applyFont();
	Common::String text = _resources->text(TEXT_KEYS[number]);
	if (!Shared::FMTownsResources::isJapanese()) {
		if (_isLineDue)
			_storyBox->advanceLine();
		_isLineDue = false;
		int column = _storyBox->state().cursorColumn;
		text = Shared::wrapWords(text, TEXT_COLUMNS, column);
	}
	_storyBox->printSjis(text.c_str());
}

void TownsIntro::showNextSteps() {
	const bool isJapanese = Shared::FMTownsResources::isJapanese();

	while (_step < ARRAYSIZE(STEPS)) {
		const IntroStep &step = STEPS[_step++];
		switch (step._op) {
		case INTRO_PICTURE:
			showPicture(step._value);
			break;
		case INTRO_TEXT:
			showText(step._value);
			break;
		case INTRO_LINE:
			// An English text can fill the box, so its lines must not move up early
			_isLineDue = true;
			for (int i = 0; isJapanese && i < step._value; ++i)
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

void TownsIntro::finish() {
	sound().stopTune();
	_isRunning = false;
	replaceView("TownsTitle");
}

void TownsIntro::start() {
	Shared::TownsScreen &scr = screen();
	scr.setupDemoLayout(Shared::FMTOWNS_DEFAULT_PALETTE);
	scr.drawMainScreenFrame(0, 24, 640, 400, 0);

	Graphics::Surface header;
	if (!Shared::TIFFLoader::loadTIFFImage("HEADTTL.TIF", &header))
		warning("TownsIntro: Could not load the header");
	scr.drawHeader(header, _resources->text("intro.header"), *_rasterizer);
	header.free();

	loadPictures();
	_storyBox = createBox(29, 362, 592, 52, TEXT_COLUMNS, 2, 15, 15, 10);
	scr.setLegacyDisplayPage(2);
	sound().playCdTrack(kCdTrackTitle);

	_step = 0;
	_isRunning = true;
	showNextSteps();
}

void TownsIntro::freeResources() {
	delete _storyBox;
	_storyBox = nullptr;
	for (Graphics::Surface &picture : _pictures)
		picture.free();
	if (_isRunning)
		sound().stopTune();
	_isRunning = false;
	TownsGameView::freeResources();
}

TownsIntro::TownsIntro() : TownsGameView("TownsIntro") {
}

TownsIntro::~TownsIntro() {
	TownsIntro::freeResources();
}

bool TownsIntro::msgKeypress(const Graphics::Views::KeypressMessage &msg) {
	if (_isRunning)
		finish();
	return true;
}

bool TownsIntro::tick() {
	if (_isRunning && g_system->getMillis() >= _nextTime)
		showNextSteps();
	return TownsGameView::tick();
}

} // namespace Views
} // namespace Ultima2
} // namespace Ultima
