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

#include "wizardry/game/specials.h"
#include "wizardry/game/random.h"

namespace Wizardry {

Specials::Event Specials::begin(MazeLevel &level, uint index) {
	Event e;
	e.kind = level.aux(2, index);
	e.text = level.aux(1, index);
	e.param = level.aux(0, index);
	e.happens = e.kind != kNothing;

	if (e.kind == kTextOnly || e.kind == kSearch || e.kind == kToCastle) {
		if (e.param == 0) {
			e.happens = false;
			return e;
		}

		if (e.kind == kSearch) {
			// From -1 to -999: found once. Further below: again and again.
			if (e.param < 0 && e.param >= -999)
				level.setAux(0, index, 0);
		} else if (e.param > 0) {
			level.setAux(0, index, e.param - 1);
			if (e.param == 1)
				level.setSquareType(index, kSquareNormal);
		}
	}

	return e;
}

Common::Array<Common::String> Specials::text(const MessageData &messages, int text) {
	// The lines of a text are messages one after another; the next
	// text starts fifty numbers on
	Common::Array<Common::String> lines;
	if (text < 0)
		return lines;

	for (uint id = 15000 + text * 50; messages.contains(id) && lines.size() < 50; ++id)
		lines.push_back(messages.get(id));

	return lines;
}

int Specials::searchMonster(const Event &event) {
	return event.param > 0 ? event.param : -1;
}

int Specials::searchItem(const Event &event) {
	if (event.param >= 0 || isTrade(event))
		return -1;
	return (-event.param >= 1000) ? -event.param - 1000 : -event.param;
}

bool Specials::isTrade(const Event &event) {
	return event.param <= -20000;
}

int Specials::trade(Party &party, const Event &event) {
	// 20000, then the item asked for times 100, then the one given
	const int both = -event.param - 20000;
	const int16 asked = both / 100;
	const int16 given = both % 100;

	for (uint i = 0; i < party.size(); ++i) {
		Character &c = party.member(i);
		for (int slot = 0; slot < c.itemCount; ++slot) {
			ItemSlot &item = c.items[slot];
			if (item.id != asked)
				continue;
			item.id = given;
			item.equipped = false;
			item.cursed = false;
			return i;
		}
	}

	return -1;
}

int Specials::giveItem(Party &party, int item) {
	for (uint i = 0; i < party.size(); ++i) {
		Character &c = party.member(i);
		if (c.itemCount >= Character::kMaxItems || c.carries(item))
			continue;

		c.addItem(item, false);
		return i;
	}

	return -1;
}

bool Specials::anyoneCarries(const Party &party, int item) {
	for (uint i = 0; i < party.size(); ++i) {
		if (party.member(i).carries(item))
			return true;
	}
	return false;
}

bool Specials::rosterCarries(const Party &party, int item) {
	for (uint r = 0; r < party.rosterSize(); ++r) {
		const Character &c = party.rosterEntry(r);
		if (c.status != kStatusLost && c.carries(item))
			return true;
	}
	return false;
}

bool Specials::crystalGuarded(const Party &party, int kind) {
	const int crystal = (kind == kGuardEvil) ? kEvilCrystal : kGoodCrystal;
	return !rosterCarries(party, kOrbOfEarithin) && !rosterCarries(party, kNeutralCrystal) &&
		!rosterCarries(party, crystal);
}

bool Specials::gateLetsBy(const Party &party, int allowed) {
	for (uint i = 0; i < party.size(); ++i) {
		const int bit = 1 << (party.member(i).alignment - kAlignGood);
		if (!(allowed & bit))
			return false;
	}
	return true;
}

void Specials::pushBack(MazeState &state) {
	int x = state.x, y = state.y;
	Maze::offset(x, y, state.facing, 0, -1);
	state.x = x;
	state.y = y;
}

void Specials::lightOrArmor(MazeState &state, int param) {
	if (param == 99)
		state.lightDuration += 50;
	else if (param == -99)
		state.lightDuration = 0;
	else
		state.acBonus = param;
}

void Specials::wade(Character &c, int effect) {
	enum {
		kIQ = 1,
		kPiety = 2
	};

	if (effect == -1)
		effect = roll(7);

	switch (effect) {
	case 0:
		// Healed, at the cost of 8 hit points for good
		if (c.status < kStatusDead) {
			c.status = kStatusOk;
			c.hpMax -= 8;
			c.hp = c.hpMax;
			if (c.hpMax < 1)
				c.status = MAX<int16>(c.status, kStatusDead);
		}
		break;
	case 1:
		// A year younger, and one point less of IQ and piety
		if (c.attributes[kIQ] == 3 || c.attributes[kPiety] == 3) {
			c.status = MAX<int16>(c.status, kStatusDead);
		} else {
			c.age -= 52;
			--c.attributes[kIQ];
			--c.attributes[kPiety];
		}
		break;
	case 2:
		c.poison = 1;
		break;
	case 3:
		c.status = MAX<int16>(c.status, kStatusAsleep);
		break;
	case 4:
		c.status = MAX<int16>(c.status, kStatusParalysed);
		break;
	case 5:
		c.status = MAX<int16>(c.status, kStatusStoned);
		break;
	case 6:
		// The dead come back three times in ten; else they are ashes
		if (c.status == kStatusDead) {
			if (roll(10) < 3) {
				c.status = kStatusOk;
				c.hp = c.hpMax;
			} else {
				c.status = kStatusAshes;
			}
		}
		break;
	default:
		break;
	}
}

bool Specials::riddleSolved(const MessageData &messages, int text, const Common::String &answer) {
	// The answers follow one another until a number with no message
	for (uint id = 15000 + text * 50; messages.contains(id); ++id) {
		const Common::String &line = messages.get(id);
		if (line.hasPrefix("$")) {
			if (answer.contains(line.c_str() + 1))
				return true;
		} else if (line == answer) {
			return true;
		}
	}
	return false;
}

Specials::Fee Specials::fee(const MessageData &messages, int text) {
	Fee f;
	f.amount = 0;
	f.destination = 0;
	f.shown = messages.get(15000 + text * 50);

	if (!f.shown.empty() && (byte)f.shown[0] >= '@') {
		f.destination = (byte)f.shown[0] - '@';
		f.shown.deleteChar(0);
	}

	// The digits, as the original reads them, unchecked
	for (uint i = 0; i < f.shown.size(); ++i)
		f.amount = f.amount * 10 + ((byte)f.shown[i] - '0');
	return f;
}

int64 Specials::partyGold(const Party &party) {
	int64 gold = 0;
	for (uint i = 0; i < party.size(); ++i)
		gold += party.member(i).gold;
	return gold;
}

void Specials::payFee(Party &party, int64 amount) {
	for (uint i = 0; i < party.size() && amount > 0; ++i) {
		Character &c = party.member(i);
		if (amount > c.gold) {
			amount -= c.gold;
			c.gold = 0;
		} else {
			c.gold -= amount;
			amount = 0;
		}
	}
}

bool Specials::sphinxMayTry(const Party &party) {
	if (party.size() != 1)
		return false;

	const Character &c = party.member(0);
	int pieces = 0;
	for (int item = kFirstKnightPiece; item <= kLastKnightPiece; ++item) {
		for (int i = 0; i < c.itemCount; ++i) {
			if (c.items[i].id == item && c.items[i].equipped)
				++pieces;
		}
	}
	return pieces == kLastKnightPiece - kFirstKnightPiece + 1;
}

int16 Specials::knightPiecesOwned(const Party &party) {
	int16 owned = 0;
	for (uint r = 0; r < party.rosterSize(); ++r) {
		const Character &c = party.rosterEntry(r);
		if (c.status == kStatusLost)
			continue;
		for (int i = 0; i < c.itemCount; ++i) {
			const int id = c.items[i].id;
			if (id >= kFirstKnightPiece && id <= kLastKnightPiece)
				owned |= 1 << (id - kFirstKnightPiece);
		}
	}
	return owned;
}

void Specials::pieceFound(MazeState &state, int item) {
	if (state.knightPieces >= 0 && item >= kFirstKnightPiece && item <= kLastKnightPiece)
		state.knightPieces |= 1 << (item - kFirstKnightPiece);
}

bool Specials::guardianGone(const MazeState &state, int monster) {
	const int piece = monster - kFirstGuardian;
	return state.knightPieces >= 0 && piece >= 0 && piece <= kLastKnightPiece - kFirstKnightPiece &&
		(state.knightPieces & (1 << piece));
}

} // End of namespace Wizardry
