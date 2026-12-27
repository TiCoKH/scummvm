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

#include "ultima/shared/fmt/towns_map_view.h"

#include "common/algorithm.h"
#include "common/util.h"
#include "graphics/surface.h"
#include "ultima/shared/fmt/tiff_loader.h"
#include "ultima/shared/fmt/towns_screen.h"

namespace Ultima {
namespace Shared {

// The original runs as fast as it can draw, so this is an estimate
static const uint32 FRAME_MILLIS = 100;
static const uint PLAYER_FRAMES = 3;

// Position of the map on page 1
static const int VIEW_X = 64;
static const int VIEW_Y = 96;

// The part of page 0 that shows the map
static const int FIELD[] = { 11, 48, 360, 397 };

static const int PROMPT_COLUMN = 2;

static const int HIT_FLASH_FRAMES = 4;
static const int VICTORY_FLASH_FRAMES = 3 * HIT_FLASH_FRAMES;
static const int GATE_FLASH_FRAMES = 7;
static const int FADE_FLASH_FRAMES = 8;

struct FlashColor {
	byte _index;
	byte _rgb[3];
};

static const FlashColor HIT_COLORS[] = {
	{ 1, { 200, 150, 0 } }, { 2, { 0, 255, 0 } }, { 4, { 0, 200, 5 } },
	{ 5, { 0, 100, 0 } }, { 6, { 0, 255, 150 } }, { 7, { 255, 255, 255 } }
};

void TownsMapView::freeResources() {
	delete _messageBox;
	delete _deathBox;
	_messageBox = nullptr;
	_deathBox = nullptr;
	_effects.clear();
	_flash = kFlashNone;
	TownsView::freeResources();
}

void TownsMapView::openMapView() {
	_viewPixels.resize(kViewSize * kViewSize);
	_frame = 0;
}

bool TownsMapView::isNextFrame(uint32 now) {
	if (now < _nextFrameTime)
		return false;

	_nextFrameTime = now + FRAME_MILLIS;
	return true;
}

void TownsMapView::animateTiles(TownsMapTiles &tiles, int playerSprite) {
	tiles.animate();
	if (++_frame % PLAYER_FRAMES == 0)
		tiles.swapSprite(playerSprite);
}

byte *TownsMapView::getViewCell(int column, int row) {
	return &_viewPixels[(row * kViewSize + column) * TownsMapTiles::kTileSize];
}

void TownsMapView::showView() {
	screen().setWritePage(1);
	screen().putPixelBlock(&_viewPixels[0], _viewPixels.size(), VIEW_X, VIEW_Y,
		kViewSize, kViewSize, 8);
	screen().setWritePage(0);
}

void TownsMapView::clearField() {
	TownsScreen &scr = screen();
	scr.drawColoredRectangle(FIELD[0], FIELD[1], FIELD[2], FIELD[3], 0);
	scr.setWritePage(1);
	scr.drawColoredRectangle(VIEW_X, VIEW_Y, VIEW_X + kViewSize - 1, VIEW_Y + kViewSize - 1, 0);
	scr.setWritePage(0);
}

void TownsMapView::clearMapPage() {
	TownsScreen &scr = screen();
	scr.setWritePage(1);
	scr.drawColoredRectangle(0, 0, scr.getLayerWidth(1) - 1, scr.getLayerHeight(1) - 1, 0);
	scr.setWritePage(0);
}

void TownsMapView::addEffect(int x, int y, int sprite) {
	const Effect effect = { x, y, sprite };
	_effects.push_back(effect);
}

void TownsMapView::removeEffect() {
	if (!_effects.empty())
		_effects.remove_at(0);
}

void TownsMapView::startFlash(Flash flash) {
	_flash = flash;
	_flashFrame = 0;
	showFlashFrame();
}

void TownsMapView::showFlashFrame() {
	byte palette[sizeof(FMTOWNS_DEFAULT_PALETTE)];
	Common::copy(FMTOWNS_DEFAULT_PALETTE,
		FMTOWNS_DEFAULT_PALETTE + ARRAYSIZE(palette), palette);

	const int frame = _flashFrame++;
	int frames = _flash == kFlashVictory ? VICTORY_FLASH_FRAMES : HIT_FLASH_FRAMES;
	if (_flash == kFlashFade) {
		// The map is gone when the colors come back
		frames = FADE_FLASH_FRAMES;
		if (frame < frames - 1) {
			for (byte &value : palette)
				value = (byte)(value * (frames - 2 - frame) / (frames - 1));
		}
	} else if (_flash == kFlashGate) {
		// The colors become white one after the other
		frames = GATE_FLASH_FRAMES;
		if (frame < frames - 1)
			Common::fill(palette + 3, palette + 3 * (frame + 2), 255);
	} else if (frame % 2 == 0) {
		for (const FlashColor &color : HIT_COLORS)
			Common::copy(color._rgb, color._rgb + 3, palette + color._index * 3);
	}

	screen().setPaletteForPage(1, palette, 0, 16);
	if (_flashFrame >= frames)
		_flash = kFlashNone;
}

void TownsMapView::printText(const char *key) {
	_messageBox->applyFont();
	if (key)
		print(*_messageBox, key);
}

void TownsMapView::message(const char *key) {
	printText(key);
	_messageBox->advanceLine();
}

void TownsMapView::prompt() {
	_messageBox->setCursor(PROMPT_COLUMN, _messageBox->state().cursorRow);
}

void TownsMapView::showDeathPicture() {
	const int PICTURE_POS = 64;

	sound().stopTune();
	_effects.clear();
	startFlash(kFlashHit);
	clearMapPage();

	Graphics::Surface image;
	if (TIFFLoader::loadTIFFImage("GAI.TIF", &image) && image.format.isCLUT8()) {
		screen().setWritePage(1);
		screen().putPixelBlock((const byte *)image.getPixels(), image.pitch * image.h,
			PICTURE_POS, PICTURE_POS, image.w, image.h, 8);
		screen().setWritePage(0);
	}
	image.free();
}

void TownsMapView::printStatusTitle(TextBox &box) {
	// Between the squares of the title
	static const char SQUARES[] = "\x81\xa1\x81\xa1\x81\xa1";

	box.setCursor(4, 0);
	box.setFontColor(13);
	box.applyFont();
	box.printSjis(SQUARES);
	box.setFontColor(11);
	box.applyFont();
	print(box, "ztats.status");
	box.setFontColor(13);
	box.applyFont();
	box.printSjis(SQUARES);
	box.setFontColor(15);
}

TownsMapView::TownsMapView(const Common::String &name) : TownsView(name) {
}

TownsMapView::~TownsMapView() {
	TownsMapView::freeResources();
}

} // namespace Shared
} // namespace Ultima
