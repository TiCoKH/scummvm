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

#include "wizardry/views/saga_title.h"
#include "common/config-manager.h"
#include "common/system.h"
#include "engines/metaengine.h"
#include "engines/util.h"
#include "graphics/screen.h"
#include "wizardry/resources/mtm_file.h"
#include "wizardry/views/views.h"
#include "wizardry/wizardry.h"

namespace Wizardry {

namespace {

enum {
	kScreenWidth = 640,
	kScreenHeight = 480,
	kFull = 0x80,       // brightness at which a picture is drawn as it is

	kPictureTop = 0,    // the picture, in two halves
	kPictureBottom = 1,
	kLogo = 2,
	kStartBright = 3,
	kNewGameBright = 4,
	kLoadBright = 5,
	kStartDim = 6,
	kNewGameDim = 7,
	kLoadDim = 8,
	kPictureCount = 9,
	kMonsterMuseum = 9, // labels from SEL.MTM
	kItemMuseum = 10,

	kPictureX = 0x2b,
	kPictureTopY = 0x29,
	kPictureBottomY = 0x129,
	kLogoStartX = 0xc0,
	kLogoX = 0x160,
	kLogoY = 0xa0,
	kStartX = 0x180,
	kStartY = 0x130,
	kMenuX = 0x1a0,
	kNewGameY = 0x130,
	kLoadY = 0x150,
	kMonsterMuseumY = 0x170,
	kItemMuseumY = 0x19c,
	kLabelDim = 0x50,

