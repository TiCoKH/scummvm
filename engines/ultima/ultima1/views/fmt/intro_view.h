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


#ifndef ULTIMA_ULTIMA1_VIEWS_FMT_INTRO_VIEW_H
#define ULTIMA_ULTIMA1_VIEWS_FMT_INTRO_VIEW_H

#include "common/scummsys.h"
#include "common/events.h"

namespace Ultima {
namespace Ultima1 {
namespace Views {

class IntroPort {
public:
	virtual ~IntroPort() {}

	virtual bool drawSlide(uint8 slideIndex) = 0;
	virtual void applyTextBoxFont(uint8 boxIndex) = 0;
	virtual void setDisplayPage(int32 legacyMode) = 0;
	virtual void prepareTextBox(uint8 boxIndex) = 0;
	virtual void printTextBoxString(uint8 boxIndex, const char *bytes) = 0;
	virtual void advanceTextBoxLine(uint8 boxIndex) = 0;
	virtual void resetBoxTo(uint8 boxIndex, int32 arg1, int32 arg2) = 0;
	virtual void present() = 0;
	virtual void clearPendingKeyboard() = 0;
};

struct IntroAssets {
	enum { kTextCount = 21 };
	const char *text[kTextCount];
};

/**
 * FM Towns intro playback: runs the original presentation commands
 * through an IntroPort, waiting between them without blocking
 */
class IntroView {
public:
	enum State {
		kNotStarted,
		kRunning,
		kCompleted,
		kInterrupted,
		kFailed
	};

	IntroView(IntroPort &port, const IntroAssets &assets, uint32 millisPerDelayUnit);

	void start(uint32 nowMillis);
	void update(uint32 nowMillis);
	bool handleEvent(const Common::Event &event);
	void stop();

	State state() const { return _state; }
	bool isWaiting() const { return _waiting; }
	uint16 commandIndex() const { return _nextCommand; }

private:
	void executeUntilWait(uint32 nowMillis);

	IntroPort &_port;
	IntroAssets _assets;
	uint32 _millisPerDelayUnit;
	uint32 _waitStartMillis;
	uint32 _waitDurationMillis;
	uint16 _nextCommand;
	State _state;
	bool _waiting;
};

} // End of namespace Views
} // End of namespace Ultima1
} // End of namespace Ultima

#endif
