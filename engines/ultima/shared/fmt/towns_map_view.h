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

#ifndef ULTIMA_SHARED_FMT_TOWNS_MAP_VIEW_H
#define ULTIMA_SHARED_FMT_TOWNS_MAP_VIEW_H

#include "common/array.h"
#include "ultima/shared/fmt/towns_map_tiles.h"
#include "ultima/shared/fmt/towns_view.h"

namespace Ultima {
namespace Shared {

/**
 * Base class for the views with the map on the left and the messages on the
 * right, where the player gives commands
 */
class TownsMapView : public TownsView {
protected:
	static const int kViewTiles = 11;
	static const int kViewCenter = kViewTiles / 2;
	static const int kViewSize = kViewTiles * TownsMapTiles::kTileSize;

	/** Frame of a shot or an explosion. The game decides what the position means. */
	struct Effect {
		int _x;
		int _y;
		int _sprite;
	};

	/** How the colors of the map change for a moment */
	enum Flash {
		kFlashNone,
		kFlashHit,			// Also for spells
		kFlashVictory,		// The one of a hit, three times
		kFlashGate,
		kFlashFade			// To black
	};

	TextBox *_messageBox = nullptr;
	TextBox *_deathBox = nullptr;
	Common::Array<byte> _viewPixels;
	Common::Array<Effect> _effects;	// Still to be shown on the map
	Flash _flash = kFlashNone;

	void freeResources() override;

	/** Get the pixels of the map ready */
	void openMapView();
	/** Returns true if it's time for the next frame */
	bool isNextFrame(uint32 now);
	/** Animate the map tiles and the player */
	void animateTiles(TownsMapTiles &tiles, int playerSprite);
	/** Where to draw a tile or sprite */
	byte *getViewCell(int column, int row);
	/** Copy the pixels of the map to page 1 */
	void showView();
	/** Clear the part of the screen that has the map, on both pages */
	void clearField();
	/** Clear all of page 1 */
	void clearMapPage();

	void addEffect(int x, int y, int sprite);
	/** Remove the effect that was shown */
	void removeEffect();
	void startFlash(Flash flash);
	void showFlashFrame();

	/** Print without starting a new line. The key can be nullptr. */
	void printText(const char *key);
	/** Print a text and go to the next line */
	void message(const char *key);
	/** Put the cursor where the next command is shown */
	void prompt();

	/** Show the picture for the death of the player instead of the map */
	void showDeathPicture();
	void printStatusTitle(TextBox &box);

public:
	TownsMapView(const Common::String &name);
	~TownsMapView() override;

private:
	uint32 _nextFrameTime = 0;
	uint _frame = 0;
	int _flashFrame = 0;
};

} // namespace Shared
} // namespace Ultima

#endif
