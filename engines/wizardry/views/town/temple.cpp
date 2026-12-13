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

#include "wizardry/views/town/temple.h"
#include "wizardry/game/block_walk.h"
#include "wizardry/game/temple.h"
#include "wizardry/ui/town_screens.h"
#include "wizardry/wizardry.h"

namespace Wizardry {
namespace Town {

enum {
	kMsgCheapApostates = 522,
	kMsgWillBeBuried = 523,
	kMsgNeedsKadorto = 524,
	kMsgHasBeenHealed = 529,
	kMsgLives = 530,
	kMsgMenuKeys = 516,   // "HNL"
	kMsgPersonName = 11000
};

namespace {

class EngineDice : public Dice {
public:
	uint roll(uint count) override {
		return g_engine->getRandomNumber(count - 1);
	}
};

} // End of anonymous namespace

bool TempleView::msgFocus(const FocusMessage &msg) {
	_state = _G(rules).isBlockMaze() ? kMenu : kChoose;
	_page = 0;
	listPatients();
	return TownView::msgFocus(msg);
}

void TempleView::drawTown(Screens &screens) {
	TownScreens townScreens(screens);

	Common::Array<Common::String> names;
	if (_state == kMenu || _state == kChoose) {
		for (uint i = _page * Party::kMaxListed; i < _patients.size() && names.size() < Party::kMaxListed; ++i)
			names.push_back(name(_patients[i]));
	}

	switch (_state) {
	case kMenu:
		townScreens.drawTempleChoose(names, true);
		break;
	case kChoose:
		townScreens.drawTempleChoose(names);
		break;
	case kDonation:
		townScreens.drawTempleDonation(donation());
		break;
	case kRitual:
		townScreens.drawTempleRitual(_steps);
		break;
	case kSay:
		if (_afterRitual)
			townScreens.drawTempleRitual(4);
		else
			townScreens.drawTempleDonation(donation());
		townScreens.drawTempleSay(_sayMessage, _sayName);
		break;
	}
}

void TempleView::choose(int result, uint16 ascii) {
	Party &party = _G(party);

	switch (_state) {
	case kMenu: {
		// SHOPS 6: N)EXT PAGE goes on through the list and round
		const Common::String &keys = _G(messages).get(kMsgMenuKeys);
		if (ascii == 13 || (keys.size() > 2 && ascii == (byte)keys[2])) {
			close();
			return;
		}
		if (!keys.empty() && ascii == (byte)keys[0])
			_state = kChoose;
		else if (keys.size() >= 2 && ascii == (byte)keys[1])
			_page = (_page + 1) * Party::kMaxListed < _patients.size() ? _page + 1 : 0;
		else
			return;
		break;
	}

	case kChoose:
		if (ascii == 13) {
			if (_G(rules).isBlockMaze()) {
				_state = kMenu;
				break;
			}
			close();
			return;
		}
		if (ascii < 'A' || _page * Party::kMaxListed + ascii - 'A' >= _patients.size())
			return;
		_patient = _patients[_page * Party::kMaxListed + ascii - 'A'];
		_state = kDonation;
		break;

	case kDonation: {
		// RETURN or 0 leaves
		if (ascii == 13 || ascii == '0') {
			_state = _G(rules).isBlockMaze() ? kMenu : kChoose;
			break;
		}
		if (ascii < '1' || ascii > '0' + (int)party.size()) {
			rejectKey();
			return;
		}

		_afterRitual = false;
		if (!Temple::collect(party, ascii - '1', donation())) {
			say(kMsgCheapApostates, "");
			return;
		}

		_state = kRitual;
		_steps = 1;
		delayFrames(kPauseFrames);
		break;
	}

	default:
		// Nothing can be done while the priests are at work
		return;
	}

	redraw();
}

void TempleView::listPatients() {
	_patients = Temple::patients(_G(party));
	if (_G(rules).isBlockMaze()) {
		const uint people = MIN<uint>(_G(scenario).people.size(), BlockLevels::kMostKilled);
		for (uint i = 0; i < people; ++i) {
			if (_G(blockLevels).killed(i))
				_patients.push_back(kPerson | i);
		}
	}
	if (_page * Party::kMaxListed >= _patients.size())
		_page = 0;
}

Common::String TempleView::name(uint patient) const {
	if (patient & kPerson)
		return _G(messages).get(kMsgPersonName + (patient & ~kPerson));
	return _G(party).rosterEntry(patient).name;
}

void TempleView::say(uint message, const Common::String &name) {
	_sayMessage = message;
	_sayName = name;
	_state = kSay;
	delayFrames(kPauseFrames);
	redraw();
}

int64 TempleView::donation() const {
	enum {
		kOfsPersonLevel = 2
	};

	if (_patient & kPerson) {
		byte record[BlockLevels::kPersonSize];
		if (!_G(blockLevels).person(_G(scenario), _patient & ~kPerson, record))
			return 0;
		return Temple::donationPerson(READ_LE_INT16(record + kOfsPersonLevel));
	}
	const Character &c = _G(party).rosterEntry(_patient);
	return _G(rules).isBlockMaze() ? Temple::donationWizardry5(c) : Temple::donation(c);
}

void TempleView::timeout() {
	if (_state == kRitual) {
		if (++_steps < 4) {
			delayFrames(kPauseFrames);
			redraw();
			return;
		}

		// "Invoke!" and the outcome come together
		_afterRitual = true;
		if (_patient & kPerson) {
			// SHOPS 11: a person always rises
			_G(blockLevels).raisePerson(_patient & ~kPerson);
			say(kMsgLives, name(_patient));
			return;
		}

		EngineDice dice;
		Character &c = _G(party).rosterEntry(_patient);

		switch (_G(rules).isBlockMaze() ? Temple::ritualWizardry5(c, dice) : Temple::ritual(c, dice)) {
		case Temple::kNowLost:
			say(kMsgWillBeBuried, c.name);
			break;
		case Temple::kNowAshes:
			say(kMsgNeedsKadorto, c.name);
			break;
		case Temple::kLives:
			say(kMsgLives, c.name);
			break;
		default:
			say(kMsgHasBeenHealed, c.name);
			break;
		}
	} else if (_state == kSay) {
		listPatients();
		_state = _G(rules).isBlockMaze() ? kMenu : kChoose;
		redraw();
	} else {
		TownView::timeout();
	}
}

} // End of namespace Town
} // End of namespace Wizardry
