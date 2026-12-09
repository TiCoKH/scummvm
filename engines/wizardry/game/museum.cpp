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

#include "wizardry/game/museum.h"
#include "common/util.h"

namespace Wizardry {

void Museum::add(Common::Array<uint16> &counts, uint id, uint count) {
	if (id < counts.size())
		counts[id] = MIN<uint>(counts[id] + count, kMaxCount);
}

void Museum::reset(uint monsters, uint items, const Common::Array<uint16> &monsterStart,
		const Common::Array<uint16> &itemStart) {
	_monsters.clear();
	_items.clear();
	_monsters.resize(monsters, 0);
	_items.resize(items, 0);
	for (uint i = 0; i < monsters && i < monsterStart.size(); ++i)
		_monsters[i] = MIN<uint>(monsterStart[i], kMaxCount);
	for (uint i = 0; i < items && i < itemStart.size(); ++i)
		_items[i] = MIN<uint>(itemStart[i], kMaxCount);
}

bool Museum::synchronize(Common::Serializer &s) {
	for (int list = 0; list < 2; ++list) {
		Common::Array<uint16> &counts = list ? _items : _monsters;
		uint16 size = counts.size();
		s.syncAsUint16LE(size);
		if (s.isLoading() && size != counts.size())
			return false;
		for (uint i = 0; i < size; ++i)
			s.syncAsUint16LE(counts[i]);
	}
	return true;
}

} // End of namespace Wizardry
