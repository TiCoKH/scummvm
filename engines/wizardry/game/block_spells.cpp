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

#include "wizardry/game/block_spells.h"
#include "wizardry/data/scenario_data.h"

namespace Wizardry {

enum {
	kMsgSpellNames = 5000
};

bool BlockSpells::load(const ScenarioData &scenario) {
	if (!scenario.hasSpellTable)
		return false;

	const ScenarioData::SpellTable &table = scenario.spellTable;
	for (uint i = 0; i < kCount; ++i) {
		_hashes[i] = table.hashes[i];
		_levels[i] = table.levels[i];
		_targets[i] = table.targets[i];
	}
	return true;
}

int BlockSpells::level(int spell) const {
	return (spell > kNone && spell < kCount) ? _levels[spell] : 0;
}

BlockSpells::Target BlockSpells::target(int spell) const {
	return (spell > kNone && spell < kCount) ? (Target)_targets[spell] : kTargetNone;
}

Common::String BlockSpells::name(const MessageData &messages, int spell) {
	Common::String result = messages.get(kMsgSpellNames + spell);
	if (!result.empty() && result[0] == '*')
		result.deleteChar(0);
	return result;
}

uint BlockSpells::hash(const Common::String &typed) {
	uint result = typed.size();
	for (uint i = 0; i < typed.size(); ++i) {
		const int letter = (byte)typed[i] - 64;
		result += letter * letter * (i + 1);
	}
	return result & 0xffff;
}

int BlockSpells::find(const MessageData &messages, const Common::String &typed) const {
	if (typed.empty())
		return kNone;

	const uint wanted = hash(typed);
	for (int i = 1; i < kCount; ++i) {
		if (_hashes[i] == wanted)
			return i;
	}

	int found = kNone;
	for (int i = 1; i < kCount; ++i) {
		const Common::String spellName = name(messages, i);
		if (spellName.size() > typed.size() && spellName.hasPrefix(typed)) {
			if (found != kNone)
				return kNone;
			found = i;
		}
	}
	return found;
}

} // End of namespace Wizardry
