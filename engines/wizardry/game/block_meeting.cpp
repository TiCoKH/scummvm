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

#include "wizardry/game/block_meeting.h"
#include "common/endian.h"
#include "common/util.h"
#include "wizardry/game/character.h"
#include "wizardry/game/monsters.h"
#include "wizardry/game/party.h"
#include "wizardry/resources/messages.h"
#include "wizardry/resources/scenario_file.h"

namespace Wizardry {

namespace {

enum {
	kMsgGotItem = 2102,
	kMsgName = 11000,
	kMsgTriedToSteal = 11100,
	kMsgNotInterested = 11110,
	kMsgAttacks = 11113,
	kMsgLeaves = 11114,
	kMsgNoResponse = 11136,
	kMsgStealsItem = 11157,
	kMsgStealsGold = 11158,
	kMsgRunsAway = 11159,
	kMsgCost = 11160,      // '$' stands for the gold
	kMsgPayIt = 11161,
	kMsgHastyExit = 11164,
	kMsgNotEnoughGold = 11202,
	kMsgMonsterNames = 13000
};

// Words of the record
enum {
	kWordSide = 0,         // 1 good, 3 evil, as the characters' alignment
	kWordLevel = 1,
	kWordPicture = 2,
	kWordMonster = 3,
	kWordFlags = 4,
	kWordGold = 5,         // three words, 10000 to a word
	kWordGreeting = 8,
	kWordReactions = 16,   // eight of kind, value, script
	kWordScripts = 40,     // thirteen of eight steps: command, argument
	kWordKeptFlags = 255
};

// Bits of word 4
enum {
	kFlagGang = 1 << 0,    // the name is one of a list; the gang is named under it
	kFlagThief = 1 << 4    // may steal after the party's options
};

} // End of anonymous namespace

int BlockMeeting::word(uint index) const {
	return READ_LE_INT16(_record + index * 2);
}

void BlockMeeting::setWord(uint index, int value) {
	WRITE_LE_INT16(_record + index * 2, value);
}

int64 BlockMeeting::personGold() const {
	return word(kWordGold) + (int64)word(kWordGold + 1) * 10000 + (int64)word(kWordGold + 2) * 100000000;
}

void BlockMeeting::setPersonGold(int64 gold) {
	gold = MAX<int64>(gold, 0);
	setWord(kWordGold, gold % 10000);
	setWord(kWordGold + 1, gold / 10000 % 10000);
	setWord(kWordGold + 2, MIN<int64>(gold / 100000000, 9999));
}

bool BlockMeeting::levelFlag(uint flag) const {
	return flag < 64 && ((_state->levelFlags()[flag / 16] >> (flag % 16)) & 1);
}

Common::String BlockMeeting::named(uint message, int member) const {
	const Common::String &who = (member >= 0 && member < (int)_party.size()) ? _party.member(member).name : _name;
	const Common::String &text = _messages.get(message);
	Common::String result;
	for (uint i = 0; i < text.size(); ++i) {
		if (text[i] == '^')
			result += who;
		else
			result += text[i];
	}
	return result;
}

void BlockMeeting::sayLine(const Common::String &text, uint pauses) {
	clearRows();
	Output out;
	out.rows[1] = text;
	out.then = Output::kPause;
	out.pauses = pauses;
	_pending.push_back(out);
}

void BlockMeeting::sayLines(uint message, bool wait) {
	if (!wait) {
		// ROLLER 13: line after line at the bottom, RETURN after each four
		uint shown = 0;
		for (uint id = message; _messages.contains(id); ++id) {
			scrollLine(_messages.get(id));
			if (++shown > 3) {
				waitKey();
				shown = 0;
			}
		}
		return;
	}

	// ROLLER 10: a short text starts a line down; RETURN after each four
	// lines and at the end
	uint count = 0;
	for (uint id = message; _messages.contains(id); ++id)
		++count;
	const uint top = (count < 3) ? 1 : 0;

	clearRows();
	uint row = top;
	for (uint id = message; _messages.contains(id); ++id) {
		_rows[row++] = _messages.get(id);
		if (row > 3) {
			waitKey();
			clearRows();
			row = top;
		}
	}
	if (row > top) {
		waitKey();
		clearRows();
	}
}

void BlockMeeting::scrollLine(const Common::String &text) {
	for (uint i = 0; i + 1 < kRows; ++i)
		_rows[i] = _rows[i + 1];
	_rows[kRows - 1] = text;
}

void BlockMeeting::waitKey() {
	Output out;
	for (uint i = 0; i < kRows; ++i)
		out.rows[i] = _rows[i];
	out.then = Output::kWait;
	_pending.push_back(out);
}

void BlockMeeting::clearRows() {
	for (uint i = 0; i < kRows; ++i)
		_rows[i].clear();
}

void BlockMeeting::leave(bool silent) {
	if (!silent)
		sayLine(named(kMsgLeaves, -1));
	_outcome = kLeave;
}

void BlockMeeting::fight() {
	if (!_hostile && _dice.roll(3) == 2)
		turnAgainst();

	// Globals 24, 37 and 39 (the room) for the fight are not modelled
	if (word(kWordFlags) & kFlagGang)
		sayLine(named(kMsgHastyExit, -1));
	_outcome = kFight;
}

void BlockMeeting::turnAgainst() {
	int side = kAlignEvil;
	for (uint i = 0; i < _party.size(); ++i) {
		if (_party.member(i).alignment == kAlignEvil)
			side = kAlignGood;
	}
	setWord(kWordSide, side);
}

int BlockMeeting::contest(int personLevel, int memberLevel, bool mayWin) {
	const int chance = CLIP(_stealChance + 5 * (personLevel - memberLevel), 5, 90);
	const int caught = (100 - chance) / 2;
	const int roll = _dice.roll(100);
	if (roll < chance && mayWin)
		return 1;
	if (roll > 100 - caught)
		return -1;
	return 0;
}

void BlockMeeting::stealFrom(uint member) {
	const Character &c = _party.member(member);
	for (int slot = 0; slot < c.itemCount; ++slot) {
		if (c.items[slot].id > 0 && !c.items[slot].equipped && _dice.roll(3) == 2) {
			stealAttempt(member, slot);
			return;
		}
	}
	stealAttempt(member, -1);
}

void BlockMeeting::stealAttempt(uint member, int slot) {
	Character &c = _party.member(member);
	const int result = contest(word(kWordLevel), c.level, true);
	if (result == -1) {
		sayLine(named(kMsgTriedToSteal, -1));
	} else if (result == 1) {
		uint message = kMsgStealsItem;
		if (slot >= 0) {
			// ROLLER 16: the place keeps an item 0
			ItemSlot &item = c.items[slot];
			if (item.armor)
				c.bodyArmor = 0;
			item = ItemSlot();
		} else {
			int64 gold = (10 + _dice.roll(40)) * (int64)word(kWordLevel);
			gold = MIN(gold, c.gold);
			c.gold -= gold;
			setPersonGold(personGold() + gold);
			message = kMsgStealsGold;
		}

		// ROLLER 26
		clearRows();
		Output out;
		out.rows[1] = named(message, -1);
		out.rows[2] = _messages.get(kMsgRunsAway);
		out.then = Output::kPause;
		out.pauses = 2;
		_pending.push_back(out);
		leave(true);
		return;
	}

	_stealChance -= _dice.roll(10) + c.level + 5;
}

bool BlockMeeting::react(int kind, int value) {
	if (kind == kReactionGold)
		_goldGiven += value;

	for (uint i = 0; i < kReactions; ++i) {
		const uint at = kWordReactions + i * 3;
		if (word(at) != kind)
			continue;
		const int wanted = word(at + 1);
		if (kind == kReactionGold) {
			if (_goldGiven < wanted)
				continue;
			_goldGiven = 0;
		} else if (wanted != value && wanted != 0) {
			continue;
		}
		call(word(at + 2));
		return true;
	}
	return false;
}

void BlockMeeting::call(int script) {
	if (script < 0 || script >= kScripts)
		return;
	Frame frame = { (uint)script, 0 };
	_frames.push_back(frame);
}

void BlockMeeting::runStep() {
	Frame &frame = _frames.back();
	if (frame.step >= kSteps) {
		_frames.pop_back();
		return;
	}
	const uint at = kWordScripts + frame.script * kSteps * 2 + frame.step * 2;
	++frame.step;
	command(word(at), word(at + 1));
}

void BlockMeeting::command(int command, int arg) {
	Character *who = (_member >= 0 && _member < (int)_party.size()) ? &_party.member(_member) : nullptr;
	bool stop = false;

	switch (command) {
	case 1:
		sayLines(arg, false);
		break;
	case 2:
		// Global 37, read by RUNNER 1 and CUTIL 28: not modelled
		break;
	case 3:
		// The member pays
		if (!who || who->gold < arg) {
			sayLines(kMsgNotEnoughGold, false);
			stop = true;
		} else {
			who->gold -= arg;
			setPersonGold(personGold() + arg);
		}
		break;
	case 4:
		// The member is paid
		if (who) {
			who->gold += arg;
			setPersonGold(personGold() > arg ? personGold() - arg : 0);
		}
		break;
	case 5:
		if (who)
			stealFrom(_member);
		break;
	case 6:
		sayLine(named(kMsgAttacks, -1));
		fight();
		break;
	case 7:
		leave(false);
		break;
	case 9:
		_outcome = kCastle;
		break;
	case 10:
		// An attribute raised, up to 18
		if (who && arg >= 0 && arg < 6 && who->attributes[arg] < 18)
			++who->attributes[arg];
		else
			stop = true;
		break;
	case 11:
		if (who) {
			who->hp = who->hpMax;
			who->status = kStatusOk;
			who->poison = 0;
		}
		break;
	case 12:
		stop = true;
		break;
	case 13:
		++_counter;
		break;
	case 14:
		call(arg);
		break;
	case 15:
		_counter = arg;
		break;
	case 17:
		sayLine(_messages.get(arg));
		break;
	case 18:
		sayLines(arg, true);
		break;
	case 19: {
		const int taker = giveItem(arg);
		if (taker >= 0)
			sayLine(named(kMsgGotItem, taker));
		else
			stop = true;
		break;
	}
	case 21:
	case 22:
	case 23:
	case 24:
		// The level's flags; 23 and 24 for good too
		if (arg >= 0 && arg < 64)
			_levels->changeFlag(*_state, _state->level - 1, arg, (command - 21) % 2, command >= 23);
		break;
	case 25:
	case 26:
	case 27:
	case 28:
		// The person's flags; 27 and 28 kept in the record too
		if (arg >= 0 && arg < 16) {
			const uint16 bit = 1 << arg;
			const bool on = (command - 25) % 2;
			_flags = on ? (_flags | bit) : (_flags & ~bit);
			if (command >= 27)
				setWord(kWordKeptFlags, on ? (word(kWordKeptFlags) | bit) : (word(kWordKeptFlags) & ~bit));
		}
		break;
	case 29:
		stop = levelFlag(arg);
		break;
	case 30:
		stop = !levelFlag(arg);
		break;
	case 31:
	case 32:
		if (arg >= 0 && arg < 16 && (int)((_flags >> arg) & 1) == command - 31)
			call(arg);
		break;
	case 33:
		stop = BlockWalk::partyHas(_party, arg);
		break;
	case 34:
		stop = !BlockWalk::partyHas(_party, arg);
		break;
	case 35:
		stop = (int)_dice.roll(100) > arg;
		break;
	case 36: {
		const Common::String &text = _messages.get(kMsgCost);
		Common::String line;
		for (uint i = 0; i < text.size(); ++i) {
			if (text[i] == '$')
				line += Common::String::format("%d", arg);
			else
				line += text[i];
		}
		scrollLine(line);
		scrollLine(_messages.get(kMsgPayIt));
		break;
	}
	case 37:
		waitKey();
		break;
	default:
		// 0, 8, 16 and 20 (the party shown afresh) do nothing here
		break;
	}

	if (stop && !_frames.empty())
		_frames.pop_back();
}

int BlockMeeting::giveItem(int item) {
	if (_member >= 0 && _member < (int)_party.size() && takeItem(_party.member(_member), item))
		return _member;
	for (uint i = 0; i < _party.size(); ++i) {
		if (_party.member(i).status < kStatusAsleep && takeItem(_party.member(i), item))
			return i;
	}
	return -1;
}

bool BlockMeeting::takeItem(Character &c, int item) {
	int slot = c.itemCount;
	for (int i = c.itemCount - 1; i >= 0; --i) {
		if (c.items[i].id == 0)
			slot = i;
	}
	if (slot >= Character::kMaxItems)
		return false;
	if (slot == c.itemCount)
		++c.itemCount;

	// ROLLER 16
	ItemSlot &place = c.items[slot];
	if (place.armor)
		c.bodyArmor = 0;
	place = ItemSlot();
	place.id = item;
	return true;
}

void BlockMeeting::afterOption() {
	if (_hostile && _dice.roll(4) == 2) {
		if (_dice.roll(2) == 1) {
			sayLine(named(kMsgAttacks, -1));
			fight();
		} else {
			leave(false);
		}
		return;
	}

	if ((word(kWordFlags) & kFlagThief) && _member >= 0 && (_dice.roll(3) == 2 || _hostile))
		stealFrom(_member);
}

BlockMeeting::BlockMeeting(Party &party, const MessageFile &messages, Dice &dice) :
		_party(party), _messages(messages), _dice(dice) {
	memset(_record, 0, sizeof(_record));
}

bool BlockMeeting::meets(const Monster &monster, Dice &dice) {
	enum {
		kPerson = 1 << 0,
		kNamedAsMonster = 1 << 3
	};

	// Global 1848, the people killed, is not kept yet
	if (!(monster.personFlags & kPerson) || monster.person < 0)
		return false;
	return !(monster.personFlags & kNamedAsMonster) || dice.roll(5) != 3;
}

bool BlockMeeting::begin(const ScenarioFile &scenario, BlockLevels &levels, BlockMazeState &state, uint person) {
	_levels = &levels;
	_state = &state;
	_person = person;
	if (!levels.person(scenario, person, _record))
		return false;

	_flags = word(kWordKeptFlags);
	_member = -1;
	_stealChance = 35;
	_goldGiven = 0;
	_counter = 0;
	_outcome = kStay;
	_thenLeave = false;
	_checkAfter = false;
	_frames.clear();
	_pending.clear();
	clearRows();

	// A gang: one of the names, each on the next side
	Common::String text = _messages.get(kMsgName + person);
	_name.clear();
	if (word(kWordFlags) & kFlagGang) {
		int left = _dice.roll(word(6) > 6 ? 3 : 5) + 1;
		uint index = 0;
		int side = kAlignEvil;
		for (;;) {
			--left;
			++index;
			side = (side == kAlignEvil) ? kAlignGood : side + 1;
			const size_t pos = text.findFirstOf('/');
			if (pos == Common::String::npos)
				break;
			_name = Common::String(text.c_str(), pos);
			if (pos + 1 < text.size())
				text = Common::String(text.c_str() + pos + 1);
			if (pos + 1 == text.size() || left == 0)
				break;
		}
		setWord(kWordSide, side);
		if (index < 16)
			_flags |= 1 << index;
	} else {
		_name = text;
	}

	_hostile = false;
	for (uint i = 0; i < _party.size(); ++i) {
		const int alignment = _party.member(i).alignment;
		if ((alignment == kAlignGood && word(kWordSide) == kAlignEvil) ||
				(alignment == kAlignEvil && word(kWordSide) == kAlignGood))
			_hostile = true;
	}

	if (word(6) > 0)
		setPersonGold(personGold() + _dice.roll(word(6) * 1000));
	return true;
}

void BlockMeeting::end() {
	if (_levels)
		_levels->keepPerson(_person, _record);
}

Common::String BlockMeeting::nameLine() const {
	return "1) " + _name;
}

Common::String BlockMeeting::gangLine() const {
	if (!(word(kWordFlags) & kFlagGang))
		return Common::String();
	return "2) " + _messages.get(kMsgMonsterNames + 4 * word(kWordMonster) + 3);
}

void BlockMeeting::greet() {
	if (word(kWordGreeting) > 0)
		sayLines(word(kWordGreeting), true);
}

bool BlockMeeting::needsMember(int option) {
	return option > kOptionFight && option < kOptionLeave;
}

bool BlockMeeting::mayAct(uint member) const {
	return member < _party.size() && _party.member(member).status <= kStatusAfraid;
}

void BlockMeeting::choose(int option, uint member) {
	_member = needsMember(option) ? (int)member : 0;
	_checkAfter = needsMember(option);

	switch (option) {
	case kOptionFight:
		fight();
		break;
	case kOptionTalk:
		// T)ALK, G)IVE, K)ATU, B)ARTER and S)TEAL are not read yet
		sayLine(_messages.get(kMsgNoResponse));
		break;
	case kOptionBarter:
		sayLine(_messages.get(_hostile ? kMsgNotInterested : kMsgNoResponse));
		break;
	case kOptionPool:
		_party.poolGold(member);
		break;
	case kOptionLeave:
		react(kReactionLeave, 0);
		_thenLeave = true;
		break;
	default:
		sayLine(_messages.get(kMsgNoResponse));
		break;
	}
}

bool BlockMeeting::next(Output &out) {
	for (;;) {
		if (!_pending.empty()) {
			out = _pending.front();
			_pending.remove_at(0);
			return true;
		}
		if (_outcome != kStay)
			return false;
		if (!_frames.empty()) {
			runStep();
			continue;
		}
		if (_thenLeave) {
			_thenLeave = false;
			leave(true);
			continue;
		}
		if (_checkAfter) {
			_checkAfter = false;
			afterOption();
			continue;
		}
		return false;
	}
}

} // End of namespace Wizardry
