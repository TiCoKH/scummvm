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

#include "ultima/ultima2/data/towns_world_state.h"

#include "common/algorithm.h"
#include "common/config-manager.h"
#include "common/file.h"
#include "common/ptr.h"
#include "common/savefile.h"
#include "common/system.h"
#include "common/textconsole.h"

namespace Ultima {
namespace Ultima2 {
namespace Data {

void TownsWorldState::reset() {
	for (auto &world : _monsters) {
		for (TownsMonster &monster : world)
			monster = TownsMonster();
	}
	_objects.clear();
	_objects.resize(kWorldObjects + TOWNS_MAP_SIZE * TOWNS_MAP_SIZE);

	// The original also keeps the monsters of the last game that was played
	for (int i = 0; i < TOWNS_LEGENDS_MONSTERS; ++i) {
		const TownsPerson &person = TOWNS_LEGENDS[i];
		const TownsMonsterInfo *info = TownsMonsters::getInfo(person._type);
		TownsMonster &monster = _monsters[TWORLD_LEGENDS][i];
		monster._type = person._type;
		monster._x = person._x;
		monster._y = person._y;
		monster._hits = info ? info->_hits : 0;
		monster._state = person._state;
	}
}

TownsLoadResult TownsWorldState::load(int slot) {
	reset();

	bool isLoaded;
	Common::SaveFileManager *saves = g_system->getSavefileManager();
	if (saves->exists(getSaveName(slot))) {
		Common::ScopedPtr<Common::InSaveFile> saveFile(
			saves->openForLoading(getSaveName(slot)));
		isLoaded = saveFile && load(*saveFile);
	} else {
		Common::File f;
		if (!f.open(Common::Path(getFileName(slot))))
			return TLOAD_MISSING;
		isLoaded = load(f);
	}

	if (isLoaded)
		return TLOAD_OK;
	warning("TownsWorldState: '%s' is damaged", getFileName(slot).c_str());
	reset();
	return TLOAD_DAMAGED;
}

bool TownsWorldState::save(int slot) const {
	Common::ScopedPtr<Common::OutSaveFile> f(
		g_system->getSavefileManager()->openForSaving(getSaveName(slot), false));
	if (!f)
		return false;

	for (int i = 0; i < TOWNS_WORLD_COUNT; ++i) {
		const auto &world = _monsters[i];
		for (const TownsMonster &monster : world)
			f->writeSint32LE(monster._x);
		for (const TownsMonster &monster : world)
			f->writeSint32LE(monster._y);
		for (const TownsMonster &monster : world)
			f->writeSint32LE(monster._hits);
		for (const TownsMonster &monster : world)
			f->writeSint32LE(monster._type);
		for (int unused = 0; unused < TOWNS_MAX_PEOPLE; ++unused)
			f->writeSint32LE(0);
		for (const TownsMonster &monster : world)
			f->writeSint32LE(monster._state);
	}
	for (int i = 0; i < kWorldObjects; ++i)
		f->writeByte(_objects[i] & 0xff);
	f->finalize();
	return !f->err();
}

void TownsWorldState::enterPlace(const TownsPlace &place) {
	Common::fill(_objects.begin() + kWorldObjects, _objects.end(), 0);

	for (int i = 0; i < TOWNS_MAX_PEOPLE; ++i) {
		TownsMonster &monster = _monsters[kPlace][i];
		const TownsPerson &person = place._people[i];
		monster = TownsMonster();
		monster._type = person._type;
		monster._x = person._x;
		monster._y = person._y;
		if (person._state >= TSTATE_DIALOG)
			monster._dialog = person._state - TSTATE_DIALOG;
		else
			monster._state = person._state;
		// One merchant stands below the map
		if (!isValid(monster))
			monster = TownsMonster();
	}

	for (const TownsObject *object = place._objects;
			object && object->_type != TOBJECT_NONE; ++object)
		setObject(kPlace, object->_x, object->_y, object->_type);
}

TownsMonster *TownsWorldState::findMonster(int world, int x, int y) {
	for (TownsMonster &monster : _monsters[world]) {
		if (monster._type != TMONSTER_NONE && monster._x == x && monster._y == y)
			return &monster;
	}
	return nullptr;
}

byte TownsWorldState::getObject(int world, int x, int y) const {
	return _objects[getObjectIndex(world, x, y)] & 0xff;
}

bool TownsWorldState::isAnimated(int world, int x, int y) const {
	return !(_objects[getObjectIndex(world, x, y)] & TOBJECT_NOT_ANIMATED);
}

void TownsWorldState::setObject(int world, int x, int y, int object) {
	_objects[getObjectIndex(world, x, y)] = object;
}

int TownsWorldState::getObjectIndex(int world, int x, int y) {
	assert(world >= 0 && world <= kPlace);
	return (world * TOWNS_MAP_SIZE + (y & (TOWNS_MAP_SIZE - 1))) * TOWNS_MAP_SIZE +
		(x & (TOWNS_MAP_SIZE - 1));
}

bool TownsWorldState::load(Common::SeekableReadStream &stream) {
	if (stream.size() != kFileSize)
		return false;

	for (int i = 0; i < TOWNS_WORLD_COUNT; ++i) {
		auto &world = _monsters[i];
		for (TownsMonster &monster : world)
			monster._x = stream.readSint32LE();
		for (TownsMonster &monster : world)
			monster._y = stream.readSint32LE();
		for (TownsMonster &monster : world)
			monster._hits = stream.readSint32LE();
		for (TownsMonster &monster : world)
			monster._type = stream.readSint32LE();
		stream.skip(TOWNS_MAX_PEOPLE * 4);
		for (TownsMonster &monster : world)
			monster._state = stream.readSint32LE();

		for (TownsMonster &monster : world) {
			if (!isValid(monster))
				monster = TownsMonster();
		}
	}
	for (int i = 0; i < kWorldObjects; ++i)
		_objects[i] = stream.readByte();
	return !stream.eos() && !stream.err();
}

bool TownsWorldState::isValid(const TownsMonster &monster) {
	return TownsMonsters::getInfo(monster._type) &&
		monster._x >= 0 && monster._x < TOWNS_MAP_SIZE &&
		monster._y >= 0 && monster._y < TOWNS_MAP_SIZE;
}

Common::String TownsWorldState::getFileName(int slot) {
	return Common::String::format("WORLD%d.UT2", slot + 1);
}

Common::String TownsWorldState::getSaveName(int slot) {
	return Common::String::format("%s-world%d.ut2",
		ConfMan.getActiveDomainName().c_str(), slot + 1);
}

} // namespace Data
} // namespace Ultima2
} // namespace Ultima
