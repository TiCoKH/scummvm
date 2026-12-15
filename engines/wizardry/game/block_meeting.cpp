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
#include "wizardry/game/items.h"
#include "wizardry/game/monsters.h"
#include "wizardry/game/block_spells.h"
#include "wizardry/game/party.h"
#include "wizardry/game/treasure.h"
#include "wizardry/data/message_data.h"
#include "wizardry/data/scenario_data.h"

namespace Wizardry {

namespace {

enum {
	kMsgIsCharmed = 1121,  // '&' stands for 1273
	kMsgIsNotCharmed = 1122,
	kMsgCharmed = 1273,
	kMsgGotItem = 2102,
	kMsgName = 11000,
	kMsgTriedToSteal = 11100,
	kMsgMakesMove = 11101,
	kMsgPilferFails = 11102,
	kMsgCaught = 11103,
	kMsgStoleItem = 11104,
	kMsgStoleGold = 11105,  // '$' stands for the gold
	kMsgNotInterested = 11110,
	kMsgAttacks = 11113,
	kMsgLeaves = 11114,
	kMsgNoResponse = 11136,
	kMsgNotAnswered = 11137,
	kMsgThankYou = 11123,
	kMsgGiveWhat = 11124,
	kMsgGiveWhich = 11125,
	kMsgGiveGold = 11126,
	kMsgYouHave = 11127,
	kMsgGoldPieces = 11128,
	kMsgCursed = 11129,
	kMsgEquipped = 11168,
	kMsgTooLittleGold = 11115,
	kMsgBadAmount = 642,
	kMsgKeywords = 11140,  // five lists of WORD$code
	kMsgReplies = 11150,   // to the codes 4 to 8
	kMsgNotUnderstood = 11155,
	kMsgStealsItem = 11157,
	kMsgStealsGold = 11158,
	kMsgRunsAway = 11159,
	kMsgCost = 11160,      // '$' stands for the gold
	kMsgPayIt = 11161,
	kMsgHastyExit = 11164,
	kMsgTradeFor = 11108,  // '^' stands for the item
	kMsgDeal = 11109,
	kMsgJustWhatYouNeed = 11116,
	kMsgWhatToOffer = 11117,
	kMsgBuyWhich = 11118,
	kMsgCannotCarry = 11119,
	kMsgSellWhich = 11120,
	kMsgTradeColumn = 11121,
	kMsgTooBad = 11122,
	kMsgBuyOrSell = 11162,
	kMsgNothingToSell = 11163,
	kMsgArticle = 1500,    // AN ^, then A ^
	kMsgYesNo = 2100,
	kMsgWhatAbout = 11165, // '$' stands for the word; then 11166 and 11167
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
	kWordWares = 10,       // the reward the person sells from
	kWordLoot = 11,        // the reward stolen from the person
	kWordWanted = 12,      // the item the person trades for
	kWordTradeFor = 13,    // what it gives for it
	kWordPriceFactor = 15, // percent of the price; a quarter when it buys
	kWordWords = 9,        // messages of what the person makes of words
	kWordReactions = 16,   // eight of kind, value, script
	kWordScripts = 40,     // thirteen of eight steps: command, argument
	kWordKeptFlags = 255
};

// Bits of word 4
enum {
	kFlagGang = 1 << 0,    // the name is one of a list; the gang is named under it
	kFlagBuys = 1 << 2,    // buys anything not equipped
	kFlagCharmable = 1 << 3, // K)ATU may work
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
		takeSide(false);

