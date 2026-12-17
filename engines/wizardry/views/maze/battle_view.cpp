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

#include "wizardry/views/maze/battle_view.h"
#include "common/config-manager.h"
#include "wizardry/game/inn.h"
#include "wizardry/ui/battle_screens.h"
#include "wizardry/ui/maze_screens.h"
#include "wizardry/views/maze/rewards_view.h"
#include "wizardry/views/views.h"
#include "wizardry/wizardry.h"

namespace Wizardry {
namespace InMaze {

enum {
	kMsgSlaughtered = 510,
	kMsgLeaveCemetery = 511,
	kMsgFriendly = 1000,
	kMsgFightOrLeave = 1001,
	kMsgFightKey = 1002,
	kMsgLeaveKey = 1003,
	kMsgPartySurprises = 1020,
	kMsgMonstersSurprise = 1021,
	kMsgOptFight = 1022,       // "f)IGHT/"
	kMsgOptDispel = 1023,      // "D)ISPELL/"
	kMsgOptSpell = 1024,       // "S)PELL/"
	kMsgItemOnPerson = 1011,
	kMsgItemOnGroup = 1012,
	kMsgUseWhich = 1013,
	kMsgUseLeave = 1014,
	kMsgSpellPointsExhausted = 1015,
	kMsgDontKnowSpell = 1016,
	kMsgCastOnPerson = 1017,
	kMsgCastOnGroup = 1018,
	kMsgSpellName = 1019,
	kMsgOptRest = 1025,        // "U)SE ITEM/p)ARRY/R)UN/T)AKE BACK"
	kMsgDispelWhich = 1028,
	kMsgFightWhich = 1030,
	kMsgPressToFight = 1035,
	kMsgTakeBackOrders = 1036,
	kMsgTakeBackKey = 1037
};

void BattleView::start(int monsterId, bool canRun, int kind) {
	BattleView *view = &views()._battle;
	view->_monsterId = monsterId;
	view->_kind = kind;

	view->_battle.reset(new Battle(_G(party), _G(monsters), _G(messages), _G(mazeState)));
	view->_battle->begin(monsterId, canRun, kind);

	view->_pictures.show(view->_battle->pictures(), _G(pictures));

	view->addView();
	if (view->_battle->isFriendly()) {
		view->_state = kFriendly;
		view->redraw();
	} else {
		view->nextRound();
	}
}

void BattleView::drawBackground(Screens &screens) {
	// Everything is drawn in drawTown()
}

void BattleView::drawTown(Screens &screens) {
	BattleScreens battleScreens(screens);

	const MessageData &messages = _G(messages);

	// CINIT 17 asks before the first round draws the monsters
	if (_state == kFriendly) {
		MazeScreens(screens).drawMaze(_G(mazeLevel), _G(mazeState), false, false);
		battleScreens.drawBattleWindows();
	} else {
		battleScreens.drawBattle(*_battle, _pictures);
	}
	TextWindow window = battleScreens.battleWindow();

	switch (_state) {
	case kFriendly:
		window.printCenteredLine(messages.get(kMsgFriendly));
		window.printCenteredLine(messages.get(MonsterList::nameMessage(_monsterId, true, true)));
		window.newLine();
		window.printCenteredLine(messages.get(kMsgFightOrLeave));
		break;

	case kAnnounce:
		window.printCenteredLine(messages.get(
			_battle->surprise() == Battle::kPartySurprises ? kMsgPartySurprises : kMsgMonstersSurprise));
		break;

	case kOptions:
		battleScreens.drawBattleOptions(_G(party).member(_member), _options, _menu);
		break;

	case kWhichGroup:
		window.PRINTSTR(messages.get(_dispelling ? kMsgDispelWhich : kMsgFightWhich));
		break;

	case kSpellName:
		window.PRINTSTR(messages.get(kMsgSpellName));
		window.PRINTSTR(_typed);
		if (!_refusal.empty())
			window.PRINTSTR(0, 2, _refusal);
		break;

	case kSpellTarget:
		window.PRINTSTR(messages.get(Spells::target(_spell) == Spells::kTargetMember ?
			kMsgCastOnPerson : kMsgCastOnGroup));
		break;

	case kBoon:
		battleScreens.drawBoons(_battle->boons());
		break;

	case kSpellPick:
		window.PRINTSTR(messages.get(kMsgSpellName));
		battleScreens.drawSpellPick(_G(party).member(_member), _matches,
			BattleScreens::kMsgSpellPickTitle, BattleScreens::kMsgSpellPickLeave, _pickPage);
		break;

	case kUseWhich: {
		window.printCenteredLine(messages.get(kMsgUseWhich));
		window.printCenteredLine(messages.get(kMsgUseLeave));

		// The usable items, by their places in the pack
		battleScreens.drawUsableItems(_G(party).member(_member), usableItems());
		break;
	}

	case kItemTarget:
		window.PRINTSTR(messages.get(Spells::target(_spell) == Spells::kTargetMember ?
			kMsgItemOnPerson : kMsgItemOnGroup));
		break;

	case kConfirm:
		window.printCenteredLine(messages.get(kMsgPressToFight));
		window.printCenteredLine(messages.get(kMsgTakeBackOrders));
		break;

	case kTelling:
	case kSinking:
		if (_line < _lines.size())
			BattleScreens::printLines(window, _lines[_line]);
		break;

	case kOver:
		for (uint i = 0; i < _ending.size(); ++i)
			window.printCenteredLine(_ending[i]);
		break;
	}
}

const Party &BattleView::shownParty() const {
	return (_state == kTelling || _state == kSinking || _state == kBoon) ? _partyBefore : _G(party);
}

void BattleView::nextRound() {
	// Who ran or was carried off sees nothing more of the monsters
	if (_battle->outcome() != Battle::kUndecided) {
		beginRound();
		return;
	}

	_battle->clearFallen();
	sinkPictures();
}

void BattleView::sinkPictures() {
	if (_pictures.sink(_battle->pictures())) {
		_state = kSinking;
		delayFrames(kSinkFrames);
		redraw();
	} else {
		beginRound();
	}
}

void BattleView::beginRound() {
	_battle->prepareRound();
	_pictures.show(_battle->pictures(), _G(pictures));
	if (_battle->outcome() != Battle::kUndecided) {
		finish();
		return;
	}

	if (_battle->surprise() != Battle::kNoSurprise) {
		_state = kAnnounce;
		delayFrames(kPauseFrames);
		redraw();
		return;
	}

	_battle->startOrders();
	askMember(0);
}

void BattleView::orderSpell(int spell) {
	const MessageData &messages = _G(messages);
	const Character &c = _G(party).member(_member);

	// A refusal is shown below the name, which can then be typed again
	if (!c.knowsSpell(spell)) {
		_refusal = messages.get(kMsgDontKnowSpell);
		return;
	}
	if (!Spells::canCast(c, spell)) {
		_refusal = messages.get(kMsgSpellPointsExhausted);
		return;
	}

	_spell = spell;
	const Spells::Target target = Spells::target(_spell);
	if (target == Spells::kTargetNone) {
		_battle->orderCast(_member, _spell, 0);
		nextMember();
		return;
	}
	if (target == Spells::kTargetGroup && _battle->enemyGroups() == 1) {
		_battle->orderCast(_member, _spell, 1);
		nextMember();
		return;
	}
	_state = kSpellTarget;
	redraw();
}

Common::Array<uint> BattleView::usableItems() const {
	Common::Array<uint> usable;
	const Character &c = _G(party).member(_member);
	for (int i = 0; i < c.itemCount; ++i) {
		const ItemSlot &slot = c.items[i];
		if (slot.id >= 0 && slot.id < (int)_G(items).size() && _G(items)[slot.id].usableInFight(slot))
			usable.push_back(i);
	}
	return usable;
}

void BattleView::useItem() {
	const Item &item = _G(items)[_G(party).member(_member).items[_itemSlot].id];
	_spell = item.spellPower;

	const Spells::Target target = Spells::target(_spell);
	if (target == Spells::kTargetNone || (target == Spells::kTargetGroup && _battle->enemyGroups() == 1)) {
		_battle->orderUseItem(_member, _itemSlot, item, target == Spells::kTargetNone ? 0 : 1);
		nextMember();
		return;
	}
	_state = kItemTarget;
	redraw();
}

void BattleView::askMember(uint member) {
	const Party &party = _G(party);
	const MessageData &messages = _G(messages);

	// On to the first one who can give an order
	while (member < party.size() && !_battle->canOrder(member))
		++member;

	if (member >= party.size()) {
		// With nobody to order, as when surprised, the round just runs
		bool anyone = false;
		for (uint i = 0; i < party.size(); ++i)
			anyone |= _battle->canOrder(i);
		if (!anyone) {
			playRound();
			return;
		}

		_state = kConfirm;
		redraw();
		return;
	}

	_member = member;
	_options.clear();
	if (_battle->mayFight(member))
		_options += messages.get(kMsgOptFight);
	if (_battle->mayDispel(member))
		_options += messages.get(kMsgOptDispel);
	_options += messages.get(kMsgOptSpell);
	_options += messages.get(kMsgOptRest);

	// Without "fight", parrying is what RETURN gives; the list marks it
	_state = kOptions;
	redraw();
}

void BattleView::nextMember() {
	askMember(_member + 1);
}

void BattleView::playRound() {
	_partyBefore = _G(party);
	_lines.clear();
	_battle->runRound(_lines);
	_line = 0;
	tellRound();
}

void BattleView::tellRound() {
	if (_lines.empty()) {
		roundTold();
		return;
	}
	// What was told is shown before a spell carries the party away

	_state = kTelling;
	delayFrames(lineFrames());
	redraw();
}

uint BattleView::lineFrames() const {
	return MAX<uint>(1, kPauseFrames * _G(messageDelay) / 20);
}

void BattleView::roundTold() {
	// The round may be waiting for the choice of a boon
	if (_battle->wishPending()) {
		_state = kBoon;
		redraw();
	} else {
		nextRound();
	}
}

void BattleView::finish() {
	const MessageData &messages = _G(messages);
	_ending.clear();

	switch (_battle->outcome()) {
	case Battle::kVictory: {
		// Experience, the chest and the treasure have their own view
		Inn inn(_G(scenario), messages);
		Common::Array<Common::String> drained;
		_battle->fixDrained(inn, drained);
		RewardsView::start(_battle->awardExperience(), _monsterId, _kind, drained);
		return;
	}

	case Battle::kDefeat:
		_ending.push_back(messages.get(kMsgSlaughtered));
		_ending.push_back(messages.get(kMsgLeaveCemetery));
		break;

	case Battle::kRecalled:
		// LOKTOFEIT: home
		g_events->replaceView(&views()._townCastle, true);
		return;

	default: {
		// Ran away, or carried off by MALOR: back to the maze, which
		// loads the level again when it gets the focus. Who was drained
		// is told first, with their experience set for their new level.
		Inn inn(_G(scenario), messages);
		_battle->fixDrained(inn, _ending);
		if (_ending.empty()) {
			close();
			return;
		}
		break;
	}
	}

	_state = kOver;
	redraw();
}

void BattleView::timeout() {
	switch (_state) {
	case kAnnounce:
		_battle->startOrders();
		askMember(0);
		break;

	case kTelling:
		if (_line + 1 < _lines.size()) {
			++_line;
			delayFrames(lineFrames());
			redraw();
		} else {
			roundTold();
		}
		break;

	case kSinking:
		sinkPictures();
		break;

	default:
		TownView::timeout();
		break;
	}
}

void BattleView::choose(int result, uint16 ascii) {
	const MessageData &messages = _G(messages);
	Party &party = _G(party);

	switch (_state) {
	case kOptions:
		chooseOptions(ascii);
		return;

	case kWhichGroup: {
		const int group = ascii - '0';
		if (group < 1 || group > _battle->enemyGroups()) {
			// WIZARDRY 32 takes RETURN and 0
			if (ascii != kKeyReturn && ascii != '0')
				rejectKey();
			return;
		}
		if (_dispelling)
			_battle->orderDispel(_member, group);
		else
			_battle->orderFight(_member, group);
		nextMember();
		return;
	}

	case kFriendly:
		if (ascii == (byte)messages.get(kMsgFightKey)[0]) {
			_battle->answerFriendly(true);
			nextRound();
		} else if (ascii == (byte)messages.get(kMsgLeaveKey)[0]) {
			// Back to the maze in peace: nothing to win
			_battle->answerFriendly(false);
			close();
		}
		return;

	case kSpellName:
		chooseSpellName(ascii);
		return;

	case kBoon: {
		const int number = ascii - '0';
		if (number < 1 || number > (int)_battle->boons().size())
			return;
		_lines.clear();
		_line = 0;
		_battle->chooseBoon(number - 1, _lines);
		tellRound();
		return;
	}

	case kSpellPick:
		chooseSpellPick(ascii);
		return;

	case kUseWhich:
		chooseUseWhich(ascii);
		return;

	case kItemTarget:
		chooseItemTarget(ascii);
		return;

	case kSpellTarget:
		chooseSpellTarget(ascii);
		return;

	case kConfirm:
		if (ascii == kKeyReturn) {
			playRound();
		} else if (ascii == (byte)messages.get(kMsgTakeBackKey)[0]) {
			_battle->startOrders();
			askMember(0);
		}
		return;

	case kTelling:
	case kSinking:
		// A key hurries the telling along
		cancelDelay();
		timeout();
		return;

	case kOver:
		if (ascii != kKeyReturn)
			return;
		if (_battle->outcome() == Battle::kDefeat) {
			Maze::wipedOut(party, _G(mazeState));
			g_events->replaceView(&views()._townCastle, true);
		} else {
			close();
		}
		return;

	default:
		return;
	}
}

void BattleView::chooseOptions(uint16 ascii) {
	Party &party = _G(party);

	// The lists differ from member to member, so go by the letter.
	// RETURN is the option marked for it.
	uint16 key = ascii;
	if (ascii == kKeyReturn)
		key = _battle->mayFight(_member) ? 'F' : 'P';

	switch (key) {
	case 'F':
	case 'D':
		// Not in this member's list: CUTIL 2's menu turns the key down
		if (key == 'F' ? !_battle->mayFight(_member) : !_battle->mayDispel(_member)) {
			rejectKey();
			return;
		}
		_dispelling = (key == 'D');
		// With one group there is nothing to ask
		if (_battle->enemyGroups() == 1) {
			if (_dispelling)
				_battle->orderDispel(_member, 1);
			else
				_battle->orderFight(_member, 1);
			nextMember();
		} else {
			_state = kWhichGroup;
			redraw();
		}
		return;

	case 'P':
		_battle->orderParry(_member);
		nextMember();
		return;

	case 'S':
		_typed.clear();
		_refusal.clear();
		_state = kSpellName;
		redraw();
		return;

	case 'R':
		if (_battle->tryRun())
			finish();
		else
			playRound();
		return;

	case 'T':
		_battle->startOrders();
		askMember(0);
		return;

	case 'U':
		// Nothing in the pack: nothing to ask
		if (party.member(_member).itemCount == 0)
			return;
		_state = kUseWhich;
		redraw();
		return;

	default:
		rejectKey();
		return;
	}
}

void BattleView::chooseSpellName(uint16 ascii) {
	const MessageData &messages = _G(messages);
	Party &party = _G(party);

	if (ascii == kKeyBackspace) {
		if (!_typed.empty())
			_typed.deleteLastChar();
		else
			rejectKey();
	} else if (ascii == kKeyEscape) {
		_typed.clear();
	} else if ((ascii == '?' || ascii == ' ') && ConfMan.getBool("spell_picker")) {
		// Every spell the caster can cast now, to pick from
		const Common::Array<int> all = Spells::castable(party.member(_member));
		if (all.empty()) {
			rejectKey();
			return;
		}
		_typed.clear();
		_refusal.clear();
		_matches = all;
		_pickPage = 0;
		_state = kSpellPick;
		redraw();
		return;
	} else if (ascii != kKeyReturn) {
		if (ascii >= 'A' && ascii <= 'Z' && _typed.size() < 12)
			_typed += (char)ascii;
		else
			rejectKey();
	} else if (_typed.empty()) {
		// No name: back to the choices
		askMember(_member);
		return;
	} else {
		// The name, or as much of it as tells it from the others known;
		// when several known spells begin alike, a list to pick from
		const Common::String typed = _typed;
		_typed.clear();
		if (_G(rules).spellByFirstFit) {
			// The first spell the name fits; with none, the choices again
			const Common::Array<int> fits = Spells::findJapanese(messages, typed);
			if (fits.empty()) {
				askMember(_member);
				return;
			}
			orderSpell(fits[0]);
			if (_state != kSpellName)
				return;
			redraw();
			return;
		}
		const Common::Array<int> found = Spells::find(messages, party.member(_member), typed);

		if (found.size() > 1) {
			_matches = found;
			_pickPage = 0;
			_state = kSpellPick;
			redraw();
			return;
		}
		if (found.empty()) {
			_refusal = messages.get(kMsgDontKnowSpell);
		} else {
			orderSpell(found[0]);
			if (_state != kSpellName)
				return;
		}
	}
	if (ascii != kKeyReturn)
		_refusal.clear();
	redraw();
}

void BattleView::chooseSpellPick(uint16 ascii) {
	if (ascii == kKeyReturn) {
		askMember(_member);
		return;
	}
	if (ascii == ' ' && _matches.size() > BattleScreens::kSpellPickPage) {
		const uint pages = (_matches.size() + BattleScreens::kSpellPickPage - 1) / BattleScreens::kSpellPickPage;
		_pickPage = (_pickPage + 1) % pages;
		redraw();
		return;
	}
	const int which = _pickPage * BattleScreens::kSpellPickPage + ascii - 'A';
	if (ascii < 'A' || ascii >= 'A' + BattleScreens::kSpellPickPage || which >= (int)_matches.size()) {
		rejectKey();
		return;
	}
	_state = kSpellName;
	_refusal.clear();
	orderSpell(_matches[which]);
	if (_state == kSpellName)
		redraw();
}

void BattleView::chooseUseWhich(uint16 ascii) {
	Party &party = _G(party);

	if (ascii == kKeyReturn || ascii == '0') {
		askMember(_member);
		return;
	}
	const int number = ascii - '0';
	const Character &c = party.member(_member);
	if (number < 1 || number > c.itemCount) {
		rejectKey();
		return;
	}
	const ItemSlot &slot = c.items[number - 1];
	if (slot.id < 0 || slot.id >= (int)_G(items).size())
		return;
	const Item &item = _G(items)[slot.id];
	if (_G(rules).anyItemWithSpellInFight ? item.spellPower == 0 : !item.usableInFight(slot))
		return;

	_itemSlot = number - 1;
	useItem();
}

void BattleView::chooseItemTarget(uint16 ascii) {
	Party &party = _G(party);

	const Item &item = _G(items)[party.member(_member).items[_itemSlot].id];
	if (ascii == kKeyReturn || ascii == '0') {
		askMember(_member);
		return;
	}
	const int number = ascii - '0';
	if (Spells::target(_spell) == Spells::kTargetMember) {
		if (number < 1 || number > (int)party.size()) {
			rejectKey();
			return;
		}
		_battle->orderUseItem(_member, _itemSlot, item, number - 1);
	} else {
		if (number < 1 || number > _battle->enemyGroups()) {
			rejectKey();
			return;
		}
		_battle->orderUseItem(_member, _itemSlot, item, number);
	}
	nextMember();
}

void BattleView::chooseSpellTarget(uint16 ascii) {
	Party &party = _G(party);

	const int number = ascii - '0';
	const bool back = ascii == kKeyReturn || ascii == '0';
	if (Spells::target(_spell) == Spells::kTargetMember) {
		if (number < 1 || number > (int)party.size()) {
			if (!back)
				rejectKey();
			return;
		}
		_battle->orderCast(_member, _spell, number - 1);
	} else {
		if (number < 1 || number > _battle->enemyGroups()) {
			if (!back)
				rejectKey();
			return;
		}
		_battle->orderCast(_member, _spell, number);
	}
	nextMember();
}

} // End of namespace InMaze
} // End of namespace Wizardry
