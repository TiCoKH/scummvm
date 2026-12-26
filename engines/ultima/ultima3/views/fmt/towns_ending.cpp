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

#include "ultima/ultima3/views/fmt/towns_ending.h"

#include "common/algorithm.h"
#include "common/system.h"
#include "common/textconsole.h"
#include "common/util.h"
#include "ultima/shared/fmt/tiff_loader.h"
#include "ultima/shared/fmt/towns_screen.h"
#include "ultima/ultima3/towns_music.h"
#include "ultima/ultima3/ultima3.h"

namespace Ultima {
namespace Ultima3 {
namespace Views {

static const uint32 PICTURE_MILLIS = 25;

static const int PICTURE_X = 32;
static const int PICTURE_Y = 24;
static const int PICTURE_WIDTH = 312;
static const int PICTURE_HEIGHT = 400;

// A picture appears in blocks of 8x8 pixels, two of them at a time
static const int BLOCK_SIZE = 8;
static const int PIXELS_PER_STEP = 2;
static const int PICTURE_STEPS = BLOCK_SIZE * BLOCK_SIZE / PIXELS_PER_STEP;

static const int BACK_COLOR = 13;
static const int HEADER_COLOR = 14;
static const int LAST_LINES = 9;

struct Page {
	int _texts;
	int _picture;		// New one, or -1
	uint16 _color;
};

static const Page PAGES[] = {
	{ 4, 0, 11 },
	{ 2, -1, 11 },
	{ 2, 1, 11 },
	{ 1, -1, 11 },
	{ 3, 2, 15 },		// The king speaks
	{ 3, -1, 11 },
	{ 3, 3, 15 },
	{ 3, 4, 11 },
	{ 2, -1, 11 },
	{ 1, -1, HEADER_COLOR }
};

void TownsEnding::loadPictures() {
	for (int i = 0; i < kPictures; ++i) {
		Graphics::Surface &picture = _pictures[i];
		const Common::String name = Common::String::format("EXOEND%d.TIF", i + 1);
		if (Shared::TIFFLoader::loadTIFFImage(name, &picture) &&
				picture.format.isCLUT8() && picture.w == PICTURE_WIDTH &&
				picture.h == PICTURE_HEIGHT)
			continue;
		warning("TownsEnding: Could not read %s", name.c_str());
		picture.free();
	}
}

void TownsEnding::dissolve() {
	const Graphics::Surface &picture = _pictures[PAGES[_page]._picture];
	const int firstRow = _pictureStep * PIXELS_PER_STEP / BLOCK_SIZE;
	const int firstColumn = _pictureStep * PIXELS_PER_STEP % BLOCK_SIZE;

	if (picture.getPixels()) {
		for (int y = firstRow; y < PICTURE_HEIGHT; y += BLOCK_SIZE) {
			const byte *src = (const byte *)picture.getBasePtr(0, y);
			for (int x = firstColumn; x < PICTURE_WIDTH; x += BLOCK_SIZE) {
				for (int i = 0; i < PIXELS_PER_STEP; ++i)
					_pixels[y * PICTURE_WIDTH + x + i] = src[x + i];
			}
		}
	}
	++_pictureStep;
}

void TownsEnding::drawPicture() {
	screen().putPixelBlock(&_pixels[0], _pixels.size(), PICTURE_X, PICTURE_Y,
		PICTURE_WIDTH, PICTURE_HEIGHT, 8);
}

void TownsEnding::startPage() {
	clearInfo();
	_pictureStep = 0;
	if (PAGES[_page]._picture < 0) {
		showPage();
	} else {
		_nextTime = g_system->getMillis();
		_state = kStatePicture;
	}
}

void TownsEnding::showPage() {
	printPage(_page++);
	if (_page < ARRAYSIZE(PAGES) - 1) {
		_storyBox->advanceLine();
		_state = kStatePage;
	} else {
		// The last two come together
		printPage(_page);
		for (int i = 0; i < LAST_LINES; ++i)
			_storyBox->advanceLine();
		sound().playCdTrack(kCdTrackEpilogue);
		_state = kStateFinished;
	}
	showInfo("ask.more");
}

void TownsEnding::printPage(int page) {
	_storyBox->setFontColor(PAGES[page]._color);
	_storyBox->applyFont();
	for (int i = 1; i <= PAGES[page]._texts; ++i) {
		print(*_storyBox, Common::String::format("ending.epilogue%d_%d", page + 1, i).c_str());
		_storyBox->advanceLine();
	}
}

void TownsEnding::start() {
	openScreen();
	screen().drawMainScreenFrame(0, 24, 640, 400, BACK_COLOR);
	_pictureBox = createBox(26, 22, 320, 404, 39, 24, 15, 11, 0);
	_storyBox = createBox(370, 37, 263, 376, 33, 22, HEADER_COLOR, 15, 0);
	loadPictures();
	_pixels.resize(PICTURE_WIDTH * PICTURE_HEIGHT);
	Common::fill(_pixels.begin(), _pixels.end(), 0);

	sound().playCdTrack(kCdTrackEnding);
	_storyBox->applyFont();
	_storyBox->advanceLine();
	print(*_storyBox, "ending.header");
	_storyBox->advanceLine();
	_storyBox->advanceLine();

	_page = 0;
	startPage();
	present();
}

void TownsEnding::freeResources() {
	delete _storyBox;
	delete _pictureBox;
	_storyBox = nullptr;
	_pictureBox = nullptr;
	for (Graphics::Surface &picture : _pictures)
		picture.free();

	if (_state != kStateNone)
		sound().stopTune();
	_state = kStateNone;
	TownsGameView::freeResources();
}

TownsEnding::TownsEnding() : TownsGameView("TownsEnding") {
}

TownsEnding::~TownsEnding() {
	TownsEnding::freeResources();
}

bool TownsEnding::msgKeypress(const Graphics::Views::KeypressMessage &msg) {
	if (msg.ascii == 0)
		return true;

	switch (_state) {
	case kStatePicture:
		while (_pictureStep < PICTURE_STEPS)
			dissolve();
		drawPicture();
		showPage();
		present();
		break;
	case kStatePage:
		startPage();
		present();
		break;
	case kStateFinished:
		// The original ends here
		replaceView("TownsTitle");
		break;
	default:
		break;
	}
	return true;
}

bool TownsEnding::tick() {
	if (_state == kStatePicture && g_system->getMillis() >= _nextTime) {
		_nextTime = g_system->getMillis() + PICTURE_MILLIS;
		dissolve();
		drawPicture();
		if (_pictureStep == PICTURE_STEPS)
			showPage();
		present();
	}
	return TownsGameView::tick();
}

} // namespace Views
} // namespace Ultima3
} // namespace Ultima
