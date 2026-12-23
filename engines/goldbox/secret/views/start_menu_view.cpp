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

#include "goldbox/secret/views/start_menu_view.h"
#include "common/textconsole.h"
#include "goldbox/secret/title_music.h"
#include "goldbox/vm_interface.h"

namespace Goldbox {
namespace Secret {
namespace Views {

namespace {

const int kDemoIndex = 1;
const uint kFirstTimeoutSeconds = 30;
const uint kAfterDemoTimeoutSeconds = 10;

} // namespace

StartMenuView::StartMenuView(TitleMusic &music) :
		View("StartMenu"), _music(music) {
	Common::Array<Common::String> labels;
	labels.push_back(VmInterface::getString("startmenu.play"));
	labels.push_back(VmInterface::getString("startmenu.demo"));
	_menuItems.generateMenuItems(labels, true);
	createMenu();
}

StartMenuView::~StartMenuView() {
	delete _menu;
}

void StartMenuView::createMenu() {
	delete _menu;

	// The version lines name the game the first time, the prompt later.
	Classic::Views::Dialogs::HorizontalMenuConfig cfg;
	cfg.promptTxt = _afterDemo ? VmInterface::getString("startmenu.banner")
		: Common::String("              ");
	cfg.menuItemList = &_menuItems;
	cfg.textColor = 10;
	cfg.selectColor = 15;
	cfg.promptColor = 13;
	cfg.allowNumPad = false;
	cfg.suppressUnhandledKeys = true;
	cfg.backgroundColor = 0;
	cfg.singleItemMode = false;
	_menu = new Classic::Views::Dialogs::HorizontalMenu("StartMenuHMenu", cfg);
	_menu->setParent(this);
	_menu->deactivate();
}

bool StartMenuView::msgFocus(const FocusMessage &msg) {
	View::msgFocus(msg);
	_music.stop();
	createMenu();
	_menu->activate();
	delaySeconds(_afterDemo ? kAfterDemoTimeoutSeconds : kFirstTimeoutSeconds);
	redraw();
	return true;
}

bool StartMenuView::msgUnfocus(const UnfocusMessage &msg) {
	cancelDelay();
	_menu->deactivate();
	return View::msgUnfocus(msg);
}

void StartMenuView::draw() {
	Surface s = getSurface();
	s.clear();
	if (!_afterDemo) {
		s.writeStringInverse(0, 22, 10, VmInterface::getString("startmenu.title"));
		s.writeStringInverse(0, 23, 10, VmInterface::getString("startmenu.version"));
	}
	_menu->setRedraw();
	_menu->draw();
}

void StartMenuView::timeout() {
	choose(true);
}

void StartMenuView::handleMenuResult(const MenuResultMessage &result) {
	// Only the Demo hotkey, or Enter on Demo, starts the demo; Space and
	// Escape play, as in the original.
	const bool demo = result._success && result._hasIntValue
		&& result._intValue == kDemoIndex
		&& result._keyCode != Common::KEYCODE_SPACE;
	choose(demo);
}

void StartMenuView::choose(bool demo) {
	cancelDelay();
	_menu->deactivate();
	_afterDemo = demo;
	if (demo) {
		// No demo yet: the introduction runs again, as after a demo.
		warning("Silver Blades: the demo is not supported yet");
		replaceView("Title");
	} else {
		replaceView("Mainmenu");
	}
}

} // namespace Views
} // namespace Secret
} // namespace Goldbox
