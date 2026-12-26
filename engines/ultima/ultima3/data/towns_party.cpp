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

#include "ultima/ultima3/data/towns_party.h"

#include "common/textconsole.h"
#include "common/util.h"
#include "ultima/shared/fmt/fmtowns_resources.h"

namespace Ultima {
namespace Ultima3 {
namespace Data {

static const char *const REGISTER_FILE = "ROSTER.UT3";
static const char *const PLAYERS_FILE = "PLAYERS.UT3";
static const char *const PARTY_FILE = "PARTY.UT3";

static const char *const REGISTER_TITLE = "Roster data";
static const char *const PLAYERS_TITLE = "Player data";
static const char *const PARTY_TITLE = "Party data";

static void syncName(TownsTextFile &file, const Common::String &label, TownsCharacter &c) {
	file.syncText(label, c._name);
	if (c._name.size() > (uint)TOWNS_NAME_LENGTH)
		c._name = Common::String(c._name.c_str(), TOWNS_NAME_LENGTH);
}

bool TownsParty::hasFiles() {
	return TownsTextFile::exists(PLAYERS_FILE) && TownsTextFile::exists(REGISTER_FILE) &&
		TownsTextFile::exists(PARTY_FILE);
}

TownsLoadResult TownsParty::load() {
	*this = TownsParty();

	const TownsLoadResult result = loadRegister();
	if (result == TLOAD_OK)
		loadMembers();

	// Without their party the characters would stay locked
	for (TownsCharacter &c : _register)
		c._isMember = 0;
	if (_isFormed) {
		for (int slot : _slots)
			_register[slot]._isMember = 1;
	}
	if (_isDamaged) {
		for (const char *fileName : { REGISTER_FILE, PLAYERS_FILE, PARTY_FILE })
			TownsTextFile::backUp(fileName);
	}
	return result;
}

bool TownsParty::saveRegister() {
	TownsTextFile file;
	file.create(REGISTER_TITLE);
	for (int i = 0; i < TOWNS_REGISTER_SIZE; ++i) {
		syncName(file, Common::String::format("(%d)NAME", i), _register[i]);
		_register[i].synchronize(file);
	}
	return file.save(REGISTER_FILE);
}

bool TownsParty::saveParty() {
	TownsTextFile players;
	players.create(PLAYERS_TITLE);
	for (int i = 0; i < TOWNS_PARTY_SIZE; ++i) {
		players.syncNumber(Common::String::format("(%d)ID", i), _slots[i]);
		syncName(players, "  NAME", _members[i]);
		_members[i].synchronize(players);
	}

	TownsTextFile party;
	int size = _isFormed ? TOWNS_PARTY_SIZE : 0;
	party.create(PARTY_TITLE);
	synchronize(party, size);
	return players.save(PLAYERS_FILE) && party.save(PARTY_FILE);
}

const TownsCharacter &TownsParty::leader() const {
	for (const TownsCharacter &c : _members) {
		if (c.isAlive())
			return c;
	}
	return _members[0];
}

const TownsCharacter &TownsParty::character(int slot) const {
	assert(slot >= 0 && slot < TOWNS_REGISTER_SIZE);
	if (_isFormed) {
		for (int i = 0; i < TOWNS_PARTY_SIZE; ++i) {
			if (_slots[i] == slot)
				return _members[i];
		}
	}
	return _register[slot];
}

void TownsParty::setCharacter(int slot, const TownsCharacter &character) {
	assert(slot >= 0 && slot < TOWNS_REGISTER_SIZE && !_register[slot]._isMember);
	_register[slot] = character;
}

void TownsParty::form(const int *slots) {
	assert(!_isFormed);
	for (int i = 0; i < TOWNS_PARTY_SIZE; ++i) {
		_slots[i] = slots[i];
		_register[slots[i]]._isMember = 1;
		_members[i] = _register[slots[i]];
	}
	_isFormed = true;

	// The moves and the exotic arms stay as they are, like in the original
	_vehicle = TMONSTER_PARTY;
	_x = TownsWorld::kStartX;
	_y = TownsWorld::kStartY;
}

void TownsParty::disperse() {
	assert(_isFormed);
	for (int i = 0; i < TOWNS_PARTY_SIZE; ++i) {
		_register[_slots[i]] = _members[i];
		_register[_slots[i]]._isMember = 0;
		_members[i] = TownsCharacter();
		_slots[i] = 0;
	}
	_isFormed = false;
}

void TownsParty::swapMembers(int index1, int index2) {
	SWAP(_members[index1], _members[index2]);
	SWAP(_slots[index1], _slots[index2]);
}

TownsLoadResult TownsParty::loadRegister() {
	TownsTextFile file;
	const TownsLoadResult result = file.load(REGISTER_FILE, REGISTER_TITLE);
	if (result != TLOAD_OK) {
		_isDamaged = result == TLOAD_DAMAGED;
		return result;
	}

	for (int i = 0; i < TOWNS_REGISTER_SIZE; ++i) {
		TownsCharacter c;
		syncName(file, "", c);
		c.synchronize(file);
		if (file.isDamaged()) {
			warning("TownsParty: The register ends at character %d", i + 1);
			_isDamaged = true;
			return TLOAD_DAMAGED;
		}
		if (c.isEmpty())
			continue;
		if (c.isValid()) {
			_register[i] = c;
		} else {
			warning("TownsParty: Skipped invalid character %d", i + 1);
			_isDamaged = true;
		}
	}
	return TLOAD_OK;
}

void TownsParty::loadMembers() {
	TownsTextFile file;
	const TownsLoadResult partyResult = file.load(PARTY_FILE, PARTY_TITLE);
	int size = 0;
	if (partyResult == TLOAD_OK)
		synchronize(file, size);
	const bool isPartyRead = partyResult == TLOAD_OK && !file.isDamaged();

	const TownsLoadResult playersResult = file.load(PLAYERS_FILE, PLAYERS_TITLE);
	if (playersResult == TLOAD_OK) {
		for (TownsCharacter &c : _members) {
			int slot = 0;
			file.syncNumber("", slot);	// PARTY.UT3 has it as well
			syncName(file, "", c);
			c.synchronize(file);
		}
	}
	const bool isPlayersRead = playersResult == TLOAD_OK && !file.isDamaged();

	_isFormed = isPartyRead && isPlayersRead && size == TOWNS_PARTY_SIZE && isPartyValid();
	if (_isFormed)
		return;

	// A dispersed party has files, but no members
	if (partyResult == TLOAD_DAMAGED || playersResult == TLOAD_DAMAGED || size != 0 ||
			(partyResult == TLOAD_OK && !isPartyRead)) {
		warning("TownsParty: The party is damaged");
		_isDamaged = true;
	}
	for (int i = 0; i < TOWNS_PARTY_SIZE; ++i) {
		_members[i] = TownsCharacter();
		_slots[i] = 0;
	}
}

bool TownsParty::isPartyValid() const {
	for (int i = 0; i < TOWNS_PARTY_SIZE; ++i) {
		const int slot = _slots[i];
		if (slot < 0 || slot >= TOWNS_REGISTER_SIZE || _register[slot].isEmpty() ||
				_members[i].isEmpty() || !_members[i].isValid())
			return false;
		for (int j = 0; j < i; ++j) {
			if (_slots[j] == slot)
				return false;
		}
	}
	return _x >= 0 && _x < TOWNS_MAP_SIZE && _y >= 0 && _y < TOWNS_MAP_SIZE;
}

void TownsParty::synchronize(TownsTextFile &file, int &size) {
	// The language is a ScummVM setting here. The game is only saved in
	// Sosaria, so these are always the same.
	int language = Shared::FMTownsResources::isJapanese() ? 'J' : 'E';
	int isOutside = 1;
	int mapKind = TMAP_WORLD;

	file.syncLetter("MODE", _mode);
	file.syncLetter("LANGAGE", language);
	file.syncNumber("PLAYER", _vehicle);
	file.syncFlag("UNUSED", isOutside);
	file.syncNumber("MAP", mapKind);
	file.syncNumber("SCORE", _moves, 7);
	file.syncNumber("MEMBER", size);
	file.syncNumber("X", _x);
	file.syncNumber("Y", _y);
	for (int i = 0; i < TOWNS_PARTY_SIZE; ++i)
		file.syncNumber(Common::String::format("PLAYER%d", i + 1), _slots[i]);
	file.syncFlag("WEAPON", _canUseExoticArms);
	file.syncFlag("ARMOUR", _canUseExoticArmour);
	file.syncFlag("MAGIC", _canUseExotics);

	if (_vehicle != TMONSTER_HORSE && _vehicle != TMONSTER_SHIP)
		_vehicle = TMONSTER_PARTY;
}

} // namespace Data
} // namespace Ultima3
} // namespace Ultima
