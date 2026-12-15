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


#include "wizardry/game/block_chest.h"
#include "wizardry/game/block_walk.h"
#include "wizardry/game/inn.h"

namespace Wizardry {

enum {
	kMsgOops = 814,
	kMsgNotTrapped = 815,
	kMsgAlreadyLooked = 817,
	kMsgDisarmed = 819,
	kMsgNotDisarmed = 820,
	kMsgTriggered = 821,
	kMsgTrapName = 850,
	kMsgIsWord = 1102,         // "^ IS &"
	kMsgPoisoned = 1103,
	kMsgStoned = 1105,
	kMsgSlept = 1271,
	kMsgParalyzed = 1280,
	kMsgStonedToo = 1281,
	kMsgMagicDrained = 3000,
	kMsgFried = 3001,
	kMsgSquashed = 3002,
	kMsgIsDead = 3003,
	kMsgAstralWizard = 3004,
	kMsgAstralDemon = 3005,
	kMsgFeelsDifferent = 3006,
	kMsgLostSomething = 3007,
	kMsgItemsGlowing = 3008,
	kSpellCalfo = 38,
	kBlocks = 16
};

BlockChest::BlockChest(Party &party, const MessageData &messages, Dice &dice) :
		_party(party), _messages(messages), _dice(dice) {
	memset(_inspected, 0, sizeof(_inspected));
}

void BlockChest::begin(uint16 traps, BlockMazeState &maze) {
	_maze = &maze;
	_trap = kTrapless;
	memset(_inspected, 0, sizeof(_inspected));
	_alarm = false;
	_teleport = false;
	_ashes = false;

	// Bit 0 lets the upper levels have no trap now and then
	if (!traps || ((int)_dice.roll(18) > 11 + maze.level && (traps & 1)))
		return;
	for (int steps = _dice.roll(100) + 1; steps > 0; --steps) {
		do
			_trap = _trap < kTrapCount - 1 ? _trap + 1 : 0;
		while (!(traps & (1 << _trap)));
	}
}

Common::String BlockChest::trapName(int trap) const {
	return _messages.get(kMsgTrapName + trap);
}

bool BlockChest::mayAct(uint member) const {
	return member < _party.size() && _party.member(member).status == kStatusOk;
}

BlockChest::Result BlockChest::open(uint member, Common::Array<Common::String> &lines) {
	if (!mayAct(member))
		return kAgain;
	if (_trap == kTrapless || (int)_dice.roll(1000) < _party.member(member).level)
		return kTreasure;
	return setOff(member, lines);
}

BlockChest::Result BlockChest::inspect(uint member, Common::Array<Common::String> &lines) {
	_told.clear();
	if (!mayAct(member))
		return kAgain;
	if (_inspected[member]) {
		lines.push_back(_messages.get(kMsgAlreadyLooked));
		return kAgain;
	}
	_inspected[member] = true;

	const Character &c = _party.member(member);
	int chance = c.attributes[kAgility];
	if (c.classType == kClassThief)
		chance *= 6;
	else if (c.classType == kClassNinja)
		chance *= 4;
	chance = MIN(chance, 95);

	if ((int)_dice.roll(100) < chance)
		tellName(true, lines);
	else if ((int)_dice.roll(20) > c.attributes[kAgility])
		return setOff(member, lines);
	else
		tellName(false, lines);
	return kAgain;
}

BlockChest::Result BlockChest::calfo(uint member, Common::Array<Common::String> &lines) {
	_told.clear();
	if (!mayAct(member))
		return kAgain;
	Character &c = _party.member(member);
	if (!c.knowsSpellWizardry5(kSpellCalfo) || c.priestSlots[1] == 0)
		return kAgain;

	--c.priestSlots[1];
	tellName(_dice.roll(100) < 95, lines);
	return kAgain;
}

BlockChest::Result BlockChest::disarm(uint member, const Common::String &typed, Common::Array<Common::String> &lines) {
	if (!mayAct(member))
		return kAgain;
	if (typed != trapName(_trap))
		return setOff(member, lines);

	const Character &c = _party.member(member);
	const bool skilled = c.classType == kClassThief || c.classType == kClassNinja;
	if ((int)_dice.roll(100) < c.level - _maze->level + (skilled ? 60 : 0)) {
		lines.push_back(_messages.get(kMsgDisarmed));
		return kTreasure;
	}
	if ((int)_dice.roll(20) + (skilled ? 0 : 5) < c.attributes[kAgility]) {
		lines.push_back(_messages.get(kMsgNotDisarmed));
		return kAgain;
	}
	lines.push_back(_messages.get(kMsgTriggered));
	return setOff(member, lines);
}

bool BlockChest::teleported(uint &block, int &x, int &y) const {
	block = _block;
	x = _x;
	y = _y;
	return _teleport;
}

void BlockChest::tellName(bool right, Common::Array<Common::String> &lines) {
	// A wrong one is any of the sixteen, even the right one
	_told = trapName(right ? _trap : (int)_dice.roll(50) % kTrapCount);
	lines.push_back(_told);
}

BlockChest::Result BlockChest::setOff(uint member, Common::Array<Common::String> &lines) {
	const int level = _maze->level;

	if (_trap != kTrapless) {
		lines.push_back(_messages.get(kMsgOops));
		lines.push_back(trapName(_trap));
	} else {
		lines.push_back(_messages.get(kMsgNotTrapped));
	}

	switch (_trap) {
	case kJaxSling:
		damage(member, level, 8, lines);
		break;

	case kVaporCoil:
		for (uint i = 0; i < _party.size(); ++i) {
			if (_party.member(i).status < kStatusDead && affected(i, 3)) {
				_party.member(i).poison = level;
				afflict(i, kMsgPoisoned, -1, lines);
			}
		}
		break;

	case kRainbowRay:
		rainbowRay(lines);
		break;

	case kDaemonEye:
		for (uint i = 0; i < _party.size(); ++i) {
			if (affected(i, 3))
				afflict(i, kMsgStoned, kStatusStoned, lines);
		}
		break;

	case kSirens:
		_alarm = true;
		return kNoTreasure;

	case kPsionics: {
		const int victim = anyoneAlive();
		if (victim >= 0)
			psionics(victim, lines);
		break;
	}

	case kMagnetics: {
		const int victim = anyoneAlive();
		if (victim >= 0)
			magnetics(victim, lines);
		break;
	}

	case kLapisSpine:
		poison(member, lines);
		break;

	case kTeleporter:
		_block = _dice.roll(kBlocks);
		_x = _dice.roll(7) + 1;
		_y = _dice.roll(7) + 1;
		_maze->facing = _dice.roll(4);
		_teleport = true;
		break;

	case kAstralCube: {
		const int victim = anyoneAlive();
		if (victim < 0)
			break;
		if (astralDemon(victim)) {
			say(victim, kMsgAstralDemon, lines);
			say(victim, kMsgFeelsDifferent, lines);
		} else {
			say(victim, kMsgAstralWizard, lines);
			damage(victim, level * 2, 8, lines);
		}
		break;
	}

	case kPowderKeg:
		for (uint i = 0; i < _party.size(); ++i) {
			if (_party.member(i).status < kStatusDead && affected(i, 4))
				damage(i, level, 16, lines);
		}
		break;

	case kFigbyFist:
		kill(member, kMsgSquashed, lines);
		break;

	case kDragonsAsp:
		for (uint i = 0; i < _party.size(); ++i) {
			if (affected(i, 0))
				afflict(i, kMsgParalyzed, kStatusParalysed, lines);
		}
		break;

	case kElectricBolt:
		for (uint bolt = 0; bolt < 2; ++bolt) {
			const int victim = anyoneAlive();
			_ashes = true;
			if (victim >= 0 && affected(victim, 2))
				kill(victim, kMsgFried, lines);
		}
		break;

	case kMagicDrain:
		for (uint i = 0; i < _party.size(); ++i) {
			Character &c = _party.member(i);
			if (c.status >= kStatusDead || !affected(i, 4))
				continue;
			say(i, kMsgMagicDrained, lines);
			for (uint l = 0; l < ARRAYSIZE(c.mageSlots); ++l) {
				c.mageSlots[l] = _dice.roll(c.mageSlots[l] + 1);
				c.priestSlots[l] = _dice.roll(c.priestSlots[l] + 1);
			}
		}
		break;

	default:
		break;
	}

	return down() ? kNoTreasure : kTreasure;
}

bool BlockChest::affected(uint member, uint save) {
	return (int)_dice.roll(20) < _party.member(member).savingThrows[save];
}

int BlockChest::anyoneAlive() {
	if (down())
		return -1;
	for (;;) {
		const uint member = _dice.roll(_party.size());
		if (_party.member(member).status < kStatusDead)
			return member;
	}
}

bool BlockChest::down() const {
	for (uint i = 0; i < _party.size(); ++i) {
		if (_party.member(i).status < kStatusDead)
			return false;
	}
	return true;
}

void BlockChest::say(uint member, uint message, Common::Array<Common::String> &lines) {
	lines.push_back(substCaret(_messages.get(message), _party.member(member).name));
}

void BlockChest::kill(uint member, uint message, Common::Array<Common::String> &lines) {
	Character &c = _party.member(member);
	c.hp = 0;
	c.status = _ashes ? kStatusAshes : kStatusDead;
	++c.deaths;
	say(member, message, lines);
}

void BlockChest::damage(uint member, int count, int sides, Common::Array<Common::String> &lines) {
	sides = MAX(sides, 1);
	int amount = 0;
	for (int i = 0; i < count; ++i)
		amount += _dice.roll(sides) + 1;

	Character &c = _party.member(member);
	c.hp -= amount;
	if (c.hp < 1)
		kill(member, kMsgIsDead, lines);
}

void BlockChest::afflict(uint member, uint word, int status, Common::Array<Common::String> &lines) {
	Character &c = _party.member(member);
	if (status >= 0) {
		if (c.status >= status)
			return;
		c.status = status;
	}

	Common::String line = substCaret(_messages.get(kMsgIsWord), c.name);
	const size_t pos = line.findFirstOf('&');
	if (pos != Common::String::npos)
		line = line.substr(0, pos) + _messages.get(word) + line.substr(pos + 1);
	lines.push_back(line);
}

void BlockChest::poison(uint member, Common::Array<Common::String> &lines) {
	_party.member(member).poison += _maze->level;
	afflict(member, kMsgPoisoned, -1, lines);
}

void BlockChest::rainbowRay(Common::Array<Common::String> &lines) {
	for (uint i = 0; i < _party.size(); ++i) {
		if (_party.member(i).status >= kStatusDead || !affected(i, 2))
			continue;
		switch (_dice.roll(7)) {
		case 1:
			afflict(i, kMsgSlept, kStatusAsleep, lines);
			break;
		case 2:
			afflict(i, kMsgParalyzed, kStatusParalysed, lines);
			break;
		case 3:
			afflict(i, kMsgStonedToo, kStatusStoned, lines);
			break;
		case 4:
			damage(i, _maze->level, 8, lines);
			break;
		case 5:
			kill(i, kMsgIsDead, lines);
			break;
		case 6:
			poison(i, lines);
			break;
		default:
			break;
		}
	}
}

void BlockChest::psionics(uint member, Common::Array<Common::String> &lines) {
	// The attribute of the class
	static const int kAttributeOf[8] = {
		kStrength, kIQ, kPiety, kAgility, kIQ, kStrength, kVitality, kAgility
	};

	// The original reads REWARDS 50's member, not this one, for the throw
	Character &c = _party.member(member);
	const int attribute = kAttributeOf[CLIP<int>(c.classType, 0, 7)];
	if (affected(member, 4) && c.attributes[attribute] > 3)
		--c.attributes[attribute];
	say(member, kMsgFeelsDifferent, lines);
}

void BlockChest::magnetics(uint member, Common::Array<Common::String> &lines) {
	Character &c = _party.member(member);
	if (c.itemCount == 0)
		return;

	// What is not equipped may become item 0
	say(member, kMsgItemsGlowing, lines);
	bool lost = false;
	for (int i = 0; i < c.itemCount; ++i) {
		ItemSlot &slot = c.items[i];
		if (slot.equipped || _dice.roll(2) != 1)
			continue;
		slot.id = 0;
		slot.cursed = false;
		slot.identified = false;
		slot.armor = false;
		lost = true;
	}
	if (lost)
		say(member, kMsgLostSomething, lines);
}

bool BlockChest::astralDemon(uint member) {
	Character &c = _party.member(member);
	bool taken = false;

	const int attribute = _dice.roll(6);
	if (affected(member, 2) && _dice.roll(3) == 2 && c.attributes[attribute] > 3) {
		taken = true;
		--c.attributes[attribute];
	}
	if (affected(member, 3) && _dice.roll(3) == 2) {
		taken = true;
		c.age += 52;
	}
	if (affected(member, 4) && _dice.roll(3) == 2) {
		taken = true;
		c.hpMax = MAX<int>(1, c.hpMax - (int)_dice.roll(4) - 1);
		if (c.hp > c.hpMax)
			c.hp = c.hpMax;
	}
	return taken;
}

} // End of namespace Wizardry
