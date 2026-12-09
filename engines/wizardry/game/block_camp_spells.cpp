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

#include "wizardry/game/block_camp_spells.h"
#include "wizardry/data/scenario_data.h"
#include "wizardry/game/block_maze.h"
#include "wizardry/game/block_walk.h"

namespace Wizardry {

enum {
	kMsgPartyPosition = 2021,
	kMsgFacing = 2022,       // "FACING ^"
	kMsgNorth = 2023,        // then east, south and west
	kMsgEast = 2024,
	kMsgSouth = 2025,
	kMsgWest = 2026,
	kMsgPlace = 2027,        // "! $ " % ON LEVEL #"
	kPositionCenter = 129,   // the square counted from
	kMsgAlive = 908,
	kMsgInMorgue = 909,
	kMsgInParty = 910,
	kMsgNorthOf = 911,       // then south, east and west
	kMsgOfYou = 915,         // " OF YOU ON LEVEL ^"
	kMsgBodyIs = 918,
	kMsgNotOnDisk = 919,
	kMsgIntoRock = 2200,
	kMsgAboveCity = 2201,    // three lines
	kMsgMoat = 2204,         // two lines
	kMsgBounced = 2206,
	kMalorLevel = 8,         // past its block 8 lies another level
	kMalorShownLevel = 777,
	kMinimumAge = 988,       // weeks: 19 years
	kFavourAge = 7,
	kFavourUncurse = 8,
	kMaxAttribute = 18
};

static Common::String fillIn(const Common::String &message, char mark, const Common::String &text) {
	Common::String result;
	for (uint i = 0; i < message.size(); ++i) {
		if (message[i] == mark)
			result += text;
		else
			result += message[i];
	}
	return result;
}

bool BlockCampSpells::isCampSpell(int spell) {
	switch (spell) {
	case BlockSpells::kLatumapic:
	case BlockSpells::kDios:
	case BlockSpells::kMilwa:
	case BlockSpells::kDumapic:
	case BlockSpells::kLitofeit:
	case BlockSpells::kKandi:
	case BlockSpells::kLomilwa:
	case BlockSpells::kLatumofis:
	case BlockSpells::kDialko:
	case BlockSpells::kDial:
	case BlockSpells::kMaporfic:
	case BlockSpells::kDialma:
	case BlockSpells::kDi:
	case BlockSpells::kMadi:
	case BlockSpells::kKadorto:
	case BlockSpells::kMalor:
	case BlockSpells::kIhalon:
	case BlockSpells::kLoktofeit:
		return true;
	default:
		return false;
	}
}

bool BlockCampSpells::needsTarget(int spell) {
	switch (spell) {
	case BlockSpells::kDios:
	case BlockSpells::kLatumofis:
	case BlockSpells::kDialko:
	case BlockSpells::kDial:
	case BlockSpells::kDialma:
	case BlockSpells::kDi:
	case BlockSpells::kMadi:
	case BlockSpells::kKadorto:
	case BlockSpells::kIhalon:
		return true;
	default:
		return false;
	}
}

bool BlockCampSpells::canCast(const Character &c, const BlockSpells &spells, int spell) {
	const int level = spells.level(spell);
	if (level < 1 || level > 7 || !c.knowsSpellWizardry5(spell))
		return false;
	return (BlockSpells::isMage(spell) ? c.mageSlots[level - 1] : c.priestSlots[level - 1]) > 0;
}

CampSpells::Result BlockCampSpells::cast(Party &party, uint caster, int spell, const BlockSpells &spells,
		uint target, BlockMazeState &maze, Dice &dice, bool fromItem) {
	if (!isCampSpell(spell) || caster >= party.size())
		return CampSpells::kNotACampSpell;
	if (needsTarget(spell) && target >= party.size())
		return CampSpells::kNotACampSpell;

	Character &c = party.member(caster);
	Character &t = party.member(needsTarget(spell) ? target : caster);

	// CAMP 20: nothing is used up on one who is not to be raised
	if (spell == BlockSpells::kDi || spell == BlockSpells::kKadorto) {
		if (t.status < kStatusDead)
			return CampSpells::kNotDead;
		if (t.status == kStatusLost)
			return CampSpells::kIsLost;
	}

	// CAMP 18 and 15
	if (!fromItem) {
		const int level = spells.level(spell);
		if (BlockSpells::isMage(spell))
			--c.mageSlots[level - 1];
		else
			--c.priestSlots[level - 1];
	}
	if (maze.timers[0] > 0 || (maze.timers[1] > 0 && dice.roll(100) > 50))
		return CampSpells::kFizzled;

	switch (spell) {
	case BlockSpells::kLatumapic:
		maze.identify = 2000;
		break;
	case BlockSpells::kMilwa:
		maze.light += 35 + dice.roll(35);
		break;
	case BlockSpells::kDumapic:
		return CampSpells::kShowPosition;
	case BlockSpells::kLitofeit:
		maze.levitate = 1000;
		break;
	case BlockSpells::kLomilwa:
		maze.light = 2500;
		break;
	case BlockSpells::kLatumofis:
		t.poison = 0;
		break;
	case BlockSpells::kDialko:
		if (t.status == kStatusAsleep || t.status == kStatusParalysed)
			t.status = kStatusOk;
		break;
	case BlockSpells::kMaporfic:
		maze.protect = 2;
		maze.protectTime = 1250;
		break;

	case BlockSpells::kDios:
	case BlockSpells::kDial:
	case BlockSpells::kDialma:
	case BlockSpells::kMadi: {
		// CAMP 19
		int amount = 0;
		if (spell == BlockSpells::kMadi) {
			amount = t.hpMax;
			t.poison = 0;
			if (t.status < kStatusDead)
				t.status = kStatusOk;
		} else {
			const int count = spell == BlockSpells::kDios ? 1 : (spell == BlockSpells::kDial ? 2 : 3);
			for (int i = 0; i < count; ++i)
				amount += dice.roll(8) + 1;
		}
		t.hp = MIN<int>(t.hp + amount, t.hpMax);
		return CampSpells::kHealed;
	}

	case BlockSpells::kDi:
	case BlockSpells::kKadorto: {
		// CAMP 20 and 21
		if (spell == BlockSpells::kDi && t.status != kStatusDead)
			return CampSpells::kTryKadorto;
		if ((int)dice.roll(80) <= 4 * t.attributes[kVitality]) {
			t.status = kStatusOk;
			t.poison = 0;
			t.hp = (spell == BlockSpells::kDi) ? 1 : t.hpMax;
			t.age += dice.roll(52) + 1;
			if (dice.roll(2) == 0 && t.attributes[kVitality] > 3)
				--t.attributes[kVitality];
		}
		if (t.status == kStatusOk)
			return CampSpells::kRaised;
		++t.status;
		return CampSpells::kRaiseFailed;
	}

	case BlockSpells::kLoktofeit:
		if (!fromItem)
			c.forgetSpellWizardry5(BlockSpells::kLoktofeit);
		return CampSpells::kToCastle;

	case BlockSpells::kKandi:
		return CampSpells::kLocateBody;
	case BlockSpells::kMalor:
		return CampSpells::kTeleport;
	case BlockSpells::kIhalon:
		if (!fromItem)
			c.forgetSpellWizardry5(BlockSpells::kIhalon);
		return CampSpells::kBestowFavour;

	default:
		break;
	}
	return CampSpells::kDone;
}

Common::Array<Common::String> BlockCampSpells::position(const MessageData &messages, const BlockMazeState &state) {
	Common::Array<Common::String> lines;
	lines.push_back(messages.get(kMsgPartyPosition));
	lines.push_back(fillIn(messages.get(kMsgFacing), '^', messages.get(kMsgNorth + (state.facing & 3))));

	const int east = state.x - kPositionCenter;
	const int north = state.y - kPositionCenter;
	Common::String line = messages.get(kMsgPlace);
	line = fillIn(line, '!', Common::String::format("%d", ABS(east)));
	line = fillIn(line, '$', messages.get(east < 0 ? kMsgWest : kMsgEast));
	line = fillIn(line, '"', Common::String::format("%d", ABS(north)));
	line = fillIn(line, '%', messages.get(north < 0 ? kMsgSouth : kMsgNorth));
	lines.push_back(fillIn(line, '#', Common::String::format("%d", state.level)));
	return lines;
}

Common::Array<Common::String> BlockCampSpells::locateBody(const MessageData &messages, const Party &party,
		const ScenarioData &scenario, const BlockMazeState &state, const Common::String &name) {
	Common::Array<Common::String> lines;
	lines.push_back(fillIn(messages.get(kMsgBodyIs), '^', name));

	// Those lost for good are passed over
	for (uint i = 0; i < party.rosterSize(); ++i) {
		const Character &c = party.rosterEntry(i);
		if (c.name != name || c.status == kStatusLost)
			continue;

		if (party.memberIndexOf(i) >= 0) {
			lines.push_back(messages.get(kMsgInParty));
		} else if (c.status < kStatusDead) {
			lines.push_back(messages.get(kMsgAlive));
		} else if (c.lostLevel == 0) {
			lines.push_back(messages.get(kMsgInMorgue));
		} else {
			BlockMaze level;
			int x = c.lostPosition & 7;
			int y = (c.lostPosition >> 3) & 7;
			const uint block = (c.lostPosition >> 6) & 15;
			if (level.load(scenario, c.lostLevel)) {
				x += level.blockX(block);
				y += level.blockY(block);
			}
			const int shown = (c.lostLevel == kMalorLevel && block > kMalorLevel) ? kMalorShownLevel : c.lostLevel;
			lines.push_back(messages.get(y - state.y >= 0 ? kMsgNorthOf : kMsgNorthOf + 1) +
				messages.get(x - state.x >= 0 ? kMsgNorthOf + 2 : kMsgNorthOf + 3) +
				fillIn(messages.get(kMsgOfYou), '^', Common::String::format("%d", shown)));
		}
		return lines;
	}

	lines.push_back(messages.get(kMsgNotOnDisk));
	return lines;
}

Maze::MalorResult BlockCampSpells::malor(const MessageData &messages, Party &party, const ScenarioData &scenario,
		BlockMazeState &state, int east, int north, int up, Dice &dice, Common::Array<Common::String> &lines) {
	const int x = state.x + east;
	const int y = state.y + north;
	const int levelTo = state.level - up;
	state.previousX = state.x;
	state.previousY = state.y;
	state.previousLevel = state.level;

	bool rock = levelTo > (int)scenario.levelCount();
	BlockMaze level;
	uint block = 0;
	int bx, by;
	if (!rock && levelTo > 0)
		rock = !level.load(scenario, levelTo) || !level.findBlock(x, y, block, bx, by);

	if (rock) {
		// UTILITIE 4: lost, every one of them
		lines.push_back(messages.get(kMsgIntoRock));
		for (uint i = 0; i < party.size(); ++i) {
			party.member(i).inMaze = false;
			party.member(i).status = kStatusLost;
		}
		return Maze::kMalorRock;
	}

	if (levelTo < 0) {
		// UTILITIE 7 for everyone
		for (uint i = 0; i < 3; ++i)
			lines.push_back(messages.get(kMsgAboveCity + i));
		for (uint i = 0; i < party.size(); ++i) {
			Character &c = party.member(i);
			if (c.status < kStatusDead) {
				c.hp = 0;
				c.status = kStatusDead;
				c.poison = 0;
				++c.deaths;
			}
		}
		return Maze::kMalorAboveGround;
	}

	if (levelTo == 0) {
		if (x == kPositionCenter && y == kPositionCenter)
			return Maze::kMalorToCastle;
		lines.push_back(messages.get(kMsgMoat));
		lines.push_back(messages.get(kMsgMoat + 1));
		for (uint i = 0; i < party.size(); ++i) {
			Character &c = party.member(i);
			if (c.status < kStatusDead && (int)dice.roll(25) > c.attributes[kAgility]) {
				c.hp = 0;
				c.status = kStatusDead;
				c.poison = 0;
				++c.deaths;
			}
		}
		return Maze::kMalorMoat;
	}

	// Some blocks turn MALOR back, and so does the way out of the
	// blocks of level 8 beyond the eighth
	uint fromBlock = 0;
	bool fromHidden = false;
	if (state.level == kMalorLevel && levelTo != kMalorLevel) {
		BlockMaze from;
		fromHidden = from.load(scenario, state.level) && from.findBlock(state.x, state.y, fromBlock, bx, by) &&
			fromBlock > kMalorLevel;
	}
	if (level.noMalor(block) || fromHidden) {
		lines.push_back(messages.get(kMsgBounced));
		return Maze::kMalorBounced;
	}

	state.x = x;
	state.y = y;
	state.level = levelTo;
	return Maze::kMalorMoved;
}

Common::Array<int> BlockCampSpells::favours(const Character &c) {
	Common::Array<int> result;
	for (int i = 0; i < kAttributeCount; ++i) {
		if (c.attributes[i] < kMaxAttribute)
			result.push_back(i + 1);
	}
	if (c.age > kMinimumAge)
		result.push_back(kFavourAge);
	result.push_back(kFavourUncurse);
	return result;
}

void BlockCampSpells::bestow(Character &c, int favour, Dice &dice) {
	if (favour >= 1 && favour <= kAttributeCount) {
		++c.attributes[favour - 1];
	} else if (favour == kFavourAge) {
		c.age = MAX<int>(c.age - (dice.roll(4) + 5) * 52, kMinimumAge);
	} else if (favour == kFavourUncurse) {
		for (int i = 0; i < c.itemCount; ++i) {
			ItemSlot &s = c.items[i];
			if (!s.cursed)
				continue;
			s.id = 0;
			s.equipped = s.cursed = s.armor = false;
		}
	}
}

} // End of namespace Wizardry
