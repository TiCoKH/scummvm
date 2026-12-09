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
#include "common/config-manager.h"
#include "common/events.h"
#include "common/system.h"
#include "common/textconsole.h"
#include "common/translation.h"
#ifdef USE_SJIS
#include "graphics/sjis.h"
#endif
#include "gui/message.h"
#include "ultima/ultima1/ultima1.h"
#include "ultima/ultima1/gfx/font.h"
#include "ultima/ultima1/gfx/fmt/fmt_string_util.h"
#include "ultima/ultima1/gfx/fmt/tiff_loader.h"
#include "ultima/ultima1/gfx/fmt/towns_screen.h"

namespace Ultima {
namespace Ultima1 {
namespace Views {

namespace {

const uint32 kMillisPerDelayUnit = 100;

// UT1DEMO box 0: GFX_initTextBox(0, 29, 362, 592, 52, 71, 2, 15, 15, 10)
Gfx::TextBoxConfig box0Config() {
	Gfx::TextBoxConfig c;
	c.x = 29;
	c.y = 362;
	c.width = 592;
	c.height = 52;
	c.requestedColumns = 71;
	c.requestedRows = 2;
	c.fontColor = 15;
	c.borderColor = 15;
	c.backgroundColor = 10;
	c.textBackgroundMode = -1;
	return c;
}

const char *const MENU_TEXT[] = {
	"*** Ultima I ***", "from darkest", "dungeons, to", "deepest space!",
	"a) Generate new character", "b) Continue previous game"
};

} // End of anonymous namespace

class TownsSjisRasterizer : public Gfx::SjisTextRasterizer {
public:
	explicit TownsSjisRasterizer(Graphics::FontSJIS *font) : _font(font) {}

	void drawSjisBytes(Gfx::TownsScreen &screen, int16 x, int16 baselineY,
			const byte *sjis, uint16 byteLength) override {
		Graphics::ManagedSurface &surf = screen.getWriteSurface();
#ifdef USE_SJIS
		if (_font) {
			const byte *p = sjis;
			const byte *end = sjis + byteLength;
			int cx = x;
			while (p < end) {
				uint16 ch;
				if ((*p >= 0x81 && *p <= 0x9F) || (*p >= 0xE0 && *p <= 0xEF)) {
					if (p + 1 >= end)
						break;
					// FontSJIS expects the lead byte in the low byte
					ch = p[0] | (p[1] << 8);
					p += 2;
				} else {
					ch = *p++;
				}
				const int glyphTop = baselineY - (int)_font->getFontHeight() + 1;
				_font->drawChar(surf.getBasePtr(cx, glyphTop), ch,
						surf.pitch, surf.format.bytesPerPixel, 15, 0, -1, -1);
				cx += _font->getCharWidth(ch);
			}
			return;
		}
#endif
		// Without a Kanji font, draw the ASCII bytes with the 8x8 font
		Gfx::Font font;
		Common::String str(reinterpret_cast<const char *>(sjis), byteLength);
		font.drawString(&surf, str, x, baselineY - 7, surf.w - x, 15);
	}

private:
	Graphics::FontSJIS *_font;
};

TownsIntro::TownsIntro() : Shared::View("TownsIntro") {
}

TownsIntro::~TownsIntro() {
	freeResources();
}

bool TownsIntro::loadResources() {
	Gfx::TownsScreen &screen = *g_engine->_townsScreen;
	_fmtRes = new FMTownsResources();

#ifdef USE_SJIS
	_sjisFont = Graphics::FontSJIS::createFont(Common::kPlatformFMTowns);
	if (!_sjisFont)
		warning("FM Towns SJIS font not available (FMT_FNT.ROM or SJIS.FNT missing)");
#endif
	_rasterizer = new TownsSjisRasterizer(_sjisFont);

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

	const char *const names[] = {
		"UT1_1.TIF", "UT1_2.TIF", "UT1_3.TIF", "UT1_4.TIF"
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
#ifdef USE_SJIS
	delete _sjisFont;
#endif
	_intro = nullptr;
	_fmtRes = nullptr;
	_introPort = nullptr;
	_graphics = nullptr;
	_box0 = nullptr;
	_rasterizer = nullptr;
	_sjisFont = nullptr;

	_header.free();
	for (Graphics::Surface &slide : _slides)
		slide.free();
}

void TownsIntro::setIntroStrings() {
	const bool isJapanese =
		Common::parseLanguage(ConfMan.get("language")) == Common::JA_JPN;

	for (uint i = 0; i < IntroAssets::kTextCount; ++i) {
		const Common::String &ja = _fmtRes->INTRO_SLIDE_JA[i];
		const Common::String &text = (isJapanese && !ja.empty()) ?
			ja : _fmtRes->INTRO_SLIDE_EN[i];
		_introText[i] = fmtUtf8ToSjis(text.c_str());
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
	_menuVisible = false;
	_headerTitle = fmtUtf8ToSjis(FMTownsResources::str(
		_fmtRes->INTRO_HEADER_EN, _fmtRes->INTRO_HEADER_JA));

	screen.setWritePage(0);
	screen.drawMainScreenFrame(0, 24, 640, 400, 0);
	screen.drawHeader(_header, _headerTitle, _sjisFont);
	_intro->start(g_system->getMillis());
	finishIntro();
}

void TownsIntro::finishIntro() {
	const IntroView::State state = _intro->state();
	if (state == IntroView::kFailed)
		error("FM Towns intro could not draw an image or text");
	if (state == IntroView::kCompleted || state == IntroView::kInterrupted) {
		_menuVisible = true;
		redraw();
	}
}

void TownsIntro::drawMainMenu() {
	g_engine->_townsScreen->setWritePage(0);
	_box0->prepare();
	_box0->setCursor(0, 0);
	for (uint i = 0; i < ARRAYSIZE(MENU_TEXT); ++i) {
		_box0->printSjis(MENU_TEXT[i]);
		_box0->advanceLine();
	}
	_box0->printSjis("r) Replay intro");
	_box0->advanceLine();
	_box0->printSjis("q) Quit");
	_introPort->present();
}

void TownsIntro::showMessage(const Common::U32String &text) {
	GUI::MessageDialog dialog(text);
	dialog.runModal();
	redraw();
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
		return true;
	}

	if (!_menuVisible)
		return true;

	switch (msg.keycode) {
	case Common::KEYCODE_a:
		showMessage(_("FM Towns character generation is not implemented yet."));
		break;
	case Common::KEYCODE_b:
		showMessage(_("FM Towns save loading is not implemented yet."));
		break;
	case Common::KEYCODE_r:
		startIntro();
		break;
	case Common::KEYCODE_ESCAPE:
	case Common::KEYCODE_q:
		g_engine->quitGame();
		break;
	default:
		break;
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
	if (_menuVisible)
		drawMainMenu();
	else if (_intro)
		g_engine->_townsScreen->update(*g_engine->getScreen());
}

} // namespace Views
} // namespace Ultima1
} // namespace Ultima
