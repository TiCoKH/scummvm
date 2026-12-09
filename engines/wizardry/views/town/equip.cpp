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

#include "wizardry/views/town/equip.h"
#include "wizardry/game/equip.h"
#include "wizardry/game/werdna.h"
#include "wizardry/ui/sheet_screens.h"
#include "wizardry/views/maze/maze_view.h"
#include "wizardry/wizardry.h"

namespace Wizardry {
namespace Town {

enum {
	kMsgYes = 254,
	kMsgNo = 255,
	kMsgWizardry5 = 2000,
	kMsgBalance = 1810,   // four lines each
	kMsgPerish = 1820,
	kMsgExtremes = 1830,
	kMsgScrying = 1840,
	kMsgScryDot = 1841,
	kMsgScryCastle = 1842,
	kMsgScryNothing = 1843
};

namespace {

class EngineDice : public Dice {
public:
	uint roll(uint count) override {
		return g_engine->getRandomNumber(count - 1);
	}
};

} // End of anonymous namespace

void EquipView::open(uint rosterIndex) {
	EquipView *view = static_cast<EquipView *>(g_events->findView("Town.Equip"));
	view->_rosterIndex = rosterIndex;
	view->_anyApplied = false;
	view->_kind = -1;

	if (_G(rules).isWerdna())
		Werdna::resetItemPowers(_G(werdnaGame));
	if (_G(rules).isBlockMaze())
		Equip::beginWizardry5(view->character(), _G(items), true);
	else
		Equip::begin(view->character(), _G(items), true);
	view->addView();
	view->nextKind();
}

void EquipView::applyItem(uint slot) {
	if (_G(rules).isBlockMaze())
		Equip::applyItemWizardry5(character(), slot, _G(items));
	else
		Equip::applyItem(character(), slot, _G(items));
	_anyApplied = true;
}

Character &EquipView::character() {
	return _G(party).rosterEntry(_rosterIndex);
}

void EquipView::drawBackground(Screens &screens) {
	if (g_events->isPresent(InMaze::MazeView::viewName()))
		screens.drawCampBackground(false);
	else
		screens.drawBackground(false);
}

void EquipView::drawTown(Screens &screens) {
	SheetScreens sheetScreens(screens);

	const Character &c = character();
	sheetScreens.drawSheet(c);

	switch (_state) {
	case kChoose:
		sheetScreens.drawEquipChoices(c, _kind, _slots, true);
		break;
	case kCursed:
		sheetScreens.drawEquipCursed();
		break;
	case kPower:
		sheetScreens.drawInvokePower(c, _powerSlot);
		break;
	case kPowerText:
		sheetScreens.drawPowerText(_powerLines);
		break;
	}
}

void EquipView::nextKind() {
	const Character &c = character();

	while (++_kind < Equip::kKindCount) {
		_slots = Equip::candidates(c, Equip::KINDS[_kind], _G(items));
		if (_slots.empty())
			continue;

		// With a cursed item among them there is no choice
		bool cursed = false;
		for (uint i = 0; i < _slots.size(); ++i)
			cursed |= c.items[_slots[i]].cursed;

		if (cursed) {
			afterChoice();
		} else {
			_state = kChoose;
			redraw();
		}
		return;
	}

	_powerSlot = -1;
	nextPower();
}

void EquipView::afterChoice() {
	const Character &c = character();

	// The last cursed item of the kind, if any, puts itself on. This also
	// happens to a cursed item that was just chosen, which the original
	// then counts twice.
	for (uint i = 0; i < _slots.size(); ++i) {
		if (c.items[_slots[i]].cursed) {
			_state = kCursed;
			delayFrames(kPauseFrames);
			redraw();
			return;
		}
	}

	nextKind();
}

void EquipView::timeout() {
	if (_state != kCursed) {
		TownView::timeout();
		return;
	}

	Character &c = character();
	for (int i = _slots.size() - 1; i >= 0; --i) {
		if (c.items[_slots[i]].cursed) {
			c.items[_slots[i]].equipped = true;
			applyItem(_slots[i]);
			break;
		}
	}

	nextKind();
}

void EquipView::nextPower() {
	const Character &c = character();

	while (++_powerSlot < c.itemCount) {
		// Wizardry IV asks about Werdna's items its own way (UTILITIE 10-12)
		const bool power = _G(rules).isWerdna() ? Werdna::hasItemPower(c, _powerSlot, _G(items)) :
			Equip::hasPower(c, _powerSlot, _G(items));
		if (power) {
			_state = kPower;
			redraw();
			return;
		}
	}

	finish();
}

void EquipView::showPowerText(int text) {
	const MessageData &messages = _G(messages);
	_powerLines.clear();

	if (text > Equip::kPowerScrying) {
		// Wizardry IV: one line of what the item did
		_powerLines.push_back(messages.get(text));
	} else if (text == Equip::kPowerScrying) {
		Common::String line = messages.get(kMsgScrying);
		for (int i = 0; i < 8; ++i)
			line += messages.get(kMsgScryDot);
		_powerLines.push_back(line);
		_powerLines.push_back("");
		_powerLines.push_back(messages.get(g_events->isPresent(InMaze::MazeView::viewName()) ? kMsgScryNothing : kMsgScryCastle));
	} else {
		const int first = (text == Equip::kPowerBalance) ? kMsgBalance :
			(text == Equip::kPowerPerish ? kMsgPerish : kMsgExtremes);
		for (int i = 0; i < 4; ++i)
			_powerLines.push_back(messages.get(first + i));
	}

	_state = kPowerText;
	redraw();
}

void EquipView::finish() {
	if (_G(rules).isBlockMaze())
		Equip::endWizardry5(character(), _anyApplied);
	else
		Equip::end(character(), _anyApplied);
	close();
}

void EquipView::choose(int result, uint16 ascii) {
	Character &c = character();
	const MessageData &messages = _G(messages);

	switch (_state) {
	case kChoose:
		// RETURN or 0: none of this kind
		if (ascii == kKeyReturn || ascii == '0') {
			afterChoice();
			return;
		}
		if (ascii < '1' || ascii > '0' + (int)_slots.size())
			return;

		c.items[_slots[ascii - '1']].equipped = true;
		applyItem(_slots[ascii - '1']);
		afterChoice();
		return;

	case kPower: {
		// Wizardry V's messages are 2000 further on
		const uint base = _G(rules).isBlockMaze() ? kMsgWizardry5 : 0;
		if (ascii == (byte)messages.get(base + kMsgYes)[0]) {
			EngineDice dice;
			const int member = _G(party).memberIndexOf(_rosterIndex);
			if (member >= 0 && _G(rules).isBlockMaze()) {
				Equip::invokePowerWizardry5(_G(party), member, _powerSlot, _G(items), dice);
			} else if (member >= 0 && _G(rules).isWerdna()) {
				const int text = Werdna::invokeItem(_G(party), member, _powerSlot, _G(items),
					_G(mazeState), _G(werdnaGame), dice);
				// Power 37 sets the T)IME delay, global 30
				_G(messageDelay) = _G(werdnaGame).global(30);
				if (text != Werdna::kPowerNoText) {
					showPowerText(text == Werdna::kPowerScrying ? (int)Equip::kPowerScrying : text);
					return;
				}
			} else if (member >= 0) {
				const Equip::PowerText text = Equip::invokePower(_G(party), member, _powerSlot, _G(items), dice);
				if (text != Equip::kPowerSilent) {
					showPowerText(text);
					return;
				}
			}
		} else if (ascii != (byte)messages.get(base + kMsgNo)[0]) {
			return;
		}
		nextPower();
		return;
	}

	case kPowerText:
		if (ascii == kKeyReturn)
			nextPower();
		return;

	default:
		// Nothing to do while the curse is announced
		return;
	}
}

} // End of namespace Town
} // End of namespace Wizardry
