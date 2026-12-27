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

#include "wizardry/data/message_data.h"
#include "common/algorithm.h"

namespace Wizardry {

void MessageData::add(uint id, const Common::String &text) {
	Entry e;
	e.id = id;
	e.text = text;
	_entries.push_back(e);
}

void MessageData::sort() {
	// Keep the order of adding for equal ids, then let the last one win
	Common::Array<uint> order;
	for (uint i = 0; i < _entries.size(); ++i)
		order.push_back(i);

	const Common::Array<Entry> &entries = _entries;
	struct Less {
		const Common::Array<Entry> &_e;
		Less(const Common::Array<Entry> &e) : _e(e) {}
		bool operator()(uint a, uint b) const {
			return _e[a].id != _e[b].id ? _e[a].id < _e[b].id : a < b;
		}
	};
	Common::sort(order.begin(), order.end(), Less(entries));

	Common::Array<Entry> sorted;
	for (uint i = 0; i < order.size(); ++i) {
		const Entry &e = _entries[order[i]];
		if (!sorted.empty() && sorted.back().id == e.id)
			sorted.back() = e;
		else
			sorted.push_back(e);
	}

	_entries = sorted;
}

bool MessageData::contains(uint id) const {
	return &get(id) != &_empty;
}

const Common::String &MessageData::get(uint id) const {
	uint low = 0, high = _entries.size();

	while (low < high) {
		const uint mid = (low + high) / 2;
		if (_entries[mid].id < id)
			low = mid + 1;
		else
			high = mid;
	}

	return (low < _entries.size() && _entries[low].id == id) ? _entries[low].text : _empty;
}

Common::String MessageData::withArticle(uint base, const Common::String &name) const {
	const char first = name.empty() ? ' ' : name[0];
	if (first == '*')
		return name;

	const bool vowel = first == 'A' || first == 'E' || first == 'I' || first == 'O' || first == 'U';
	Common::String text = get(vowel ? base : base + 1);
	Common::replace(text, "^", name);
	return text;
}

Common::String fillIn(const Common::String &text, char mark, const Common::String &with) {
	Common::String result;
	for (uint i = 0; i < text.size(); ++i) {
		if (text[i] == mark)
			result += with;
		else
			result += text[i];
	}
	return result;
}

} // End of namespace Wizardry
