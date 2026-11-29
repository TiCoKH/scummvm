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

#include "goldbox/curse/views/codewheel_view.h"
#include "goldbox/data/daxblock.h"
#include "goldbox/data/daxfilemanager.h"
#include "goldbox/engine.h"
#include "goldbox/events.h"
#include "goldbox/vm_interface.h"

namespace Goldbox {
namespace Curse {
namespace Views {

namespace {

// TILES.DAX blocks of the two rune sets.
const uint8 kEspruarBlock = 1;
const uint8 kDethekBlock = 2;
// The runes, in screen cells (the view buffer shows one cell in and down).
const int kRuneCol = 18;
const int kEspruarRow = 4;
const int kDethekRow = 8;
// PrintAndPause at game delay 4 (0.4 s), and at 9 plus Delay(1000) (1.9 s)
// before quitting.
const uint kIncorrectFrames = FRAME_RATE * 4 / 10;
const uint kAbyssFrames = FRAME_RATE * 19 / 10;

Goldbox::Gfx::Pic *loadRune(uint8 block, uint8 frame) {
	Common::SharedPtr<Data::DaxBlockPic> pic =
		VmInterface::getDaxManager().loadAs<Data::DaxBlockPic>(
			Data::DaxFamily::kTiles, block);
	return pic ? Goldbox::Gfx::Pic::readFrame(pic.get(), frame) : nullptr;
}

} // namespace

CodewheelView::CodewheelView() : View("Codewheel") {
	Classic::Views::Dialogs::HorizontalInputConfig cfg = {
		VmInterface::getString("codewheel.input"), 13, 1
	};
	_input = new Classic::Views::Dialogs::HorizontalInput("CodewheelInput", cfg);
	_input->setParent(this);
	_input->deactivate();
}

CodewheelView::~CodewheelView() {
	freeRunes();
	delete _input;
}

void CodewheelView::freeRunes() {
	delete _espruar;
	delete _dethek;
	_espruar = nullptr;
	_dethek = nullptr;
}

bool CodewheelView::msgFocus(const FocusMessage &msg) {
	View::msgFocus(msg);
	_attempts = 0;
	newQuestion();
	return true;
}

bool CodewheelView::msgUnfocus(const UnfocusMessage &msg) {
	cancelDelay();
	_input->deactivate();
	freeRunes();
	return View::msgUnfocus(msg);
}

void CodewheelView::newQuestion() {
	_question = rollWheelQuestion();
	freeRunes();
	_espruar = loadRune(kEspruarBlock, _question.espruar);
	_dethek = loadRune(kDethekBlock, _question.dethek);
	_input->clearInput();
	_input->activate();
	_stage = kAsk;
	redraw();
}

bool CodewheelView::msgKeypress(const KeypressMessage &msg) {
	if (_stage != kAsk)
		return true;
	return _input->msgKeypress(msg);
}

void CodewheelView::draw() {
	Surface s = getSurface();
	s.clear();
	drawWindow(1, 1, 38, 22);
	s.writeStringC(3, 2, 10, VmInterface::getString("codewheel.1"));
	s.writeStringC(3, 3, 10, VmInterface::getString("codewheel.2"));
	s.writeStringC(3, 4, 10, VmInterface::getString("codewheel.3"));
	if (_espruar)
		_espruar->drawAtCharPos(&s, kRuneCol, kEspruarRow);
	if (_dethek)
		_dethek->drawAtCharPos(&s, kRuneCol, kDethekRow);

	s.writeStringC(3, 12, 10, VmInterface::getString("codewheel.4")
		+ Common::String::format("%d", _question.box));
	s.writeStringC(3, 13, 10, VmInterface::getString("codewheel.5"));
	s.writeStringC(14, 13, 15, wheelPath(_question.pathStyle));
	s.writeStringC(25, 13, 10, VmInterface::getString("codewheel.6"));

	switch (_stage) {
	case kAsk:
		_input->draw();
		break;
	case kIncorrect:
		s.writeStringC(0, 24, 14, VmInterface::getString("codewheel.incorrect"));
		break;
	case kAbyss:
		s.writeStringC(0, 24, 14, VmInterface::getString("codewheel.abyss"));
		break;
	}
}

void CodewheelView::handleMenuResult(const MenuResultMessage &result) {
	if (_stage != kAsk)
		return;
	const Common::String reply = result._stringValue;
	if (!reply.empty() && reply[0] == _question.answer) {
		_input->deactivate();
		replaceView("Mainmenu");
		return;
	}

	_input->deactivate();
	++_attempts;
	_stage = _attempts >= kWheelAttempts ? kAbyss : kIncorrect;
	delayFrames(_stage == kAbyss ? kAbyssFrames : kIncorrectFrames);
	redraw();
}

void CodewheelView::timeout() {
	if (_stage == kAbyss) {
		g_engine->quitGame();
		return;
	}
	newQuestion();
}

} // namespace Views
} // namespace Curse
} // namespace Goldbox
