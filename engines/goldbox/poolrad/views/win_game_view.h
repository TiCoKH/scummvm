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
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program. If not, see <http://www.gnu.org/licenses/>.
 */

#ifndef GOLDBOX_POOLRAD_VIEWS_WIN_GAME_VIEW_H
#define GOLDBOX_POOLRAD_VIEWS_WIN_GAME_VIEW_H

#include "common/array.h"
#include "common/ptr.h"
#include "common/str.h"
#include "goldbox/classic/views/view.h"

namespace Goldbox {
namespace Gfx {
class Pic;
}
namespace Poolrad {
namespace Views {

/**
 * The ending (ECL PROGRAM 8, Ending.WinGame): the dragon's words
 * (poolrad_global_strings.yml "ending") in the text box, the FINAL pictures in the view box and their animations, timed by the
 * game speed. It plays out without keys; the script then resumes.
 */
class WinGameView : public Classic::Views::View {
public:
	WinGameView();

	/** Reset the sequence; call before showing the view. */
	void start();

	bool msgKeypress(const KeypressMessage &msg) override;
	void draw() override;
	bool tick() override;

private:
	enum Stage {
		kStageAnim,
		kStageHold,
		kStageDone
	};

	struct PlacedPic {
		Common::SharedPtr<Gfx::Pic> pic;
		int x;
		int y;
	};

	void loadText();
	void enterPage();
	void addPicture(int block, int x, int y);
	void startAnimation(int block, int x, int y, int loops);
	void hold(uint32 ms);
	int speed() const;

	Common::Array<Common::String> _lines;
	uint _textFirst;
	uint _textCount;
	Common::Array<PlacedPic> _pictures;
	Common::Array<Common::SharedPtr<Gfx::Pic> > _animFrames;
	Common::Array<uint32> _animDelays;
	int _animX;
	int _animY;
	uint _animFrame;
	int _loops;
	int _loop;
	int _page;
	Stage _stage;
	uint32 _at;
};

} // namespace Views
} // namespace Poolrad
} // namespace Goldbox

#endif
