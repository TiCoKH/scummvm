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

#include "goldbox/poolrad/views/win_game_view.h"
#include "common/system.h"
#include "goldbox/data/daxblock.h"
#include "goldbox/gfx/backend/gfx_backend.h"
#include "goldbox/gfx/pic.h"
#include "goldbox/classic/classic_engine.h"
#include "goldbox/vm_interface.h"

namespace Goldbox {
namespace Poolrad {

using namespace Classic;
using Classic::g_engine;

namespace Views {

using namespace Classic::Views;

namespace {

// The ending's lines (poolrad_global_strings.yml ending.1 .. ending.13), three pages
// of 3, 6 and 4 lines.
const uint kEndTextPageLines[] = { 3, 6, 4 };
const uint kEndTextLines = 13;
const int kTextRow = 17;

} // anonymous namespace

WinGameView::WinGameView() : View("WinGame"), _textFirst(0), _textCount(0),
		_animX(0), _animY(0), _animFrame(0), _loops(1), _loop(0), _page(0),
		_stage(kStageDone), _at(0) {
}

void WinGameView::start() {
	_pictures.clear();
	_animFrames.clear();
	_animDelays.clear();
	_textFirst = 0;
	_textCount = 0;
	if (_lines.empty())
		loadText();
	_page = 0;
	enterPage();
}

bool WinGameView::msgKeypress(const KeypressMessage &msg) {
	// The ending plays out on its own.
	return true;
}

void WinGameView::draw() {
	Surface s = getSurface();

	s.clearBox(1, kTextRow, 38, kTextRow + 5, 0);
	for (uint i = 0; i < _textCount && _textFirst + i < _lines.size(); ++i)
		s.writeStringC(1, kTextRow + i, 10, _lines[_textFirst + i]);

	if (_pictures.empty() && _animFrames.empty())
		return;
	g_engine->getGfx().setPaletteMode(Gfx::GfxBackend::kPalettePicture);
	for (uint i = 0; i < _pictures.size(); ++i)
		_pictures[i].pic->draw(&s, _pictures[i].x, _pictures[i].y);
	if (_animFrame < _animFrames.size())
		_animFrames[_animFrame]->draw(&s, _animX, _animY);
}

bool WinGameView::tick() {
	const uint32 now = g_system->getMillis();
	if (_stage == kStageHold) {
		if (static_cast<int32>(now - _at) >= 0) {
			++_page;
			enterPage();
		}
	} else if (_stage == kStageAnim) {
		// A frame shows (speed + 3) x its delay in hundredths of a second.
		const uint32 delay = static_cast<uint32>(speed() + 3) *
			_animDelays[_animFrame] * 10;
		if (now - _at >= delay) {
			_at = now;
			if (_animFrame + 1 >= _animFrames.size()) {
				if (++_loop >= _loops) {
					++_page;
					enterPage();
					return View::tick();
				}
				_animFrame = 0;
			} else {
				++_animFrame;
			}
			redraw();
		}
	}
	return View::tick();
}

void WinGameView::loadText() {
	_lines.clear();
	for (uint i = 1; i <= kEndTextLines; ++i)
		_lines.push_back(VmInterface::getString(
			Common::String::format("ending.%u", i)));
}

void WinGameView::enterPage() {
	const int loops = MAX(1, 5 * (10 - speed()) / 2);
	const Common::List<Goldbox::Data::PlayerCharacter *> *party =
		VmInterface::getParty();
	const uint partySize = party ? party->size() : 0;

	switch (_page) {
	case 0:
		_textFirst = 0;
		_textCount = kEndTextPageLines[0];
		addPicture(1, 8, 8);
		startAnimation(2, 24, 40, loops);
		break;
	case 1:
		_pictures.clear();
		addPicture(3, 8, 8);
		// The party's figures by its size.
		if (partySize > 1)
			addPicture(4, 8, 96);
		if (partySize > 2)
			addPicture(5, 112, 80);
		if (partySize > 3)
			addPicture(6, 8, 80);
		_textFirst = kEndTextPageLines[0];
		_textCount = kEndTextPageLines[1];
		startAnimation(7, 24, 8, loops);
		break;
	case 2:
		_textFirst = kEndTextPageLines[0] + kEndTextPageLines[1];
		_textCount = kEndTextPageLines[2];
		startAnimation(8, 24, 8, 1);
		break;
	case 3:
		_animFrames.clear();
		_animDelays.clear();
		hold(static_cast<uint32>(3 * speed() * 225));
		break;
	default:
		_stage = kStageDone;
		g_engine->closeWinGame();
		return;
	}
	redraw();
}

void WinGameView::addPicture(int block, int x, int y) {
	::Goldbox::Data::DaxBlockPtr spritRef = g_engine->loadDax(::Goldbox::Data::DaxFamily::kFinal, block);
	Goldbox::Data::DaxBlockSprit *sprit = dynamic_cast<Goldbox::Data::DaxBlockSprit *>(spritRef.get());
	Gfx::Pic *pic = sprit ? Gfx::Pic::readEgaPicFrame(sprit, 0) : nullptr;
	if (!pic)
		return;
	PlacedPic placed;
	placed.pic.reset(pic);
	placed.x = x;
	placed.y = y;
	_pictures.push_back(placed);
}

void WinGameView::startAnimation(int block, int x, int y, int loops) {
	_animFrames.clear();
	_animDelays.clear();
	_animFrame = 0;
	_animX = x;
	_animY = y;
	_loops = loops;
	_loop = 0;

	::Goldbox::Data::DaxBlockPtr spritRef = g_engine->loadDax(::Goldbox::Data::DaxFamily::kFinal, block);
	Goldbox::Data::DaxBlockSprit *sprit = dynamic_cast<Goldbox::Data::DaxBlockSprit *>(spritRef.get());
	for (int i = 0; sprit && i < sprit->frameCount(); ++i) {
		Gfx::Pic *frame = Gfx::Pic::readEgaPicFrame(sprit, i);
		const Goldbox::Data::DaxBlockSprit::FrameInfo *info = sprit->frameInfo(i);
		if (!frame || !info) {
			delete frame;
			break;
		}
		_animFrames.push_back(Common::SharedPtr<Gfx::Pic>(frame));
		_animDelays.push_back(info->delay);
	}

	// No animation: go straight on.
	if (_animFrames.empty()) {
		hold(0);
		return;
	}
	_stage = kStageAnim;
	_at = g_system->getMillis();
}

void WinGameView::hold(uint32 ms) {
	_stage = kStageHold;
	_at = g_system->getMillis() + ms;
}

int WinGameView::speed() const {
	return MIN<int>(g_engine->getGameSpeed(), 9);
}

} // namespace Views
} // namespace Poolrad
} // namespace Goldbox
