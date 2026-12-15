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

#include "common/config-manager.h"
#include "common/file.h"
#include "common/savefile.h"
#include "common/system.h"
#include "wizardry/game/werdna_save.h"
#include "wizardry/game/werdna.h"
#include "wizardry/data/format/pascal_format.h"

namespace Wizardry {

namespace {

// Words of the record SHOPS 7 saves (PC-98 numbering)
enum {
	kWordWerdna = 0,           // 104 words: the character record
	kWordGroupCount = 104,     // globals 63-65
	kWordGroupMonster = 107,   // globals 66-68, -1 for none
	kWordGroupName = 110,      // globals 327-350: three string[15]
	kWordX = 135,              // MAZEX (8)
	kWordY = 136,              // MAZEY (7)
	kWordLevel = 137,          // MAZELEV (6)
	kWordFacing = 138,         // DIRECTIO (5)
	kWordWindowsOff = 139,     // 25: O)FF
	kWordPartyShown = 140,     // 24: S)TATUS
	kWordPreviousX = 141,      // globals 42, 41, 40: the square before
	kWordPreviousY = 142,
	kWordPreviousLevel = 143,
	kWordAcBonus = 144,        // 36
	kWordLight = 145,          // 35
	kWordIdentified = 146,     // 34
	kWordG30 = 147,
	kWordG69 = 148,
	kWordG70 = 149,
	kWordWallBlown = 150,      // 2059
	kWordItemFound = 153,      // 2012[1-5] at 154-158
	kWordBox = 164,            // 2017[1-19] at 165-183: the black box
	kWordGhostGone = 189,      // 2036[5]: RUNNER 51 lets Werdna be
	kWordFlags = 184,          // 2036[1-19] at 185-203
	kWordNoPatrols = 201,      // 2036[17]: RUNNER 58 brings no adventurers
	kWordInsectFumes = 202,    // 2036[18]: adventurers kept away on level 6
	kWordMark = 205,

	kRecordBytes = 412,
	kMark = 1787,
	kGroups = 3,
	kNameBytes = 16,

