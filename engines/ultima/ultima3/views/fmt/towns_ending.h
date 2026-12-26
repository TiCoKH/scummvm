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

#ifndef ULTIMA_ULTIMA3_VIEWS_FMT_TOWNS_ENDING_H
#define ULTIMA_ULTIMA3_VIEWS_FMT_TOWNS_ENDING_H

#include "common/array.h"
#include "graphics/surface.h"
#include "ultima/ultima3/views/fmt/towns_game_view.h"

namespace Ultima {
namespace Ultima3 {
namespace Views {

/** Epilogue of the FM Towns game, with pictures next to the text */
class TownsEnding : public TownsGameView {
private:
	enum State {
		kStateNone,
		kStatePicture,		// The next one appears
		kStatePage,			// Waits for a key to go on
		kStateFinished		// Waits for a key to leave
	};

	static const int kPictures = 5;

	State _state = kStateNone;
	uint32 _nextTime = 0;
	Graphics::Surface _pictures[kPictures];
	Common::Array<byte> _pixels;	// Of the picture as it is shown
	int _pictureStep = 0;
	int _page = 0;
	Shared::TextBox *_storyBox = nullptr;
	Shared::TextBox *_pictureBox = nullptr;

	void loadPictures();
	/** Show some more pixels of the picture (END_drawImage) */
	void dissolve();
	void drawPicture();
	void startPage();
	void showPage();
	void printPage(int page);

protected:
	void start() override;
	void freeResources() override;

public:
	TownsEnding();
	~TownsEnding() override;

	bool msgKeypress(const Graphics::Views::KeypressMessage &msg) override;
	bool tick() override;
};

} // namespace Views
} // namespace Ultima3
} // namespace Ultima

#endif
