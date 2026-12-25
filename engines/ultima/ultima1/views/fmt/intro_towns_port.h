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


#ifndef ULTIMA_ULTIMA1_VIEWS_FMT_INTRO_TOWNS_PORT_H
#define ULTIMA_ULTIMA1_VIEWS_FMT_INTRO_TOWNS_PORT_H

#include "ultima/shared/fmt/text_box.h"
#include "ultima/ultima1/views/fmt/intro_towns_graphics.h"
#include "ultima/ultima1/views/fmt/intro_view.h"

namespace Ultima {
namespace Ultima1 {
namespace Views {

class IntroKeyboardBuffer {
public:
	virtual ~IntroKeyboardBuffer() {}
	virtual void clearPendingKeyPresses() = 0;
};

class IntroTownsPort : public IntroPort {
public:
	IntroTownsPort(IntroTownsGraphics &graphics, Shared::TextBox &box0,
			IntroKeyboardBuffer &keyboard);

	/**
	 * Start a new line only once there is text for it, so that it doesn't
	 * scroll away the first line of a text that fills the box
	 */
	void setKeepLastLine(bool keep) { _keepLastLine = keep; }

	bool drawSlide(uint8 slideIndex) override;
	void applyTextBoxFont(uint8 boxIndex) override;
	void setDisplayPage(int32 legacyMode) override;
	void prepareTextBox(uint8 boxIndex) override;
	void printTextBoxString(uint8 boxIndex, const char *sjisBytes) override;
	void advanceTextBoxLine(uint8 boxIndex) override;
	void resetBoxTo(uint8 boxIndex, int32 column, int32 row) override;
	void present() override;
	void clearPendingKeyboard() override;

private:
	Shared::TextBox &_box0;
	IntroTownsGraphics &_graphics;
	IntroKeyboardBuffer &_keyboard;
	bool _keepLastLine = false;
	int _pendingLines = 0;
};

} // namespace Views
} // namespace Ultima1
} // namespace Ultima

#endif
