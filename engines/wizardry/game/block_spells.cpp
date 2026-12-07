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
#include "common/endian.h"

namespace Wizardry {

enum {
	kOfsHashes = 186,
	kOfsLevels = 314,    // three bits each, five to a word
	kOfsTargets = 340,   // two bits each, eight to a word
	kTableEnd = 356,
	kMsgSpellNames = 5000
};

bool BlockSpells::load(const ScenarioFile &scenario) {
	const byte *src = scenario.record(kRecordHeader, 0);
	if (!src || scenario.type(kRecordHeader).recordSize < kTableEnd)
		return false;

	for (uint i = 0; i < kCount; ++i) {
		_hashes[i] = READ_LE_UINT16(src + kOfsHashes + i * 2);
		_levels[i] = (READ_LE_UINT16(src + kOfsLevels + i / 5 * 2) >> (i % 5 * 3)) & 7;
		_targets[i] = (READ_LE_UINT16(src + kOfsTargets + i / 8 * 2) >> (i % 8 * 2)) & 3;
	}
	return true;
}

int BlockSpells::level(int spell) const {
	return (spell > kNone && spell < kCount) ? _levels[spell] : 0;
}

BlockSpells::Target BlockSpells::target(int spell) const {
	return (spell > kNone && spell < kCount) ? (Target)_targets[spell] : kTargetNone;
}

Common::String BlockSpells::name(const MessageFile &messages, int spell) {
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

int BlockSpells::find(const MessageFile &messages, const Common::String &typed) const {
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
