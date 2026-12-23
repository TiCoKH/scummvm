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


#include "goldbox/secret/views/modify_character_view.h"
#include "goldbox/secret/data/secret_character.h"
#include "goldbox/secret/views/dialogs/secret_character_profile.h"
#include "goldbox/vm_interface.h"

namespace Goldbox {
namespace Secret {
namespace Views {

using Dialogs::SecretCharacterProfile;

namespace {

const uint kMaxName = 15;

} // namespace

ModifyCharacterView::ModifyCharacterView() : View("ModifyCharacter") {
	Common::StringArray options;
	options.push_back(VmInterface::getString("labels.add"));
	options.push_back(VmInterface::getString("labels.subtract"));
	options.push_back(VmInterface::getString("labels.keep"));
	options.push_back(VmInterface::getString("labels.exit"));
	_menuItems.generateMenuItems(options, true);

	const Classic::Views::Dialogs::HorizontalMenuConfig config = {
		VmInterface::getString("modify.prompt"), &_menuItems, 10, 15, 13,
		true, true, 0, false
	};
	_menu = new Classic::Views::Dialogs::HorizontalMenu("SecretModifyMenu", config);
	_sheet = new SecretCharacterProfile("SecretModifySheet");
	attachDialog(_sheet);
	attachDialog(_menu);
}

ModifyCharacterView::~ModifyCharacterView() {
	detachDialog(_menu);
	delete _menu;
	detachDialog(_sheet);
	delete _sheet;
}

bool ModifyCharacterView::msgFocus(const FocusMessage &msg) {
	View::msgFocus(msg);
	_character = dynamic_cast<SecretCharacter *>(VmInterface::getSelectedCharacter());
	if (!_character)
		return true;
	_savedAbilities = _character->abilities;
	_savedHitPoints = _character->hitPoints;
	_savedName = _character->name;
	_cursor = 0;
	_sheet->activate();
	selectField(0);
	return true;
}

void ModifyCharacterView::draw() {
	if (!_character)
		return;
	_sheet->draw();
	Surface s = getSurface();
	s.clearBox(0, 24, 39, 24, 0);
	if (_field == SecretCharacterProfile::kFieldName)
		s.writeStringC(0, 24, 13, VmInterface::getString("modify.prompt"));
	else
		_menu->draw();
}

bool ModifyCharacterView::msgKeypress(const KeypressMessage &msg) {
	if (!_character) {
		close();
		return true;
	}
	if (_field == SecretCharacterProfile::kFieldName) {
		editName(msg);
		return true;
	}
	return _menu->isActive() ? _menu->send(msg) : true;
}

void ModifyCharacterView::handleMenuResult(const MenuResultMessage &result) {
	if (!_character)
		return;
	if (!result._success) {
		finish(false);
		return;
	}

	Common::KeyCode key = result._keyCode;
	if (key == Common::KEYCODE_SPACE) {
		static const Common::KeyCode kOptions[] = {
			Common::KEYCODE_a, Common::KEYCODE_s, Common::KEYCODE_k, Common::KEYCODE_e
		};
		if (result._intValue >= 0 && result._intValue < (int)ARRAYSIZE(kOptions))
			key = kOptions[result._intValue];
	}

	switch (key) {
	case Common::KEYCODE_a:
		changeField(1);
		break;
	case Common::KEYCODE_s:
		changeField(-1);
		break;
	case Common::KEYCODE_k:
		finish(true);
		break;
	case Common::KEYCODE_e:
		finish(false);
		break;
	case Common::KEYCODE_DOWN:
	case Common::KEYCODE_RETURN:
		selectField(_field + 1);
		break;
	case Common::KEYCODE_UP:
		selectField(_field - 1);
		break;
	default:
		selectField(_field);
		break;
	}
}

void ModifyCharacterView::selectField(int field) {
	const int count = SecretCharacterProfile::kFieldCount;
	_field = (field + count) % count;
	_sheet->setField(_field, _cursor);
	if (_field == SecretCharacterProfile::kFieldName) {
		_menu->deactivate();
	} else {
		_menu->activate();
		_menu->setRedraw();
	}
	redraw();
}

void ModifyCharacterView::changeField(int change) {
	if (_field == SecretCharacterProfile::kFieldHitPoints)
		_character->modifyHitPoints(change);
	else
		_character->modifyAbility(_field, change);
	selectField(_field);
}

void ModifyCharacterView::editName(const KeypressMessage &msg) {
	Common::String &name = _character->name;
	switch (msg.keycode) {
	case Common::KEYCODE_ESCAPE:
		finish(false);
		return;
	case Common::KEYCODE_DOWN:
	case Common::KEYCODE_RETURN:
	case Common::KEYCODE_KP_ENTER:
	case Common::KEYCODE_UP:
		name.trim();
		if (name.empty())
			name = _savedName;
		_cursor = MIN<uint>(_cursor, name.size() - 1);
		selectField(_field + (msg.keycode == Common::KEYCODE_UP ? -1 : 1));
		return;
	case Common::KEYCODE_LEFT:
		_cursor = _cursor > 0 ? _cursor - 1 : name.size() - 1;
		break;
	case Common::KEYCODE_RIGHT:
		_cursor = _cursor + 1 < name.size() ? _cursor + 1 : 0;
		break;
	case Common::KEYCODE_DELETE:
		if (name.size() > 1)
			name.deleteChar(_cursor);
		break;
	case Common::KEYCODE_BACKSPACE:
		if (_cursor > 0)
			name.deleteChar(--_cursor);
		break;
	default: {
		char letter = (char)msg.ascii;
		if (letter >= 'a' && letter <= 'z')
			letter -= 'a' - 'A';
		if (msg.ascii < ' ' || msg.ascii > 'z')
			return;
		// Typing replaces the letter; at the end the name grows.
		name.setChar(letter, _cursor);
		if (_cursor + 1 < kMaxName)
			++_cursor;
		if (_cursor == name.size())
			name += ' ';
		break;
	}
	}
	_cursor = MIN<uint>(_cursor, name.size() - 1);
	selectField(_field);
}

void ModifyCharacterView::finish(bool keep) {
	_menu->deactivate();
	_sheet->setField(SecretCharacterProfile::kFieldNone);
	if (keep) {
		_character->finishModification();
	} else {
		_character->abilities = _savedAbilities;
		_character->hitPoints = _savedHitPoints;
		_character->hitPoints.current = _savedHitPoints.max;
		_character->name = _savedName;
		_character->recalcCombatStats();
	}
	close();
}

} // namespace Views
} // namespace Secret
} // namespace Goldbox