	kHoldFrames = 0x78,
	kSlideFrames = kLogoX - kLogoStartX
};

const char *const kLabelFile = "WIZ/SEL.MTM";
const uint kLabelEntries[] = { 10, 12 };

} // End of anonymous namespace

uint SagaTitle::frames() const {
	return (g_system->getMillis() - _stateStart) * 60 / 1000;
}

void SagaTitle::setState(State state) {
	_state = state;
	_stateStart = g_system->getMillis();
	redraw();
}

bool SagaTitle::msgFocus(const FocusMessage &msg) {
	_pictures.clear();
	_choice = kNewGame;
	_failed = true;

	MtmFile pack;
	if (pack.open(g_engine->getGfxSet().title) && pack.size() >= kPictureCount) {
		_pictures.resize(kPictureCount);
		Common::Array<byte> data;
		_failed = false;
		for (uint i = 0; i < kPictureCount && !_failed; ++i)
			_failed = !pack.entry(i, data) || !_pictures[i].load(data);
	}

	// The museums' labels; without them the menu has no museums
	_hasMuseums = false;
	if (!_failed && g_engine->getReader()->hasMuseum() && pack.open(kLabelFile)) {
		Common::Array<byte> data;
		_pictures.resize(kPictureCount + ARRAYSIZE(kLabelEntries));
		_hasMuseums = true;
		for (uint i = 0; i < ARRAYSIZE(kLabelEntries) && _hasMuseums; ++i)
			_hasMuseums = pack.entry(kLabelEntries[i], data) && _pictures[kPictureCount + i].load(data);
		if (!_hasMuseums)
			_pictures.resize(kPictureCount);
	}

	if (!_failed) {
		const Graphics::PixelFormat format(2, 5, 6, 5, 0, 11, 5, 0, 0);
		initGraphics(kScreenWidth, kScreenHeight, &format);
		_failed = g_system->getScreenFormat() != format;
		if (!_failed)
			g_events->getScreen()->create(kScreenWidth, kScreenHeight, format);
	}
	if (_failed)
		warning("Could not show the title %s", g_engine->getGfxSet().title);

	_canLoad = !g_engine->getMetaEngine()->listSaves(ConfMan.getActiveDomainName().c_str()).empty();

	// Back from a museum, the menu is shown again at once
	if (_resume) {
		_resume = false;
		_choice = _museumChoice;
		setState(kMenu);
	} else {
		setState(kFadeInLogo);
	}
	return UIElement::msgFocus(msg);
}

bool SagaTitle::msgUnfocus(const UnfocusMessage &msg) {
	// Also when a save is loaded over the title
	_pictures.clear();
	g_engine->initTileScreen();
	return UIElement::msgUnfocus(msg);
}

bool SagaTitle::available(Choice choice) const {
	switch (choice) {
	case kLoad:
		return _canLoad;
	case kMonsterMuseumChoice:
	case kItemMuseumChoice:
		return _hasMuseums;
	default:
		return true;
	}
}

void SagaTitle::move(int delta) {
	int choice = _choice;
	do {
		choice = (choice + delta + kChoiceCount) % kChoiceCount;
	} while (!available((Choice)choice));
	_choice = (Choice)choice;
	redraw();
}

bool SagaTitle::msgKeypress(const KeypressMessage &msg) {
	if (_state == kMenu && (msg.keycode == Common::KEYCODE_UP || msg.keycode == Common::KEYCODE_DOWN ||
			msg.keycode == Common::KEYCODE_KP8 || msg.keycode == Common::KEYCODE_KP2)) {
		move(msg.keycode == Common::KEYCODE_UP || msg.keycode == Common::KEYCODE_KP8 ? -1 : 1);
		return true;
	}

	choose();
	return true;
}

bool SagaTitle::msgMouseDown(const MouseDownMessage &msg) {
	if (_state == kMenu) {
		static const int TOPS[kChoiceCount] = { kNewGameY, kLoadY, kMonsterMuseumY, kItemMuseumY };
		Choice clicked = kNewGame;
		for (int i = 0; i < kChoiceCount; ++i) {
			if (msg._pos.y >= TOPS[i] && available((Choice)i))
				clicked = (Choice)i;
		}
		_choice = clicked;
	}
	choose();
	return true;
}

void SagaTitle::choose() {
	switch (_state) {
	case kFadeInLogo:
	case kHoldLogo:
	case kSlideLogo:
	case kFadeInPicture:
		setState(kPressStart);
		break;
	case kPressStart:
		if (frames() >= 3)
			setState(kMenu);
		break;
	case kMenu:
		setState(kFadeOut);
		break;
	default:
		break;
	}
}

bool SagaTitle::tick() {
	if (_failed) {
		leave();
		return true;
	}

	const uint n = frames();
	switch (_state) {
	case kFadeInLogo:
		if (n >= kFull)
			setState(kHoldLogo);
		break;
	case kHoldLogo:
		if (n >= kHoldFrames)
			setState(kSlideLogo);
		break;
	case kSlideLogo:
		if (n >= kSlideFrames)
			setState(kFadeInPicture);
		break;
	case kFadeInPicture:
		if (n >= kFull)
			setState(kPressStart);
		break;
	case kFadeOut:
		if (n >= kFull) {
			leave();
			return true;
		}
		break;
	default:
		break;
	}

	// Everything but the menu moves or blinks
	if (_state != kMenu)
		redraw();
	return true;
}

void SagaTitle::drawPicture(uint index, int x, int y, uint brightness) {
	Graphics::Screen &screen = *g_events->getScreen();
	const PsxPicture &picture = _pictures[index];
	const Graphics::PixelFormat &format = screen.format;

	for (uint py = 0; py < picture.height(); ++py) {
		if (y + (int)py < 0 || y + (int)py >= screen.h)
			continue;
		uint16 *dst = (uint16 *)screen.getBasePtr(0, y + py);
		for (uint px = 0; px < picture.width(); ++px) {
			const uint16 colour = picture.pixel(px, py);
			if (!colour || x + (int)px < 0 || x + (int)px >= screen.w)
				continue;
			// The machine's colours are 5 bits, scaled by the brightness
			byte rgb[3];
			for (int i = 0; i < 3; ++i) {
				const uint c = (colour >> (5 * i)) & 31;
				rgb[i] = MIN<uint>(255, ((c << 3) | (c >> 2)) * brightness / kFull);
			}
			dst[x + px] = format.RGBToColor(rgb[0], rgb[1], rgb[2]);
		}
	}
}

void SagaTitle::draw() {
	if (_failed)
		return;

	Graphics::Screen &screen = *g_events->getScreen();
	screen.clear();

	const uint n = frames();
	uint picture = kFull, logo = kFull;
	int logoX = kLogoX;
	switch (_state) {
	case kFadeInLogo:
		picture = 0;
		logo = MIN<uint>(n + 1, kFull);
		logoX = kLogoStartX;
		break;
	case kHoldLogo:
		picture = 0;
		logoX = kLogoStartX;
		break;
	case kSlideLogo:
		picture = 0;
		logoX = kLogoStartX + MIN<uint>(n, kSlideFrames);
		break;
	case kFadeInPicture:
		picture = MIN<uint>(n, kFull);
		break;
	case kFadeOut:
		picture = logo = kFull - MIN<uint>(n, kFull);
		break;
	default:
		break;
	}

	if (picture) {
		drawPicture(kPictureTop, kPictureX, kPictureTopY, picture);
		drawPicture(kPictureBottom, kPictureX, kPictureBottomY, picture);
	}
	if (logo)
		drawPicture(kLogo, logoX, kLogoY, logo);

	if (_state == kPressStart && (n & 15) < 8) {
		drawPicture((n & 16) ? kStartBright : kStartDim, kStartX, kStartY, kFull);
	} else if (_state == kMenu || _state == kFadeOut) {
		drawPicture(_choice == kNewGame ? kNewGameBright : kNewGameDim, kMenuX, kNewGameY, logo);
		drawPicture(_choice == kLoad ? kLoadBright : kLoadDim, kMenuX, kLoadY, logo);
		if (_hasMuseums) {
			drawPicture(kMonsterMuseum, kMenuX, kMonsterMuseumY,
				(_choice == kMonsterMuseumChoice ? kFull : kLabelDim) * logo / kFull);
			drawPicture(kItemMuseum, kMenuX, kItemMuseumY,
				(_choice == kItemMuseumChoice ? kFull : kLabelDim) * logo / kFull);
		}
	}

	screen.markAllDirty();
}

void SagaTitle::leave() {
	if (!_failed && (_choice == kMonsterMuseumChoice || _choice == kItemMuseumChoice)) {
		// The museum opens over the title, with the counts of the newest save
		_resume = true;
		_museumChoice = _choice;
		SagaMuseum::open(_choice == kItemMuseumChoice, true);
		return;
	}

	if (g_engine->hasTown())
		replaceView(&views()._townCastle);
	else
		replaceView(&views()._gallery);
	if (_choice == kLoad && !_failed)
		g_engine->loadGameDialog();
}

} // End of namespace Wizardry
