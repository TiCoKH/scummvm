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

#include "ultima/ultima1/views/fmt/towns_intro.h"
#include "common/array.h"
#include "common/events.h"
#include "common/system.h"
#include "common/textconsole.h"
#include "ultima/ultima1/towns_sound.h"
#include "ultima/ultima1/ultima1.h"
#include "ultima/ultima1/gfx/fmt/fmt_string_util.h"
#include "ultima/ultima1/gfx/fmt/tiff_loader.h"
#include "ultima/ultima1/gfx/fmt/towns_screen.h"
#include "ultima/ultima1/gfx/fmt/towns_sjis_rasterizer.h"

namespace Ultima {
namespace Ultima1 {
namespace Views {

namespace {

const uint32 kMillisPerDelayUnit = 100;
const int kTextColumns = 71;

// UT1DEMO box 0: GFX_initTextBox(0, 29, 362, 592, 52, 71, 2, 15, 15, 10)
Gfx::TextBoxConfig box0Config() {
	Gfx::TextBoxConfig c;
	c.x = 29;
	c.y = 362;
	c.width = 592;
	c.height = 52;
	c.requestedColumns = kTextColumns;
	c.requestedRows = 2;
	c.fontColor = 15;
	c.borderColor = 15;
	c.backgroundColor = 10;
	c.textBackgroundMode = -1;
	return c;
}

// The original breaks lines after any character, which only suits Japanese
Common::String wrapWords(const Common::String &text, int &column) {
	Common::String result;
	for (uint i = 0; i < text.size(); ++i) {
		uint wordEnd = i + 1;
		while (wordEnd < text.size() && text[wordEnd] != ' ')
			++wordEnd;

		if (text[i] == ' ' && column + (int)(wordEnd - i) > kTextColumns) {
			result += '\n';
			column = 0;
		} else {
			result += text[i];
			++column;
		}
	}
	return result;
}

// Texts that the script prints right after the one before, in the same line
bool isContinuation(uint index) {
	return index == 5 || index == 9 || index == 12 || index == 20;
}

} // End of anonymous namespace

TownsIntro::TownsIntro() : Shared::View("TownsIntro") {
}

TownsIntro::~TownsIntro() {
	freeResources();
}

bool TownsIntro::loadResources() {
	Gfx::TownsScreen &screen = *g_engine->_townsScreen;
	_fmtRes = new FMTownsResources();

	_rasterizer = new Gfx::TownsSjisRasterizer();
	_rasterizer->loadFonts();

	screen.setupDemoLayout(Gfx::FMTOWNS_DEFAULT_PALETTE);
	_box0 = new Gfx::TextBox(screen, *_rasterizer);
	if (!_box0->initialize(box0Config())) {
		warning("TownsIntro: Failed to initialize text box 0");
		return false;
	}

	_graphics = new IntroTownsGraphics(screen, Gfx::FMTOWNS_DEFAULT_PALETTE);
	_introPort = new IntroTownsPort(*_graphics, *_box0, *this);

	if (!Gfx::TIFFLoader::loadTIFFImage("HEADTTL.TIF", &_header) ||
			_header.w != 640 || _header.h != 24 || !_header.format.isCLUT8()) {
		warning("Could not load FM Towns intro header");
		return false;
	}

	// In the order of the story, which isn't the one of the names
	const char *const names[] = {
		"UT1_1.TIF", "UT1_3.TIF", "UT1_2.TIF", "UT1_4.TIF"
	};
	for (uint i = 0; i < ARRAYSIZE(names); ++i) {
		if (!Gfx::TIFFLoader::loadTIFFImage(names[i], &_slides[i]) ||
				_slides[i].format.bytesPerPixel != 2) {
			warning("Could not load FM Towns intro slide '%s'", names[i]);
			return false;
		}
		IntroSlideRaster raster;
		raster.pixels = static_cast<const byte *>(_slides[i].getPixels());
		raster.dataBytes = _slides[i].pitch * _slides[i].h;
		raster.width = _slides[i].w;
		raster.height = _slides[i].h;
		raster.bitsPerPixel = 16;
		_graphics->setSlideRaster(i, raster);
	}

	return true;
}

void TownsIntro::freeResources() {
	delete _intro;
	delete _fmtRes;
	delete _introPort;
	delete _graphics;
	delete _box0;
	delete _rasterizer;
	_intro = nullptr;
	_fmtRes = nullptr;
	_introPort = nullptr;
	_graphics = nullptr;
	_box0 = nullptr;
	_rasterizer = nullptr;

	_header.free();
	for (Graphics::Surface &slide : _slides)
		slide.free();
}

void TownsIntro::setIntroStrings() {
	const bool isJapanese = FMTownsResources::isJapanese();
	_introPort->setKeepLastLine(!isJapanese);

	int column = 0;
	for (uint i = 0; i < IntroAssets::kTextCount; ++i) {
		const Common::String &ja = _fmtRes->INTRO_SLIDE_JA[i];
		if (isJapanese && !ja.empty()) {
			_introText[i] = fmtUtf8ToSjis(ja.c_str());
			continue;
		}

		if (!isContinuation(i))
			column = 0;
		_introText[i] = wrapWords(
			fmtUtf8ToSjis(_fmtRes->INTRO_SLIDE_EN[i].c_str()), column);
	}

	// The script skips the first byte of these three strings
	for (uint i = 17; i <= 19; ++i)
		_introText[i] = " " + _introText[i];

	for (uint i = 0; i < IntroAssets::kTextCount; ++i)
		_introAssets.text[i] = _introText[i].c_str();
}

void TownsIntro::startIntro() {
	Gfx::TownsScreen &screen = *g_engine->_townsScreen;

	setIntroStrings();
	delete _intro;
	_intro = new IntroView(*_introPort, _introAssets, kMillisPerDelayUnit);
	_headerTitle = fmtUtf8ToSjis(FMTownsResources::str(
		_fmtRes->INTRO_HEADER_EN, _fmtRes->INTRO_HEADER_JA));

	screen.setWritePage(0);
	screen.drawMainScreenFrame(0, 24, 640, 400, 0);
	screen.drawHeader(_header, _headerTitle, *_rasterizer);
	g_engine->_townsSound->playCdTrack(kCdTrackTitle);
	_intro->start(g_system->getMillis());
	finishIntro();
}

void TownsIntro::finishIntro() {
	const IntroView::State state = _intro->state();
	if (state == IntroView::kFailed)
		error("FM Towns intro could not draw an image or text");
	if (state == IntroView::kCompleted || state == IntroView::kInterrupted) {
		g_engine->_townsSound->stopTune();
		replaceView("TownsTitle");
	}
}

void TownsIntro::clearPendingKeyPresses() {
	Common::Array<Common::Event> pending;
	Common::Event event;
	Common::EventManager *eventManager = g_system->getEventManager();
	while (eventManager->pollEvent(event)) {
		if (event.type != Common::EVENT_KEYDOWN &&
				event.type != Common::EVENT_KEYUP)
			pending.push_back(event);
	}
	for (uint i = 0; i < pending.size(); ++i)
		eventManager->pushEvent(pending[i]);
}

bool TownsIntro::msgFocus(const FocusMessage &msg) {
	if (!loadResources())
		error("Could not load the FM Towns intro resources");

	// The screen may not exist yet, so the intro starts on the next frame
	_startPending = true;
	return View::msgFocus(msg);
}

bool TownsIntro::msgUnfocus(const UnfocusMessage &msg) {
	freeResources();
	return View::msgUnfocus(msg);
}

bool TownsIntro::msgKeypress(const KeypressMessage &msg) {
	if (_intro && _intro->state() == IntroView::kRunning) {
		Common::Event event;
		event.type = Common::EVENT_KEYDOWN;
		event.kbd = msg;
		if (_intro->handleEvent(event))
			finishIntro();
	}
	return true;
}

bool TownsIntro::tick() {
	if (_startPending) {
		_startPending = false;
		startIntro();
	} else if (_intro && _intro->state() == IntroView::kRunning) {
		_intro->update(g_system->getMillis());
		finishIntro();
	}

	return Shared::View::tick();
}

void TownsIntro::draw() {
	if (_intro)
		g_engine->_townsScreen->update(*g_engine->getScreen());
}

} // namespace Views
} // namespace Ultima1
} // namespace Ultima
