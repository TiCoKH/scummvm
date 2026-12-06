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

#include "common/endian.h"
#include "wizardry/game/inn.h"

namespace Wizardry {

enum {
	kMsgLearnedSpells = 428,
	kMsgDiedOfOldAge = 429,
	kMsgYouLost = 430,
	kMsgYouGained = 431,
	kMsgNextLevel = 432,
	kMsgYouNeed = 433,
	kMsgMore = 434,
	kMsgToMakeLevel = 435,
	kMsgGainedHitPoints = 442,
	kMsgBirthday = 444,
	kMsgGainedOneHitPoint = 445,   // Wizardry V
	kMsgAttributeNames = 10020
};

const Inn::Room Inn::ROOMS[kRoomCount] = {
	{ 0, 0 }, { 1, 10 }, { 3, 50 }, { 7, 200 }, { 10, 500 }
};

// First and last spell of each spell level
static const byte MAGE_SPELLS[7][2] = {
	{ 1, 4 }, { 5, 6 }, { 7, 8 }, { 9, 11 }, { 12, 14 }, { 15, 18 }, { 19, 21 }
};
static const byte PRIEST_SPELLS[7][2] = {
	{ 22, 26 }, { 27, 30 }, { 31, 34 }, { 35, 38 }, { 39, 44 }, { 45, 48 }, { 49, 50 }
};
// Wizardry V (CASTLE 61, 62)
static const byte MAGE_SPELLS_5[7][2] = {
	{ 1, 4 }, { 5, 9 }, { 10, 13 }, { 14, 17 }, { 18, 22 }, { 23, 26 }, { 27, 31 }
};
static const byte PRIEST_SPELLS_5[7][2] = {
	{ 32, 36 }, { 37, 40 }, { 41, 45 }, { 46, 50 }, { 51, 55 }, { 56, 59 }, { 60, 63 }
};

Common::String substCaret(const Common::String &message, const Common::String &text) {
	const size_t pos = message.findFirstOf('^');
	if (pos == Common::String::npos)
		return message;

	return message.substr(0, pos) + text + message.substr(pos + 1);
}

bool Inn::canRest(const Character &c, const Room &room) {
	return c.gold >= room.cost && c.hp < c.hpMax;
}

bool Inn::restOneWeek(Character &c, const Room &room, bool ages) {
	if (ages)
		++c.age;
	c.hp = MIN<int>(c.hp + room.heal, c.hpMax);
	c.gold = MAX<int64>(c.gold - room.cost, 0);

	// Age is counted in weeks
	return ages && c.age % 52 == 1;
}

int64 Inn::experienceForLevel(int classType, int level) const {
	// Record type 7 has thirteen numbers for each class, each of three
	// words of four decimal digits. Numbers 1 to 12 are the experience
	// for levels 2 to 13; number 0 is what each further level costs.
	const byte *table = _scenario.record(kRecordExperience, 0);
	if (!table || classType < 0 || classType > kClassNinja || level <= 1)
		return 0;
	table += classType * 13 * 6;

	const int index = MIN(level - 1, 12);
	const byte *entry = table + index * 6;
	int64 needed = READ_LE_UINT16(entry) + READ_LE_UINT16(entry + 2) * (int64)10000 +
		READ_LE_UINT16(entry + 4) * (int64)100000000;

	if (level - 1 > 12) {
		const int64 step = READ_LE_UINT16(table) + READ_LE_UINT16(table + 2) * (int64)10000 +
			READ_LE_UINT16(table + 4) * (int64)100000000;
		needed += step * (level - 1 - 12);
	}

	return needed;
}

void Inn::checkLevel(Character &c, bool birthday, Common::Array<Common::String> &lines) {
	// Japanese Wizardry I has neither this line nor the one of the hit
	// points gained, nor the messages for them
	if (birthday && _messages.contains(kMsgBirthday))
		lines.push_back(_messages.get(kMsgBirthday));

	const int64 needed = experienceForNextLevel(c);
	if (needed <= c.experience) {
		gainLevel(c, lines);
	} else {
		lines.push_back(_messages.get(kMsgYouNeed) +
			Common::String::format("%lld", (long long)(needed - c.experience)) +
			_messages.get(kMsgMore));
		lines.push_back(_messages.get(kMsgToMakeLevel));
	}

	// Resting brings all spells back, unless the stay ended badly
	if (c.status == kStatusOk)
		setSlots(c);
}

void Inn::gainLevel(Character &c, Common::Array<Common::String> &lines) {
	lines.push_back(_messages.get(kMsgNextLevel));

	++c.level;
	c.maxLevel = MAX(c.maxLevel, c.level);

	setSlots(c);
	learnSpells(c, lines);
	if (!(_wizardry5 ? changeAttributesWizardry5(c, lines) : changeAttributes(c, lines)))
		return;   // died of old age

	// Hit points are rolled afresh for all levels; at least one is gained
	int hp = 0;
	for (int i = 0; i < c.level; ++i)
		hp += rollHitDie(c);
	if (c.classType == kClassSamurai)
		hp += rollHitDie(c);
	if (hp <= c.hpMax)
		hp = c.hpMax + 1;

	if (_wizardry5 && hp - c.hpMax == 1)
		lines.push_back(_messages.get(kMsgGainedOneHitPoint));
	else if (_messages.contains(kMsgGainedHitPoints))
		lines.push_back(substCaret(_messages.get(kMsgGainedHitPoints),
			Common::String::format("%d", hp - c.hpMax)));
	c.hp += hp - c.hpMax;
	c.hpMax = hp;
}

int Inn::rollHitDie(const Character &c) {
	int die;

	if (_wizardry5) {
		// CASTLE 65
		switch (c.classType) {
		case kClassFighter:
		case kClassLord:
			die = _dice.roll(7) + 4;
			break;
		case kClassMage:
			die = _dice.roll(3) + 2;
			break;
		case kClassPriest:
		case kClassSamurai:
			die = _dice.roll(6) + 3;
			break;
		default:
			die = _dice.roll(4) + 3;
			break;
		}
	} else {
		switch (c.classType) {
		case kClassFighter:
		case kClassLord:
			die = _dice.roll(10) + 1;
			break;
		case kClassMage:
			die = _dice.roll(4) + 1;
			break;
		case kClassPriest:
		case kClassSamurai:
			die = _dice.roll(8) + 1;
			break;
		default:
			die = _dice.roll(6) + 1;
			break;
		}
	}

	switch (c.attributes[kVitality]) {
	case 3:
		die -= 2;
		break;
	case 4:
	case 5:
		die -= 1;
		break;
	case 16:
		die += 1;
		break;
	case 17:
		die += 2;
		break;
	case 18:
		die += 3;
		break;
	default:
		break;
	}

	return MAX(die, 1);
}

bool Inn::learnSpellLevel(Character &c, uint first, uint last, int attribute) {
	if (_wizardry5) {
		// CASTLE 67: a new level gives one of its spells at random; then
		// each one not known on a roll under the attribute. Spell 30 is
		// never learned so.
		enum {
			kNotLearned = 30
		};
		bool knowsOne = false, learned = false;
		for (uint spell = first; spell <= last; ++spell)
			knowsOne |= c.knowsSpellWizardry5(spell);
		if (!knowsOne) {
			uint spell;
			do {
				spell = first + _dice.roll(last - first + 1);
			} while (spell == kNotLearned);
			c.learnSpellWizardry5(spell);
			learned = true;
		}
		for (uint spell = first; spell <= last; ++spell) {
			if (spell != kNotLearned && !c.knowsSpellWizardry5(spell) && (int)_dice.roll(30) < attribute) {
				c.learnSpellWizardry5(spell);
				learned = true;
			}
		}
		return learned;
	}

	bool knowsOne = false, learned = false;
	for (uint spell = first; spell <= last; ++spell)
		knowsOne |= c.knowsSpell(spell);

	// Each spell not yet known is learned on a roll under the attribute;
	// the first spell of a new level is learned in any case
	for (uint spell = first; spell <= last; ++spell) {
		if (c.knowsSpell(spell))
			continue;

		// The die is rolled even when the result does not matter
		const bool rolled = (int)_dice.roll(30) < attribute;
		if (rolled || !knowsOne) {
			c.learnSpell(spell);
			knowsOne = learned = true;
		}
	}

	return learned;
}

void Inn::learnSpells(Character &c, Common::Array<Common::String> &lines) {
	bool learned = false;

	const byte (*mage)[2] = _wizardry5 ? MAGE_SPELLS_5 : MAGE_SPELLS;
	const byte (*priest)[2] = _wizardry5 ? PRIEST_SPELLS_5 : PRIEST_SPELLS;
	for (uint level = 0; level < 7; ++level) {
		if (c.mageSlots[level] > 0)
			learned |= learnSpellLevel(c, mage[level][0], mage[level][1], c.attributes[kIQ]);
	}
	for (uint level = 0; level < 7; ++level) {
		if (c.priestSlots[level] > 0)
			learned |= learnSpellLevel(c, priest[level][0], priest[level][1], c.attributes[kPiety]);
	}

	if (learned)
		lines.push_back(_messages.get(kMsgLearnedSpells));
	setSlots(c);
}

bool Inn::changeAttributes(Character &c, Common::Array<Common::String> &lines) {
	for (int a = 0; a < kAttributeCount; ++a) {
		// Three times in four the attribute changes
		if (_dice.roll(4) == 0)
			continue;

		const Common::String &name = _messages.get(kMsgAttributeNames + a);
		int value = c.attributes[a];

		// The older, the more likely it is to fall (age in years out of 130)
		if ((int)_dice.roll(130) < c.age / 52) {
			// An 18 is kept five times in six
			const bool keep = (_dice.roll(6) != 4) && value == 18;
			if (!keep) {
				--value;
				lines.push_back(substCaret(_messages.get(kMsgYouLost), name));
				c.attributes[a] = value;

				if (a == kVitality && value == 2) {
					lines.push_back(_messages.get(kMsgDiedOfOldAge));
					c.status = kStatusLost;
					c.hp = 0;
					return false;
				}
			}
		} else if (value != 18) {
			c.attributes[a] = value + 1;
			lines.push_back(substCaret(_messages.get(kMsgYouGained), name));
		}
	}

	return true;
}

bool Inn::changeAttributesWizardry5(Character &c, Common::Array<Common::String> &lines) {
	for (int a = 0; a < kAttributeCount; ++a) {
		if (_dice.roll(4) == 0)
			continue;

		const Common::String &name = _messages.get(kMsgAttributeNames + a);
		int value = c.attributes[a];

		if ((int)_dice.roll(150) < c.age / 52) {
			if (value > 3) {
				// Both rolls are made, whatever the first gives
				const bool high = (int)_dice.roll(20) > value;
				const bool level = (int)_dice.roll(c.level + 1) > 3;
				if (high && level) {
					--value;
					lines.push_back(substCaret(_messages.get(kMsgYouLost), name));
				}
			} else if (a == kVitality) {
				lines.push_back(_messages.get(kMsgDiedOfOldAge));
				c.status = kStatusLost;
				c.hp = 0;
				return false;
			}
		} else if (value < 18 && (int)_dice.roll(42) > value) {
			++value;
			lines.push_back(substCaret(_messages.get(kMsgYouGained), name));
		}
		c.attributes[a] = value;
	}

	return true;
}

void Inn::setSlots(Character &c) const {
	if (_wizardry5)
		setSpellSlotsWizardry5(c);
	else
		setSpellSlots(c);
}

static void slotsByLevel(int16 *slots, int level, int start, int step) {
	int count = level - start;
	if (count < 1)
		return;

	for (int i = 0; i < 7 && count >= 1; ++i, count -= step)
		slots[i] = MAX<int>(slots[i], count);
	for (int i = 0; i < 7; ++i)
		slots[i] = MIN<int>(slots[i], 9);
}

// Slots as many as the spells known, then more by class and level
static void setSlotsBy(Character &c, const byte (*mage)[2], const byte (*priest)[2], bool wizardry5) {
	for (uint level = 0; level < 7; ++level) {
		c.mageSlots[level] = c.priestSlots[level] = 0;
		for (uint spell = mage[level][0]; spell <= mage[level][1]; ++spell)
			c.mageSlots[level] += wizardry5 ? c.knowsSpellWizardry5(spell) : c.knowsSpell(spell);
		for (uint spell = priest[level][0]; spell <= priest[level][1]; ++spell)
			c.priestSlots[level] += wizardry5 ? c.knowsSpellWizardry5(spell) : c.knowsSpell(spell);
	}

	switch (c.classType) {
	case kClassMage:
		slotsByLevel(c.mageSlots, c.level, 0, 2);
		break;
	case kClassPriest:
		slotsByLevel(c.priestSlots, c.level, 0, 2);
		break;
	case kClassBishop:
		slotsByLevel(c.priestSlots, c.level, 3, 4);
		slotsByLevel(c.mageSlots, c.level, 0, 4);
		break;
	case kClassSamurai:
		slotsByLevel(c.mageSlots, c.level, 3, 3);
		break;
	case kClassLord:
		slotsByLevel(c.priestSlots, c.level, 3, 3);
		break;
	default:
		break;
	}
}

void Inn::setSpellSlots(Character &c) {
	setSlotsBy(c, MAGE_SPELLS, PRIEST_SPELLS, false);
}

void Inn::setSpellSlotsWizardry5(Character &c) {
	setSlotsBy(c, MAGE_SPELLS_5, PRIEST_SPELLS_5, true);
}

} // End of namespace Wizardry
