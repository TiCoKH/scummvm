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


#include "ultima/ultima1/views/fmt/intro_towns_port.h"

#include "common/textconsole.h"

namespace Ultima {
namespace Ultima1 {
namespace Views {

IntroTownsPort::IntroTownsPort(IntroTownsGraphics &graphics, Shared::TextBox &box0,
		IntroKeyboardBuffer &keyboard) :
		_box0(box0), _graphics(graphics), _keyboard(keyboard) {
	if (!box0.isInitialized())
		error("IntroTownsPort: Text box 0 must be initialized");
}

bool IntroTownsPort::drawSlide(uint8 slideIndex) {
	return _graphics.drawSlide(slideIndex);
}

void IntroTownsPort::applyTextBoxFont(uint8 boxIndex) {
	if (boxIndex != 0)
		error("IntroTownsPort: Unsupported text box %u", boxIndex);
	_box0.applyFont();
}

void IntroTownsPort::setDisplayPage(int32 legacyMode) {
	if (!_graphics.setDisplayPage(legacyMode))
		error("IntroTownsPort: Unsupported display mode %d", legacyMode);
}

void IntroTownsPort::prepareTextBox(uint8 boxIndex) {
	if (boxIndex != 0)
		error("IntroTownsPort: Unsupported text box %u", boxIndex);
	_box0.prepare();
}

void IntroTownsPort::printTextBoxString(uint8 boxIndex, const char *sjisBytes) {
	if (boxIndex != 0)
		error("IntroTownsPort: Unsupported text box %u", boxIndex);
	for (; _pendingLines > 0; --_pendingLines)
		_box0.advanceLine();
	_box0.printSjis(sjisBytes);
}

void IntroTownsPort::advanceTextBoxLine(uint8 boxIndex) {
	if (boxIndex != 0)
		error("IntroTownsPort: Unsupported text box %u", boxIndex);
	if (_keepLastLine)
		++_pendingLines;
	else
		_box0.advanceLine();
}

void IntroTownsPort::resetBoxTo(uint8 boxIndex, int32 column, int32 row) {
	if (boxIndex != 0)
		error("IntroTownsPort: Unsupported text box %u", boxIndex);
	_pendingLines = 0;
	_box0.setCursor(column, row);
}

void IntroTownsPort::present() {
	_graphics.present();
}

void IntroTownsPort::clearPendingKeyboard() {
	_keyboard.clearPendingKeyPresses();
}

} // namespace Views
} // namespace Ultima1
} // namespace Ultima
