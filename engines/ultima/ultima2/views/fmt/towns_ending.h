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

#ifndef ULTIMA_ULTIMA2_VIEWS_FMT_TOWNS_ENDING_H
#define ULTIMA_ULTIMA2_VIEWS_FMT_TOWNS_ENDING_H

#include "graphics/surface.h"
#include "ultima/ultima2/views/fmt/towns_game_view.h"

namespace Ultima {
namespace Ultima2 {
namespace Views {

/** Ending of the FM Towns game, with pictures next to the story */
class TownsEnding : public TownsGameView {
private:
	enum State {
		kStateNone,
		kStateStory,
		kStatePicture,		// The next one moves in from the top
		kStateFinished		// Waits for a key
	};

	static const int kPictures = 5;

	State _state = kStateNone;
	uint32 _nextTime = 0;
	Graphics::Surface _pictures[kPictures];
	int _picture = -1;			// The one that is shown or moves in
	int _pictureRows = 0;		// That have moved in
	int _step = 0;				// Of the story
	Shared::TextBox *_storyBox = nullptr;

	void loadPictures();
	void drawRows(int picture, int firstRow, int rows, int y);
	void movePicture();
	void showNextStep();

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
} // namespace Ultima2
} // namespace Ultima

#endif
