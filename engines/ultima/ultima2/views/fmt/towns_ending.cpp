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

#include "ultima/ultima2/views/fmt/towns_ending.h"

#include "common/system.h"
#include "common/util.h"
#include "ultima/shared/fmt/tiff_loader.h"
#include "ultima/shared/fmt/towns_screen.h"
#include "ultima/ultima2/towns_music.h"
#include "ultima/ultima2/ultima2.h"

namespace Ultima {
namespace Ultima2 {
namespace Views {

// The original waits in loops. With this estimate for one unit of its delays,
// the story ends together with the track of the CD.
static const uint32 DELAY_MILLIS = 20;
static const uint32 PICTURE_MILLIS = 25;

static const int PICTURE_X = 10;
static const int PICTURE_Y = 108;
static const int PICTURE_WIDTH = 296;
static const int PICTURE_HEIGHT = 240;
static const int ROWS_PER_FRAME = 4;

static const int BACK_COLOR = 13;

struct StoryStep {
	int _text;				// Number of the line, 0 for none
	int _emptyLines;		// Lines to go down after the text
	int _delay;
	int _picture;			// To show after that, -1 for none
};

static const StoryStep STORY[] = {
	{ 0, 5, 0, 0 },
	{ 1, 2, 200, -1 }, { 2, 1, 150, -1 }, { 3, 1, 150, -1 }, { 4, 1, 150, -1 },
	{ 5, 2, 300, -1 }, { 6, 1, 150, -1 }, { 7, 1, 150, -1 }, { 8, 1, 150, -1 },
	{ 9, 1, 150, -1 }, { 10, 1, 150, -1 }, { 11, 1, 150, -1 }, { 12, 1, 300, -1 },
	{ 0, 3, 0, 1 },
	{ 13, 1, 150, -1 }, { 14, 1, 150, -1 }, { 15, 1, 150, -1 }, { 16, 1, 150, -1 },
	{ 17, 1, 150, -1 }, { 18, 1, 150, -1 }, { 19, 0, 0, -1 }, { 20, 3, 300, -1 },
	{ 0, 0, 0, 2 },
	{ 21, 1, 150, -1 }, { 22, 1, 150, -1 }, { 23, 5, 300, -1 },
	{ 0, 0, 0, 3 },
	{ 24, 1, 150, -1 }, { 25, 1, 150, -1 }, { 26, 1, 40, -1 }, { 27, 1, 150, -1 },
	{ 28, 1, 150, -1 }, { 29, 3, 0, -1 }, { 30, 5, 0, -1 },
	{ 0, 0, 0, 4 },
	{ 0, 0, 1000, -1 }
};

void TownsEnding::loadPictures() {
	bool isLoaded = true;
	for (int i = 0; i < kPictures; ++i) {
		Graphics::Surface &picture = _pictures[i];
		const Common::String name = Common::String::format("U2END%d.TIF", i + 1);
		if (Shared::TIFFLoader::loadTIFFImage(name, &picture) &&
				picture.format.isCLUT8() && picture.pitch == PICTURE_WIDTH &&
				picture.w == PICTURE_WIDTH && picture.h == PICTURE_HEIGHT)
			continue;
		picture.free();
		isLoaded = false;
	}
	if (!isLoaded)
		showInfo("ending.visual_data_error");
}

void TownsEnding::drawRows(int picture, int firstRow, int rows, int y) {
	if (picture < 0 || rows <= 0 || !_pictures[picture].getPixels())
		return;
	screen().putPixelBlock((const byte *)_pictures[picture].getBasePtr(0, firstRow),
		PICTURE_WIDTH * rows, PICTURE_X, PICTURE_Y + y, PICTURE_WIDTH, rows, 8);
}

void TownsEnding::movePicture() {
	_pictureRows += ROWS_PER_FRAME;
	drawRows(_picture, PICTURE_HEIGHT - _pictureRows, _pictureRows, 0);
	drawRows(_picture - 1, 0, PICTURE_HEIGHT - _pictureRows, _pictureRows);
	if (_pictureRows >= PICTURE_HEIGHT)
		_state = kStateStory;
	_nextTime = g_system->getMillis() + PICTURE_MILLIS;
}

void TownsEnding::showNextStep() {
	if (_step == ARRAYSIZE(STORY)) {
		showInfo("ending.press_any_key_to_return");
		_state = kStateFinished;
		return;
	}

	const StoryStep &step = STORY[_step++];
	_storyBox->applyFont();
	if (step._text != 0)
		print(*_storyBox, Common::String::format("ending.story%d", step._text).c_str());
	for (int i = 0; i < step._emptyLines; ++i)
		_storyBox->advanceLine();
	_nextTime = g_system->getMillis() + step._delay * DELAY_MILLIS;

	if (step._picture >= 0) {
		_picture = step._picture;
		_pictureRows = 0;
		_state = kStatePicture;
	}
}

void TownsEnding::start() {
	openScreen();
	screen().drawMainScreenFrame(0, 24, 640, 400, BACK_COLOR);
	screen().drawColoredRectangle(9, 46, 366, 403, BACK_COLOR);
	_storyBox = createBox(312, 22, 320, 404, 39, 24, 15, 11, 0);
	loadPictures();
	sound().playCdTrack(kCdTrackEnding);

	_step = 0;
	_picture = -1;
	_state = kStateStory;
	_nextTime = g_system->getMillis();
	present();
}

void TownsEnding::freeResources() {
	delete _storyBox;
	_storyBox = nullptr;
	for (Graphics::Surface &picture : _pictures)
		picture.free();

	if (_state != kStateNone)
		sound().stopTune();
	_state = kStateNone;
	TownsView::freeResources();
}

TownsEnding::TownsEnding() : Shared::TownsView("TownsEnding") {
}

TownsEnding::~TownsEnding() {
	TownsEnding::freeResources();
}

bool TownsEnding::msgKeypress(const Graphics::Views::KeypressMessage &msg) {
	if (msg.ascii == 0)
		return true;
	if (_state == kStateStory)
		_nextTime = g_system->getMillis();
	else if (_state == kStateFinished)
		replaceView("TownsTitle");
	return true;
}

bool TownsEnding::tick() {
	if ((_state == kStateStory || _state == kStatePicture) &&
			g_system->getMillis() >= _nextTime) {
		if (_state == kStateStory)
			showNextStep();
		else
			movePicture();
		present();
	}
	return TownsView::tick();
}

} // namespace Views
} // namespace Ultima2
} // namespace Ultima