	// Words of the character record
	kCharStatus = 20,
	kCharItems = 30,           // eight items of four words
	kCharItemIdentified = 2
};

} // End of anonymous namespace

int WerdnaSaveGame::word(uint index) const {
	return READ_LE_INT16(_block + index * 2);
}

void WerdnaSaveGame::setWord(uint index, int value) {
	WRITE_LE_UINT16(_block + index * 2, (uint16)value);
}

WerdnaSaveGame WerdnaSaveGame::newGame() {
	WerdnaSaveGame game;
	game.setWerdna(Werdna::create());
	game.setPlace(Werdna::startPosition());
	game.setGroups(Common::Array<SummonedGroup>());
	game.setWindows(true, true);
	game.setWord(kWordG30, 1);
	game.setWord(kWordMark, kMark);
	return game;
}

bool WerdnaSaveGame::isNewGame() const {
	return _block[kWordWerdna * 2] == 0 || word(kWordWerdna + kCharStatus) != 0;
}

Character WerdnaSaveGame::werdna() const {
	byte record[Character::kRecordSize];
	memcpy(record, _block + kWordWerdna * 2, sizeof(record));

	// A record of an older version: SHOPS 7 clears word 2 of each item
	if (word(kWordMark) != kMark) {
		for (uint i = 0; i < Character::kMaxItems; ++i)
			WRITE_LE_UINT16(record + (kCharItems + i * 4 + kCharItemIdentified) * 2, 0);
	}

	Character c;
	c.load(record);
	return c;
}

void WerdnaSaveGame::setWerdna(const Character &werdna) {
	Character c = werdna;
	c.save(_block + kWordWerdna * 2);
}

MazeState WerdnaSaveGame::place() const {
	MazeState state;
	state.x = word(kWordX);
	state.y = word(kWordY);
	state.level = word(kWordLevel);
	state.facing = word(kWordFacing) & 3;
	state.lightDuration = word(kWordLight);
	state.monstersIdentified = word(kWordIdentified);
	state.acBonus = word(kWordAcBonus);
	state.previousX = word(kWordPreviousX);
	state.previousY = word(kWordPreviousY);
	state.previousLevel = word(kWordPreviousLevel);
	return state;
}

void WerdnaSaveGame::setPlace(const MazeState &state) {
	setWord(kWordX, state.x);
	setWord(kWordY, state.y);
	setWord(kWordLevel, state.level);
	setWord(kWordFacing, state.facing);
	setWord(kWordLight, state.lightDuration);
	setWord(kWordIdentified, state.monstersIdentified);
	setWord(kWordAcBonus, state.acBonus);

	setWord(kWordPreviousX, state.previousX);
	setWord(kWordPreviousY, state.previousY);
	setWord(kWordPreviousLevel, state.previousLevel);
}

bool WerdnaSaveGame::windowsShown() const {
	return word(kWordWindowsOff) == 0;
}

bool WerdnaSaveGame::partyShown() const {
	return word(kWordPartyShown) != 0;
}

void WerdnaSaveGame::setWindows(bool windows, bool party) {
	setWord(kWordWindowsOff, windows ? 0 : 1);
	setWord(kWordPartyShown, party ? 1 : 0);
}

bool WerdnaSaveGame::ghostGone() const {
	return word(kWordGhostGone) != 0;
}

bool WerdnaSaveGame::wallBlown() const {
	return word(kWordWallBlown) == 1;
}

void WerdnaSaveGame::setWallBlown() {
	setWord(kWordWallBlown, 1);
}

bool WerdnaSaveGame::noPatrols() const {
	return word(kWordNoPatrols) != 0;
}

int WerdnaSaveGame::insectFumes() const {
	return word(kWordInsectFumes);
}

void WerdnaSaveGame::setInsectFumes(int count) {
	setWord(kWordInsectFumes, count);
}

int WerdnaSaveGame::flag(uint element) const {
	return (element >= 1 && element <= kFlagCount) ? word(kWordFlags + element) : 0;
}

void WerdnaSaveGame::setFlag(uint element, int value) {
	if (element >= 1 && element <= kFlagCount)
		setWord(kWordFlags + element, value);
}

int WerdnaSaveGame::boxItem(uint place) const {
	return (place >= 1 && place <= kBoxPlaces) ? word(kWordBox + place) : 0;
}

void WerdnaSaveGame::setBoxItem(uint place, int id) {
	if (place >= 1 && place <= kBoxPlaces)
		setWord(kWordBox + place, id);
}

int WerdnaSaveGame::itemFound(uint item) const {
	return (item >= 1 && item <= kFoundItemCount) ? word(kWordItemFound + item) : kItemMissing;
}

void WerdnaSaveGame::setItemFound(uint item, int state) {
	if (item >= 1 && item <= kFoundItemCount)
		setWord(kWordItemFound + item, state);
}

int WerdnaSaveGame::global(uint number) const {
	switch (number) {
	case 30:
		return word(kWordG30);
	case 69:
		return word(kWordG69);
	case 70:
		return word(kWordG70);
	default:
		return 0;
	}
}

void WerdnaSaveGame::setGlobal(uint number, int value) {
	if (number == 30)
		setWord(kWordG30, value);
	else if (number == 69)
		setWord(kWordG69, value);
	else if (number == 70)
		setWord(kWordG70, value);
}

Common::Array<SummonedGroup> WerdnaSaveGame::groups() const {
	// No counts: no groups summoned yet
	Common::Array<SummonedGroup> groups;
	bool any = false;
	for (int i = 0; i < kGroups; ++i)
		any = any || word(kWordGroupCount + i) > 0;
	if (!any)
		return groups;

	for (int i = 0; i < kGroups; ++i) {
		SummonedGroup g;
		g.monster = word(kWordGroupMonster + i);
		g.count = MAX(0, word(kWordGroupCount + i));
		const byte *name = _block + kWordGroupName * 2 + i * kNameBytes;
		g.name = Common::String((const char *)name + 1, MIN<int>(name[0], kNameBytes - 1));
		groups.push_back(g);
	}
	return groups;
}

void WerdnaSaveGame::setGroups(const Common::Array<SummonedGroup> &groups) {
	for (int i = 0; i < kGroups; ++i) {
		const bool present = i < (int)groups.size();
		setWord(kWordGroupCount + i, present ? groups[i].count : 0);
		setWord(kWordGroupMonster + i, present ? groups[i].monster : -1);

		byte *name = _block + kWordGroupName * 2 + i * kNameBytes;
		memset(name, 0, kNameBytes);
		if (present) {
			const uint length = MIN<uint>(groups[i].name.size(), kNameBytes - 1);
			name[0] = length;
			memcpy(name + 1, groups[i].name.c_str(), length);
		}
	}
}

void WerdnaSaveGame::setBlock(const byte *block) {
	memcpy(_block, block, kBlockSize);
	// SHOPS 7 writes only the record; the rest of the block is zero
	memset(_block + kRecordBytes, 0, kBlockSize - kRecordBytes);
}

Common::Array<byte> WerdnaSaveGame::makeLevelState(const MazeLevel *level, const Common::Array<byte> &record) {
	// RUNNER 87 drops its own copy of the level
	Common::Array<byte> state;
	state.resize(kLevelStateSize, 0);
	if (!record.empty())
		memcpy(state.data(), record.data(), MIN(record.size(), state.size()));
	if (level)
		PascalFormat::writeLevel(*level, state.data());
	return state;
}

bool WerdnaSaveGame::readLevelState(MazeLevel &level) const {
	if (_levelState.size() < MazeLevel::kRecordSize)
		return false;
	PascalFormat::readLevel(_levelState.data(), level);
	return true;
}

Common::String WerdnaSaveFile::copyName() {
	return ConfMan.getActiveDomainName() + ".werdna";
}

bool WerdnaSaveFile::open() {
	_data.clear();

	Common::SaveFileManager *saves = g_system->getSavefileManager();
	Common::SeekableReadStream *in = nullptr;
	Common::File file;
	if (saves->exists(copyName()))
		in = saves->openForLoading(copyName());
	else if (file.open("WERDNA.DATA"))
		in = &file;

	if (in) {
		_data.resize(kBlocks * WerdnaSaveGame::kBlockSize);
		const uint32 got = in->read(_data.data(), _data.size());
		memset(_data.data() + got, 0, _data.size() - got);
		if (in != &file)
			delete in;
		return true;
	}

	// No file: every slot empty, as on a new diskette
	_data.resize(kBlocks * WerdnaSaveGame::kBlockSize, 0);
	return false;
}

bool WerdnaSaveFile::flush() const {
	// Not compressed: it is the original's file, for its tools too
	Common::OutSaveFile *out = g_system->getSavefileManager()->openForSaving(copyName(), false);
	if (!out)
		return false;
	out->write(_data.data(), _data.size());
	out->finalize();
	const bool ok = !out->err();
	delete out;
	return ok;
}

const byte *WerdnaSaveFile::slotBlock(int slot) const {
	return _data.data() + (slot - 1) * WerdnaSaveGame::kBlockSize;
}

bool WerdnaSaveFile::read(int slot, WerdnaSaveGame &game) const {
	if (slot < 1 || slot > kSlots || _data.empty())
		return false;

	game.setBlock(slotBlock(slot));
	Common::Array<byte> state;
	if (game.place().level == WerdnaSaveGame::kLevelStateLevel) {
		const byte *src = _data.data() + (6 + 2 * slot) * WerdnaSaveGame::kBlockSize;
		state.resize(WerdnaSaveGame::kLevelStateSize);
		memcpy(state.data(), src, state.size());
	}
	game.setLevelState(state);
	return true;
}

bool WerdnaSaveFile::write(int slot, const WerdnaSaveGame &game) {
	if (slot < 1 || slot > kSlots || _data.empty())
		return false;

	memcpy(_data.data() + (slot - 1) * WerdnaSaveGame::kBlockSize, game.block(), WerdnaSaveGame::kBlockSize);
	const Common::Array<byte> &state = game.levelState();
	if (game.place().level == WerdnaSaveGame::kLevelStateLevel && state.size() == WerdnaSaveGame::kLevelStateSize)
		memcpy(_data.data() + (6 + 2 * slot) * WerdnaSaveGame::kBlockSize, state.data(), state.size());
	return flush();
}

bool WerdnaSaveFile::move(int from, int to) {
	if (from < 1 || from > kSlots || to < 1 || to > kSlots || _data.empty())
		return false;
	if (from == to)
		return true;

	// SHOPS 14: the save game and both blocks of its level-5 state
	const uint size = WerdnaSaveGame::kBlockSize;
	memmove(_data.data() + (to - 1) * size, _data.data() + (from - 1) * size, size);
	memmove(_data.data() + (6 + 2 * to) * size, _data.data() + (6 + 2 * from) * size, 2 * size);
	return flush();
}

bool WerdnaSaveFile::wipeGames() {
	if (_data.empty())
		return false;
	memset(_data.data(), 0, kSlots * WerdnaSaveGame::kBlockSize);
	return flush();
}

} // End of namespace Wizardry
