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

#ifndef WIZARDRY_DATA_MESSAGE_DATA_H
#define WIZARDRY_DATA_MESSAGE_DATA_H

#include "common/array.h"
#include "common/str.h"

namespace Wizardry {

/**
 * The messages of a game by number, whatever file and layout they came
 * from (see MessageFormat). The text is in the release's own coding.
 */
class MessageData {
public:
	struct Entry {
		uint id;
		Common::String text;
	};

private:
	Common::Array<Entry> _entries;   // ordered by id once sorted
	Common::String _empty;

public:
	void clear() { _entries.clear(); }

	/** Adds a message; sort() puts them in order */
	void add(uint id, const Common::String &text);

	/** Orders the messages by number; of two with the same, the later added wins */
	void sort();

	uint size() const { return _entries.size(); }
	const Entry &entry(uint index) const { return _entries[index]; }

	bool contains(uint id) const;

	/**
	 * Returns a message, or an empty string if there is none with this number
	 */
	const Common::String &get(uint id) const;

	/**
	 * WIZARDRY 31 (IV 29, V 32): a name with its article
	 * @param base  Message for a name that starts with a vowel ("AN ^"),
	 *              the one after it for all others ("A ^")
	 */
	Common::String withArticle(uint base, const Common::String &name) const;
};

/** @p text with every @p mark replaced by @p with */
Common::String fillIn(const Common::String &text, char mark, const Common::String &with);

} // End of namespace Wizardry

#endif
