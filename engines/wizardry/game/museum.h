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

#ifndef WIZARDRY_GAME_MUSEUM_H
#define WIZARDRY_GAME_MUSEUM_H

#include "common/array.h"
#include "common/serializer.h"

namespace Wizardry {

/**
 * The counts behind the museum of the PlayStation Llylgamyn Saga: of each
 * monster, how many were defeated in groups the party had recognised
 * (MONSTER_RecordDefeated); of each item, how often one became known
 * (ITEM_IncrementCatalogueCounter). They belong to the game, as on the
 * memory card.
 */
class Museum {
public:
	enum {
		kMaxCount = 999
	};

private:
	Common::Array<uint16> _monsters, _items;

	static void add(Common::Array<uint16> &counts, uint id, uint count);

public:
	/**
	 * Starts afresh with the counts of a new game; missing ones are 0
	 */
	void reset(uint monsters, uint items, const Common::Array<uint16> &monsterStart,
		const Common::Array<uint16> &itemStart);

	/** Every monster of a group that was recognised has been defeated */
	void addMonsters(uint id, uint count) { add(_monsters, id, count); }
	void addItem(uint id) { add(_items, id, 1); }

	uint monsterCount(uint id) const { return id < _monsters.size() ? _monsters[id] : 0; }
	uint itemCount(uint id) const { return id < _items.size() ? _items[id] : 0; }
	uint monsterKinds() const { return _monsters.size(); }
	uint itemKinds() const { return _items.size(); }

	/** @returns false if what was loaded is for other monsters or items */
	bool synchronize(Common::Serializer &s);
};

} // End of namespace Wizardry

#endif
