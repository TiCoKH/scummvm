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

#ifndef ULTIMA_ULTIMA2_VIEWS_FMT_TOWNS_INTRO_H
#define ULTIMA_ULTIMA2_VIEWS_FMT_TOWNS_INTRO_H

#include "graphics/surface.h"
#include "ultima/ultima2/views/fmt/towns_game_view.h"

namespace Ultima {
namespace Ultima2 {
namespace Views {

/** Intro of the FM Towns version (UT2DEMO), which goes on to the title */
class TownsIntro : public TownsGameView {
private:
	static const int kPictures = 4;

	bool _isRunning = false;
	bool _isLineDue = false;	// The next English text starts a new line
	int _step = 0;
	uint32 _nextTime = 0;
	Graphics::Surface _pictures[kPictures];
	Shared::TextBox *_storyBox = nullptr;

	void loadPictures();
	void showPicture(int number);
	void showText(int number);
	/** Go on until the next pause */
	void showNextSteps();
	void finish();

protected:
	void start() override;
	void freeResources() override;

public:
	TownsIntro();
	~TownsIntro() override;

	bool msgKeypress(const Graphics::Views::KeypressMessage &msg) override;
	bool tick() override;
};

} // namespace Views
} // namespace Ultima2
} // namespace Ultima

#endif