	// Globals 24, 37 and 39 (the room) for the fight are not modelled
	if (word(kWordFlags) & kFlagGang)
		sayLine(named(kMsgHastyExit, -1));
	_outcome = kFight;
}

void BlockMeeting::takeSide(bool withParty) {
	bool evil = false;
	for (uint i = 0; i < _party.size(); ++i) {
		if (_party.member(i).alignment == kAlignEvil)
			evil = true;
	}
	setWord(kWordSide, evil == withParty ? kAlignEvil : kAlignGood);
}

int BlockMeeting::contest(int thiefLevel, int victimLevel, bool mayWin) {
	const int chance = CLIP(_stealChance + 5 * (thiefLevel - victimLevel), 5, 90);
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

bool BlockMeeting::payPerson(Character &who, int amount) {
	if (who.gold < amount)
		return false;
	who.gold -= amount;
	setPersonGold(personGold() + amount);
	return true;
}

void BlockMeeting::changeFlag(int flag, bool on, bool kept) {
	if (flag < 0 || flag >= 16)
		return;
	const uint16 bit = 1 << flag;
	_flags = on ? (_flags | bit) : (_flags & ~bit);
	if (kept)
		setWord(kWordKeptFlags, on ? (word(kWordKeptFlags) | bit) : (word(kWordKeptFlags) & ~bit));
}

void BlockMeeting::sayCost(int amount) {
	const Common::String &text = _messages.get(kMsgCost);
	Common::String line;
	for (uint i = 0; i < text.size(); ++i) {
		if (text[i] == '$')
			line += Common::String::format("%d", amount);
		else
			line += text[i];
	}
	scrollLine(line);
	scrollLine(_messages.get(kMsgPayIt));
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
		stop = !who || !payPerson(*who, arg);
		if (stop)
			sayLines(kMsgNotEnoughGold, false);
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
		changeFlag(arg, (command - 25) % 2, command >= 27);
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
	case 36:
		sayCost(arg);
		break;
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

void BlockMeeting::steal() {
	Character &c = _party.member(_member);
	sayLine(named(kMsgMakesMove, _member));

	const int level = word(kWordLevel);
	const bool hasLoot = word(kWordLoot) > 0;
	int result;
	if (c.classType == kClassThief || c.classType == kClassNinja)
		result = contest(c.level + c.attributes[kAgility] - 12, level, hasLoot);
	else
		result = contest(c.level, level * 5, hasLoot);

	if (result == 0) {
		sayLine(_messages.get(kMsgPilferFails));
		return;
	}
	if (result == -1) {
		// Caught, and still the theft goes on
		sayLine(named(kMsgCaught, _member));
		sayLine(named(kMsgAttacks, -1));
		fight();
	}

	// ROLLER 41: the first entry of the reward its chance allows, else the last
	const uint loot = word(kWordLoot);
	if (loot < _rewards.size()) {
		const Reward &reward = _rewards[loot];
		int e = 0;
		while (e + 1 < reward.count && (int)_dice.roll(100) > reward.entries[e].chance)
			++e;
		const int16 *v = reward.entries[e].values;

		if (!reward.entries[e].isItem) {
			// ROLLER 43, 19: dice x factor x dice, out of the person's gold
			const int64 gold = (int64)rollDice(v[0], v[1], v[2]) * v[3] * rollDice(v[4], v[5], v[6]);
			c.gold += gold;
			setPersonGold(personGold() > gold ? personGold() - gold : 0);
			const Common::String text = named(kMsgStoleGold, _member);
			Common::String line;
			for (uint i = 0; i < text.size(); ++i) {
				if (text[i] == '$')
					line += Common::String::format("%lld", (long long)gold);
				else
					line += text[i];
			}
			sayLine(line);
		} else {
			// ROLLER 39: an item from a range, further along it now and then
			int steps = 0;
			while ((int)_dice.roll(100) <= v[4] && steps < v[2])
				++steps;
			int item = v[0] + v[1] * steps;
			if (v[3] > 0)
				item += _dice.roll(v[3]);
			item = MIN<int>(item, _items.size() - 1);
			if (takeItem(c, item))
				sayLine(named(kMsgStoleItem, _member));
			else
				sayLine(_messages.get(kMsgPilferFails));
		}
	}

	_stealChance -= _dice.roll(10) + 2 * level;
}

int BlockMeeting::rollDice(int count, int sides, int bonus) {
	int result = bonus;
	for (int i = 0; i < count; ++i) {
		if (sides > 0)
			result += _dice.roll(sides) + 1;
	}
	return result;
}

void BlockMeeting::katu() {
	enum {
		kKatuLevel = 2
	};

	Character &c = _party.member(_member);
	if (!c.knowsSpellWizardry5(BlockSpells::kKatu) || c.priestSlots[kKatuLevel - 1] <= 0)
		return;
	--c.priestSlots[kKatuLevel - 1];

	// The spell's sound (unit write 3 to the unit of global 18) is not modelled
	const bool charmed = (int)_dice.roll(100) < 50 + 5 * (c.level - word(kWordLevel)) &&
		(word(kWordFlags) & kFlagCharmable);
	if (charmed)
		_hostile = false;

	const Common::String text = named(charmed ? kMsgIsCharmed : kMsgIsNotCharmed, -1);
	Common::String line;
	for (uint i = 0; i < text.size(); ++i) {
		if (text[i] == '&')
			line += _messages.get(kMsgCharmed);
		else
			line += text[i];
	}
	sayLine(line);
}

Common::String BlockMeeting::fillIn(const Common::String &text, char mark, const Common::String &with) {
	Common::String result;
	for (uint i = 0; i < text.size(); ++i) {
		if (text[i] == mark)
			result += with;
		else
			result += text[i];
	}
	return result;
}

void BlockMeeting::putItem(Character &c, uint slot, int item) {
	ItemSlot &place = c.items[slot];
	if (place.armor)
		c.bodyArmor = 0;
	place = ItemSlot();
	place.id = item;
}

int BlockMeeting::keyword(const Common::String &said) const {
	const Common::String key = "/" + said + "$";
	for (uint i = 0; i < 5; ++i) {
		const Common::String list = "/" + _messages.get(kMsgKeywords + i);
		const size_t at = list.find(key.c_str());
		if (at != Common::String::npos && at + key.size() < list.size())
			return list[at + key.size()] - 'A';
	}
	return -1;
}

bool BlockMeeting::personWord(const Common::String &said) {
	// Entries are the question asked, the word, '$' and the code
	const Common::String key = Common::String::format("%d", _counter) + said + "$";
	if (word(kWordWords) <= 0)
		return false;

	for (uint id = word(kWordWords); _messages.contains(id); ++id) {
		const Common::String &list = _messages.get(id);
		const size_t at = list.find(key.c_str());
		if (at == Common::String::npos)
			continue;

		Common::String entry(list.c_str() + at + 1);
		const size_t slash = entry.findFirstOf('/');
		if (slash != Common::String::npos)
			entry = Common::String(entry.c_str(), slash);
		const size_t dollar = entry.findFirstOf('$');
		const int code = dollar + 1 < entry.size() ? entry[dollar + 1] - 'A' : -1;

		if (code >= 0 && code < kScripts) {
			call(code);
		} else if (code == 23) {
			const Common::String &text = _messages.get(kMsgWhatAbout);
			Common::String line;
			for (uint i = 0; i < text.size(); ++i) {
				if (text[i] == '$')
					line += Common::String(entry.c_str(), dollar);
				else
					line += text[i];
			}
			scrollLine(line);
		} else if (code == 24 || code == 25) {
			scrollLine(_messages.get(kMsgWhatAbout + code - 23));
		}
		return true;
	}
	return false;
}

void BlockMeeting::giveWhat(uint16 key) {
	if (key == '\r') {
		_ask = kAskNone;
	} else if (key == 'G') {
		const Character &c = _party.member(_member);
		clearRows();
		_rows[1] = " " + _messages.get(kMsgYouHave) + Common::String::format("%12lld", (long long)c.gold) +
			_messages.get(kMsgGoldPieces);
		_rows[2] = " " + _messages.get(kMsgGiveGold);
		_ask = kAskGold;
	} else if (key == 'I') {
		const Character &c = _party.member(_member);
		clearRows();
		_listed.clear();
		for (int i = 0; i < c.itemCount; ++i) {
			if (c.items[i].id > 0)
				_listed.push_back(i);
		}
		_ask = _listed.empty() ? kAskNone : kAskItem;
	}
}

void BlockMeeting::giveItemAt(uint number) {
	_ask = kAskNone;
	if (number < 1 || number > _listed.size())
		return;

	Character &c = _party.member(_member);
	ItemSlot &slot = c.items[_listed[number - 1]];
	if (slot.cursed) {
		sayLine(_messages.get(kMsgCursed));
		return;
	}
	if (slot.equipped) {
		sayLine(_messages.get(kMsgEquipped));
		return;
	}

	const int item = slot.id;
	putItem(c, _listed[number - 1], 0);
	sayLine(_messages.get(kMsgThankYou));

	react(kReactionItem, item);
	if ((int)_dice.roll(word(kWordLevel) + 1) < 2)
		takeSide(true);
}

void BlockMeeting::rollWares() {
	enum {
		kMostWares = 9
	};

	_wares.clear();
	const int loot = word(kWordWares);
	if (loot <= 0 || loot >= (int)_rewards.size())
		return;

	// The original also looks at an entry before the first
	const Reward &reward = _rewards[loot];
	for (int e = 0; e < reward.count && _wares.size() < kMostWares; ++e) {
		const Reward::Entry &entry = reward.entries[e];
		if (entry.isItem != 1 || (int)_dice.roll(100) >= entry.chance)
			continue;

		// ROLLER 39
		const int16 *v = entry.values;
		int steps = 0;
		while ((int)_dice.roll(100) <= v[4] && steps < v[2])
			++steps;
		int item = v[0] + v[1] * steps;
		if (v[3] > 0)
			item += _dice.roll(v[3]);
		_wares.push_back(MIN<int>(item, _items.size() - 1));
	}
}

int64 BlockMeeting::price(int item, int factor) const {
	if (item < 0 || item >= (int)_items.size())
		return 0;
	const Item &it = _items[item];
	// A party's only one is not bought from it
	if (factor == _priceFactor / 4 && it.onePerParty)
		return 0;
	const int64 value = it.price * factor / 100;
	return MIN(value, personGold());
}

void BlockMeeting::barter(uint16 key) {
	if (key == '\r') {
		_ask = kAskNone;
		return;
	}
	if (key != 'B' && key != 'S')
		return;

	clearRows();
	_ask = kAskNone;
	if (key == 'B') {
		if (_wares.empty()) {
			sayLine(_messages.get(kMsgNothingToSell));
			return;
		}
		sayLine(_messages.get(kMsgJustWhatYouNeed));
		_ask = kAskBuy;
		return;
	}

	const Character &c = _party.member(_member);
	bool offers = false;
	for (int i = 0; i < c.itemCount; ++i) {
		if (!c.items[i].equipped)
			offers = true;
	}
	const bool buys = (word(kWordFlags) & kFlagBuys) || (_wanted > 0 && BlockWalk::partyHas(_party, _wanted));
	if (!offers || c.itemCount <= 0 || !buys) {
		sayLine(_messages.get(kMsgNotInterested));
		return;
	}
	sayLine(_messages.get(kMsgWhatToOffer));
	if (listSellable())
		_ask = kAskSell;
}

bool BlockMeeting::listSellable() {
	const Character &c = _party.member(_member);
	_listed.clear();
	for (int i = 0; i < c.itemCount; ++i) {
		if (!c.items[i].equipped && c.items[i].id > 0)
			_listed.push_back(i);
	}
	return !_listed.empty();
}

void BlockMeeting::buy(uint number) {
	Character &c = _party.member(_member);
	const int item = _wares[number - 1];
	const int64 cost = price(item, _priceFactor);
	if (cost > c.gold) {
		sayLine(_messages.get(kMsgTooLittleGold));
		return;
	}
	if (!takeItem(c, item)) {
		sayLine(_messages.get(kMsgCannotCarry));
		return;
	}

	// ROLLER 20
	c.gold -= cost;
	setPersonGold(personGold() + cost);
	sayLine(_messages.get(kMsgDeal));
	if (item == _tradeFor) {
		_wanted = 0;
		_tradeFor = 0;
	}
	_wares.remove_at(number - 1);
	react(kReactionBought, item);
}

void BlockMeeting::sell(uint number) {
	Character &c = _party.member(_member);
	const uint slot = _listed[number - 1];
	const int item = c.items[slot].id;
	if (c.items[slot].cursed) {
		sayLine(_messages.get(kMsgCursed));
		return;
	}
	if (item == _wanted) {
		_tradeSlot = slot;
		_ask = kAskTrade;
		return;
	}

	// ROLLER 19
	const int64 value = price(item, _priceFactor / 4);
	c.gold += value;
	setPersonGold(personGold() > value ? personGold() - value : 0);
	putItem(c, slot, 0);
	sayLine(_messages.get(kMsgDeal));
	react(kReactionSold, item);
}

void BlockMeeting::trade(bool yes) {
	if (!yes) {
		sayLine(_messages.get(kMsgTooBad));
		return;
	}
	Character &c = _party.member(_member);
	const int item = c.items[_tradeSlot].id;
	putItem(c, _tradeSlot, _tradeFor);
	_wanted = 0;
	_tradeFor = 0;
	sayLine(_messages.get(kMsgDeal));
	react(kReactionTraded, item);
}

BlockMeeting::BlockMeeting(Party &party, const MessageData &messages, const RewardList &rewards,
		const ItemList &items, Dice &dice) :
		_party(party), _messages(messages), _rewards(rewards), _items(items), _dice(dice) {
	memset(_record, 0, sizeof(_record));
}

bool BlockMeeting::meets(const Monster &monster, Dice &dice) {
	enum {
		kPerson = 1 << 0,
		kNamedAsMonster = 1 << 3
	};

	if (!(monster.personFlags & kPerson) || monster.person < 0)
		return false;
	return !(monster.personFlags & kNamedAsMonster) || dice.roll(5) != 3;
}

bool BlockMeeting::begin(const ScenarioData &scenario, BlockLevels &levels, BlockMazeState &state, uint person) {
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
		// One of the first five names; deeper than level 6 (global 9), of three
		int left = _dice.roll(state.level > 6 ? 3 : 5) + 1;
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

	rollWares();
	_priceFactor = word(kWordPriceFactor);
	_wanted = word(kWordWanted);
	_tradeFor = word(kWordTradeFor);

	// ROLLER 1: rand % (global 9 x 1000) more gold, the deeper the richer
	if (state.level > 0)
		setPersonGold(personGold() + _dice.roll(state.level * 1000));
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
	case kOptionSteal:
		steal();
		break;
	case kOptionKatu:
		katu();
		break;
	case kOptionTalk:
		if (_hostile) {
			sayLine(_messages.get(kMsgNoResponse));
		} else {
			_ask = kAskTalk;
			_counter = 0;
			clearRows();
		}
		break;
	case kOptionGive:
		clearRows();
		_rows[1] = _messages.get(kMsgGiveWhat);
		_ask = kAskGive;
		break;
	case kOptionBarter:
		if (_hostile) {
			sayLine(_messages.get(kMsgNotInterested));
		} else {
			clearRows();
			_rows[1] = _messages.get(kMsgBuyOrSell);
			_ask = kAskBarter;
		}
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
		if (_ask != kAskNone)
			return false;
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

void BlockMeeting::promptTalk() {
	scrollLine("(" + _party.member(_member).name + "): ");
}

uint BlockMeeting::talkLength() const {
	const uint name = _party.member(_member).name.size();
	return name < 32 ? 32 - name : 0;
}

void BlockMeeting::talk(const Common::String &typed) {
	enum {
		kCodeBye = 0,
		kCodeHi = 1,
		kCodeThank = 4,
		kCodeHelp = 7
	};

	_rows[kRows - 1] += typed;
	Common::String line;
	for (uint i = 0; i < typed.size(); ++i)
		line += (typed[i] == '-' || (typed[i] >= 'A' && typed[i] <= 'Z')) ? typed[i] : ' ';
	line.trim();
	if (line.empty()) {
		_ask = kAskNone;
		return;
	}

	// ROLLER 34: word after word, until one is answered
	while (!line.empty()) {
		Common::String said;
		const size_t space = line.findFirstOf(' ');
		if (space == Common::String::npos) {
			said = line;
			line.clear();
		} else {
			said = Common::String(line.c_str(), space);
			line = Common::String(line.c_str() + space + 1);
		}
		said.trim();
		if (said.empty())
			continue;

		const int code = keyword(said);
		if (code == kCodeBye) {
			_ask = kAskNone;
			return;
		}
		if (code == kCodeHi || code == kCodeHelp)
			_counter = 0;
		if (code >= kCodeThank) {
			scrollLine(_messages.get(kMsgReplies + code - kCodeThank));
			return;
		}
		if (personWord(said))
			return;
	}

	if (_counter == 0)
		scrollLine(_messages.get(kMsgNotUnderstood + _dice.roll(2)));
	else
		scrollLine(_messages.get(kMsgNotAnswered));
}

void BlockMeeting::giveGold(const Common::String &typed) {
	enum {
		kMostDigits = 12,
		kMostValue = 32767
	};

	_ask = kAskNone;
	clearRows();
	if (typed.empty() || typed == "0")
		return;

	int64 amount = 0;
	for (uint i = 0; i < typed.size(); ++i) {
		if (!Common::isDigit(typed[i]) || i >= kMostDigits) {
			sayLine(_messages.get(kMsgBadAmount));
			return;
		}
		amount = amount * 10 + (typed[i] - '0');
	}

	Character &c = _party.member(_member);
	if (c.gold < amount) {
		sayLine(_messages.get(kMsgTooLittleGold));
		return;
	}
	// ROLLER 20
	c.gold -= amount;
	setPersonGold(personGold() + amount);
	sayLine(_messages.get(kMsgThankYou));

	const int value = amount > kMostValue ? (int)kMostValue : (int)amount;
	react(kReactionGold, value);
	// The original divides by 0 below 100 gold; nothing comes of it here
	if (value >= 100 && (int)_dice.roll(value / 100) > word(kWordLevel))
		takeSide(true);
}

void BlockMeeting::key(uint16 ascii) {
	switch (_ask) {
	case kAskGive:
		giveWhat(ascii);
		break;
	case kAskBarter:
		barter(ascii);
		break;
	case kAskTrade:
		// ROLLER 47: only Y and N count
		if (ascii == 'Y' || ascii == 'N') {
			_ask = kAskNone;
			trade(ascii == 'Y');
			if (listSellable())
				_ask = kAskSell;
		}
		break;
	default:
		break;
	}
}

void BlockMeeting::pick(uint number) {
	switch (_ask) {
	case kAskItem:
		giveItemAt(number);
		break;
	case kAskBuy:
		_ask = kAskNone;
		if (number < 1 || number > _wares.size())
			break;
		buy(number);
		if (!_wares.empty())
			_ask = kAskBuy;
		break;
	case kAskSell:
		_ask = kAskNone;
		if (number < 1 || number > _listed.size())
			break;
		sell(number);
		if (_ask != kAskTrade && listSellable())
			_ask = kAskSell;
		break;
	default:
		break;
	}
}

Common::Array<Common::String> BlockMeeting::listLines() const {
	enum {
		kPriceColumn = 19
	};

	Common::Array<Common::String> lines;
	if (_ask == kAskBuy) {
		// ROLLER 51: the name as not identified
		for (uint i = 0; i < _wares.size(); ++i) {
			Common::String line = Common::String::format("%u) ", i + 1) +
				_messages.get(ItemList::nameMessage(_wares[i], false));
			while (line.size() < kPriceColumn)
				line += ' ';
			lines.push_back(line + Common::String::format("%12lld", (long long)price(_wares[i], _priceFactor)));
		}
		return lines;
	}

	const Character &c = _party.member(_member);
	for (uint i = 0; i < _listed.size(); ++i) {
		const ItemSlot &slot = c.items[_listed[i]];
		// ROLLER 48
		char mark = ' ';
		if (slot.cursed)
			mark = '-';
		else if (slot.equipped)
			mark = '*';
		else if (!slot.identified)
			mark = '?';
		Common::String line = Common::String::format("%u)%c", i + 1, mark) +
			_messages.get(ItemList::nameMessage(slot.id, slot.identified));
		if (_ask == kAskSell || _ask == kAskTrade) {
			while (line.size() < kPriceColumn)
				line += ' ';
			if (slot.id == _wanted)
				line += _messages.get(kMsgTradeColumn);
			else
				line += Common::String::format("%12lld", (long long)price(slot.id, _priceFactor / 4));
		}
		lines.push_back(line);
	}
	return lines;
}

uint BlockMeeting::listCount() const {
	return _ask == kAskBuy ? _wares.size() : _listed.size();
}

Common::String BlockMeeting::listQuestion() const {
	switch (_ask) {
	case kAskBuy:
		return _messages.get(kMsgBuyWhich);
	case kAskSell:
		return _messages.get(kMsgSellWhich);
	case kAskTrade: {
		// WIZARDRY 32: AN before a vowel
		const Common::String &name = _messages.get(ItemList::nameMessage(_tradeFor, false));
		const bool vowel = !name.empty() && strchr("AEIOU", name[0]);
		const Common::String item = fillIn(_messages.get(vowel ? kMsgArticle : kMsgArticle + 1), '^', name);
		return fillIn(_messages.get(kMsgTradeFor), '^', item) + _messages.get(kMsgYesNo);
	}
	default:
		return _messages.get(kMsgGiveWhich);
	}
}

} // End of namespace Wizardry
