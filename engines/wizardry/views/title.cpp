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

#include "wizardry/views/title.h"
#include "wizardry/game/werdna.h"
#include "wizardry/resources/title_image.h"
#include "wizardry/ui/town_screens.h"
#include "wizardry/wizardry.h"

namespace Wizardry {

enum {
	kMsgStart = 2021,    // "S)TART GAME": its first letter is the key
	kMsgMakeDisk = 2022,

	// The creatures shown are the pictures from 4 to 29: the first three
	// are the treasure, the chest and the grave
	kFirstCreature = 4,
	kCreatureCount = 26,
	// Wizardry IV shows adventurers: pictures 1 to 24
	kFirstAdventurer = 1,
	kAdventurerCount = 24,

	// The original waits 30 times for 4 ticks of the PC's timer, which
	// runs at 18.2 a second: about 6.6 seconds
	kShowFrames = FRAME_RATE * 30 * 4 * 10 / 182,

	// Each row of the slide is one repaint, as fast as the PC could draw
	// it. One frame is a guess at that.
	kSlideFrames = 1,

	// Rows of the screen with the two choices; a row higher in IV
	kStartRow = 22,
	kMakeDiskRow = 23,

	// Wizardry V: pictures 82 and 83; the page changes after 25 waits,
	// each a timed pause of 1 (about two ticks of the PC's timer), and
	// each wait has one chance in seven of the flash
	kHeart = 82,
	kHeartFlash = 83,
	kBlockTickFrames = FRAME_RATE * 2 * 10 / 182,
	kBlockPageTicks = 25,
	kBlockFlashChance = 7,
	kMsgBlockKeys = 120     // "SM"
};

uint16 Title::titleKey(uint id) const {
	// The first letter of a choice, from the title's own lines: on the
	// PC-98 those of its ASCII text, whatever text the game shows
	const Common::String &line = (g_engine->getPlatform() == Common::kPlatformPC98) ?
		_G(titleLines)[id - TownScreens::kTitleFirst] : _G(messages).get(id);
	return line.empty() ? 0 : (byte)line[0];
}

bool Title::isOriginal() const {
	const Profile *profile = g_engine->getProfile();
	// The PC-98 releases build their title the same way
	return profile && ((profile->game <= kWizardry3 &&
		(profile->platform == Common::kPlatformDOS || profile->platform == Common::kPlatformPC98)) ||
		isWerdnaTitle());
}

bool Title::isWerdnaTitle() const {
	// KANJIREA 14; the PC-98's 38 is the same
	const Profile *profile = g_engine->getProfile();
	return profile && profile->game == kWizardry4 &&
		(profile->platform == Common::kPlatformDOS || profile->platform == Common::kPlatformPC98);
}

bool Title::msgFocus(const FocusMessage &msg) {
	_logo = TileImage();
	loadTitleImage(*g_engine->getProfile(), g_engine->getGfxSet(), _logo);
	_key = 0;

	if (g_engine->getGameType() == kWizardry5) {
		startBlockTitle();
	} else if (isOriginal()) {
		newPictures();
	} else {
		_state = kStatic;
		cancelDelay();
	}

	return TileView::msgFocus(msg);
}

void Title::newPictures() {
	// One to four creatures, each picked at random; the same one may come twice
	const int count = g_engine->getRandomNumber(3) + 1;

	_pictures.clear();
	for (int i = 0; i < count; ++i) {
		TileImage image;
		// The two-colour set of Wizardry II and III has no pictures: then
		// there is nothing to show, but the cycle runs all the same
		if (isWerdnaTitle())
			_G(pictures).load(kFirstAdventurer + g_engine->getRandomNumber(kAdventurerCount - 1), image);
		else
			_G(pictures).load(kFirstCreature + g_engine->getRandomNumber(kCreatureCount - 1), image);
		_pictures.push_back(image);
	}

	_slide = 0;
	_state = kShowing;
	delayFrames(kShowFrames);
	redraw();
}

void Title::startSlide() {
	_state = kSliding;
	_slide = 1;
	delayFrames(kSlideFrames);
	redraw();
}

void Title::timeout() {
	switch (_state) {
	case kShowing:
		startSlide();
		break;

	case kBlock:
		blockTick();
		break;

	case kSliding:
		if (_slide < TownScreens::kTitlePictureRows) {
			++_slide;
			delayFrames(kSlideFrames);
			redraw();
		} else {
			const uint16 key = _key;
			_key = 0;
			keyAfterSlide(key);
		}
		break;

	default:
		TileView::timeout();
		break;
	}
}

void Title::keyAfterSlide(uint16 key) {
	if (key && key == titleKey(kMsgStart)) {
		leave();
		return;
	}

	// M)AKE SCENARIO DISK made a copy of the scenario disk to play on.
	// There is nothing to make here, so the key opens the gallery of the
	// game's pictures, character set and messages instead: a feature for
	// debugging, not mentioned on screen. Escape there comes back here.
	// Wizardry IV: G, as before the title was read, does the same
	if (key && (key == titleKey(kMsgMakeDisk) || (isWerdnaTitle() && key == 'G'))) {
		addView("Gallery");
		return;
	}

	newPictures();
}

void Title::startBlockTitle() {
	_pictures.clear();
	_pictures.resize(2);
	_G(pictures).load(kHeart, _pictures[0]);
	_G(pictures).load(kHeartFlash, _pictures[1]);
	_page = TownScreens::kBlockTitleCredits;
	_ticks = 0;
	_flash = false;
	_state = kBlock;
	delayFrames(MAX<int>(1, kBlockTickFrames));
	redraw();
}

void Title::blockTick() {
	if (_flash) {
		_flash = false;
		redraw();
	}

	if (++_ticks >= kBlockPageTicks) {
		_ticks = 0;
		_page = (TownScreens::BlockTitlePage)((_page + 1) % TownScreens::kBlockTitlePages);
		redraw();
	} else if (g_engine->getRandomNumber(kBlockFlashChance - 1) == 2) {
		_flash = true;
		redraw();
	}
	delayFrames(MAX<int>(1, kBlockTickFrames));
}

void Title::blockKey(uint16 key) {
	const Common::String &keys = _G(messages).get(kMsgBlockKeys);
	const uint16 start = keys.size() > 0 ? (byte)keys[0] : 'S';
	const uint16 makeDisk = keys.size() > 1 ? (byte)keys[1] : 'M';
	if (key == start)
		leave();
	else if (key == makeDisk || key == 'G')
		addView("Gallery");
}

void Title::drawTiles(TextWindow &window) {
	if (_state == kBlock) {
		TownScreens screens(_G(tiles), _G(messages), _G(party), _G(items));
		screens.drawBlockTitle(_page, _pictures[_flash ? 1 : 0]);
		return;
	}

	if (!isOriginal()) {
		_G(tiles).clear();

		// The Japanese titles are 40 columns wide. Their row is assumed;
		// it has not been read from those drivers.
		if (!_logo.empty())
			window.showImage(_logo, (window.width() - _logo.cols) / 2, 2);
		return;
	}

	TownScreens screens(_G(tiles), _G(messages), _G(party), _G(items));
	screens.setTitleText(_G(titleLines), _G(kanaText));
	if (isWerdnaTitle()) {
		screens.setLinesOf24(Werdna::linesOf24());
		screens.drawWerdnaTitle(_pictures, _state == kSliding ? _slide : 0);
		return;
	}
	screens.setJapanese(hasJapaneseRules(g_engine->getProfile()));
	screens.drawTitle(_logo.empty() ? nullptr : &_logo, _pictures, _state == kSliding ? _slide : 0);
}

void Title::leave() {
	cancelDelay();
	if (g_engine->hasTown()) {
		replaceView("Town.Castle");
	} else if (g_engine->hasWerdna()) {
		replaceView("Werdna.Start");
	} else {
		replaceView("Gallery");
	}
}

bool Title::msgKeypress(const KeypressMessage &msg) {
	if (_state == kStatic) {
		// Wizardry IV and V: G opens the gallery, a feature for debugging
		if ((g_engine->hasWerdna() || g_engine->getGameType() == kWizardry5) &&
				(msg.ascii == 'g' || msg.ascii == 'G')) {
			addView("Gallery");
			return true;
		}
		leave();
		return true;
	}

	uint16 key = msg.ascii;
	if (key >= 'a' && key <= 'z')
		key -= 0x20;
	if (!key)
		return true;

	if (_state == kBlock) {
		blockKey(key);
		return true;
	}

	// The original reads the key once the creatures are gone: a key cuts
	// the wait short, and one pressed during the slide waits for its end
	if (!_key)
		_key = key;
	if (_state == kShowing) {
		cancelDelay();
		startSlide();
	}

	return true;
}

bool Title::msgMouseDown(const MouseDownMessage &msg) {
	if (_state == kStatic || _state == kBlock) {
		leave();
		return true;
	}

	// A click on one of the two choices is its key
	const int row = msg._pos.y / _G(renderer).tileHeight() + (isWerdnaTitle() ? 1 : 0);
	if (row == kStartRow || row == kMakeDiskRow) {
		KeypressMessage key;
		key.ascii = titleKey(row == kStartRow ? kMsgStart : kMsgMakeDisk);
		msgKeypress(key);
	}

	return true;
}

} // End of namespace Wizardry
