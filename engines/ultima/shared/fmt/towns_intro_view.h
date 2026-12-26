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

#ifndef ULTIMA_SHARED_FMT_TOWNS_INTRO_VIEW_H
#define ULTIMA_SHARED_FMT_TOWNS_INTRO_VIEW_H

#include "graphics/surface.h"
#include "ultima/shared/fmt/towns_view.h"

namespace Ultima {
namespace Shared {

enum IntroOp {
	INTRO_PICTURE,
	INTRO_TEXT,
	INTRO_CLEAR,		// Clear the text, as each picture does
	INTRO_LINE,			// Start new lines, but only one in English
	INTRO_EMPTY_LINE,	// One more line, also in English
	INTRO_WAIT,
	INTRO_WAIT_ENGLISH	// Not in the original. The English text is longer.
};

struct IntroStep {
	IntroOp _op;
	int _value;
};

/** Intro of one game. The steps are in the order of VIEW_runDemoSequence. */
struct IntroScript {
	const char *_pictureFiles[4];
	const char *const *_textKeys;
	const IntroStep *_steps;
	int _stepCount;
	int _cdTrack;
};

/** Plays an intro (UT1DEMO, UT2DEMO, UT3DEMO), then goes on to the view "TownsTitle" */
class TownsIntroView : public TownsView {
private:
	static const int kPictures = 4;

	const IntroScript &_script;
	bool _isRunning = false;
	int _linesDue = 0;			// Before the next English text
	int _step = 0;
	uint32 _nextTime = 0;
	Graphics::Surface _pictures[kPictures];
	TextBox *_storyBox = nullptr;

	void loadPictures();
	void showPicture(int number);
	void clearText();
	void showText(int number);
	/** Go on until the next pause */
	void showNextSteps();
	void finish();

protected:
	void start() override;
	void freeResources() override;

public:
	TownsIntroView(const IntroScript &script);
	~TownsIntroView() override;

	bool msgKeypress(const Graphics::Views::KeypressMessage &msg) override;
	bool tick() override;
};

} // namespace Shared
} // namespace Ultima

#endif
