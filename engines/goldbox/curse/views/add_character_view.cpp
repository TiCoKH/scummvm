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

#include "goldbox/curse/views/add_character_view.h"
#include "goldbox/engine.h"
#include "goldbox/vm_interface.h"
#include "goldbox/curse/data/curse_character.h"

namespace Goldbox {
namespace Curse {
namespace Views {

namespace {

const uint8 kMessageColor = 10;
// TextRend.PauseOnly: the game speed times 100 ms.
const uint kPauseFrames = FRAME_RATE / 10;

} // namespace

AddCharacterView::AddCharacterView() {
	Common::Array<Common::String> labels;
	labels.push_back(VmInterface::getString("addchar.curse"));
	labels.push_back(VmInterface::getString("addchar.pool"));
	labels.push_back(VmInterface::getString("addchar.hillsfar"));
	labels.push_back(VmInterface::getString("labels.exit"));
	_sourceItems.generateMenuItems(labels, true);

	Classic::Views::Dialogs::HorizontalMenuConfig cfg;
	cfg.promptTxt = VmInterface::getString("addchar.from");
	cfg.menuItemList = &_sourceItems;
	cfg.textColor = 10;
	cfg.selectColor = 15;
	cfg.promptColor = 13;
	cfg.allowNumPad = false;
	cfg.suppressUnhandledKeys = true;
	cfg.backgroundColor = 0;
	cfg.singleItemMode = false;
	_sourceMenu = new Classic::Views::Dialogs::HorizontalMenu("AddSourceMenu", cfg);
	_sourceMenu->setParent(this);
	_sourceMenu->deactivate();
}

AddCharacterView::~AddCharacterView() {
	delete _sourceMenu;
}

bool AddCharacterView::msgFocus(const FocusMessage &msg) {
	showSourceMenu();
	return true;
}

bool AddCharacterView::msgUnfocus(const UnfocusMessage &msg) {
	_sourceMenu->deactivate();
	return Classic::Views::AddCharacterView::msgUnfocus(msg);
}

bool AddCharacterView::msgKeypress(const KeypressMessage &msg) {
	if (!_message.empty())
		return true;
	// The hidden roster menu's prompt would take the keys otherwise.
	if (_source < 0)
		return _sourceMenu->isActive() ? _sourceMenu->send(msg) : true;
	return Classic::Views::AddCharacterView::msgKeypress(msg);
}

void AddCharacterView::handleMenuResult(const MenuResultMessage &result) {
	if (_source < 0) {
		pickSource(result);
		return;
	}
	Classic::Views::AddCharacterView::handleMenuResult(result);
}

void AddCharacterView::draw() {
	if (_source >= 0) {
		Classic::Views::AddCharacterView::draw();
		if (!_message.empty()) {
			Surface s = getSurface();
			s.clearBox(0, 24, 39, 24, 0);
			s.writeStringC(0, 24, kMessageColor, _message);
			delayFrames(_messageFrames);
		}
		return;
	}
	drawWindow(1, 1, 38, 22);
	_sourceMenu->setRedraw();
	_sourceMenu->draw();
}

void AddCharacterView::timeout() {
	if (_message.empty())
		return;
	// PrintBottomLine's pause is over: the menu takes the keys again.
	_message.clear();
	_rosterMenu->activate();
	redraw();
}

Data::ADnDCharacter *AddCharacterView::loadEntry(int index,
		const Common::String &name, Common::String &errorMessage) {
	(void)name;
	if (_source < 0 || index < 0 || index >= (int)_entries.size()) {
		errorMessage = "No such character";
		return nullptr;
	}
	return loadImportFile((ImportSource)_source, _characterDataPath,
		_entries[index].file, errorMessage);
}

bool AddCharacterView::admitCharacter(const Data::ADnDCharacter &character) {
	const JoinResult result = checkPartyJoin(*VmInterface::getParty(),
		character, _join);
	if (result == kJoinAccepted)
		return true;

	// PrintBottomLine; the paladin's refusal pauses twice.
	uint pauses = 1;
	switch (result) {
	case kJoinPaladinRefusesEvil:
		_message = VmInterface::getString("addchar.paladinevil");
		pauses = 2;
		break;
	case kJoinTooManyRangers:
		_message = VmInterface::getString("addchar.rangers");
		break;
	case kJoinPaladinIntolerant:
		_message = _join.paladinName + VmInterface::getString("addchar.noevil");
		break;
	default:
		return false;
	}
	_messageFrames = MAX<uint>(1, pauses * VmInterface::getGameSpeed()
		* kPauseFrames);
	redraw();
	return false;
}

bool AddCharacterView::partyComplete() const {
	return isPartyComplete(*VmInterface::getParty(), _join);
}

void AddCharacterView::showSourceMenu() {
	_source = -1;
	_join = PartyJoinState();
	_message.clear();
	_entries.clear();
	_rosterMenu->deactivate();
	_sourceItems.currentSelection = 0;
	_sourceMenu->activate();
	redraw();
}

void AddCharacterView::pickSource(const MenuResultMessage &result) {
	_sourceMenu->deactivate();
	const int picked = result._hasIntValue ? result._intValue : -1;
	if (!result._success || picked < 0 || picked >= kImportSourceCount) {
		replaceView("Mainmenu");
		return;
	}

	// LoadCharlist: the source's files; nothing listed ends the menu.
	Common::StringArray party;
	for (Data::PlayerCharacter *pc : *VmInterface::getParty())
		party.push_back(pc->name);
	_characterDataPath = g_engine->resolveSavePath();
	listImportSource((ImportSource)picked, _characterDataPath, party, _entries);
	if (_entries.empty()) {
		replaceView("Mainmenu");
		return;
	}

	_source = picked;
	_rosterList->items.clear();
	for (uint i = 0; i < _entries.size(); ++i) {
		Goldbox::MenuItem item;
		item.text = _entries[i].label;
		item.active = true;
		_rosterList->items.push_back(item);
	}
	showRosterMenu();
}

} // namespace Views
} // namespace Curse
} // namespace Goldbox
