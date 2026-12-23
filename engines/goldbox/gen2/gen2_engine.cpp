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


#include "goldbox/gen2/gen2_engine.h"
#include "common/endian.h"
#include "common/ptr.h"
#include "common/stream.h"
#include "goldbox/data/adnd_character.h"
#include "goldbox/ecl/ecl_memory.h"
#include "goldbox/ecl/game_config.h"
#include "goldbox/game_profile.h"
#include "goldbox/gen2/gen2_saves.h"
#include "goldbox/gen2/gen2_vm_layout.h"

namespace Goldbox {
namespace Gen2 {

namespace {

// SAVGAMx.DAT: the data disk, the world, data and heap banks as words, the
// script where the game keeps it, then the party position (5 bytes), the
// previous and current interface state, three wall sets (two words each), the
// party size and eight file names (String[40]).
const uint32 kWorldWords = 0x400;
const uint32 kDatWords = 0x400;
const uint32 kHeapWords = 0x200;
const uint32 kNameSize = 41;
const uint32 kNamesSize = 8 * kNameSize;
const uint16 kDiskCell = 0x7F12;

// The interface states of the save tail.
const uint8 kInterfaceCamping = 2;
const uint8 kInterfaceIndoors = 4;

uint32 tailOffset(const SaveFormat &format) {
	return 1 + 2 * (kWorldWords + kDatWords + kHeapWords) + format.scriptSize;
}

uint32 gameFileSize(const SaveFormat &format) {
	return tailOffset(format) + kSaveTailSize + 1 + kNamesSize;
}

char upperSlot(char slot) {
	return (slot >= 'a' && slot <= 'z') ? (char)(slot - 'a' + 'A') : slot;
}

} // namespace

Gen2Engine::Gen2Engine(OSystem *syst, const GoldboxGameDescription *gameDesc) :
		Classic::ClassicEngine(syst, gameDesc) {
}

bool Gen2Engine::buildGameFile(char slot, Common::Array<byte> &out) const {
	const ECL::AddressSpace *mem = getEclMemory();
	if (!mem)
		return false;
	const SaveFormat &format = saveFormat();
	out.resize(gameFileSize(format));
	byte *p = out.data();

	const uint8 area = getDaxManager().getGameArea();
	*p++ = area ? area : 1;
	const struct { uint16 start; uint32 words; } kBanks[] = {
		{ kWorldBankStart, kWorldWords }, { kDatBankStart, kDatWords },
		{ kHeapBankStart, kHeapWords }
	};
	for (uint b = 0; b < ARRAYSIZE(kBanks); ++b) {
		for (uint32 i = 0; i < kBanks[b].words; ++i) {
			const uint16 value = mem->readCell((uint16)(kBanks[b].start + i));
			*p++ = value & 0xFF;
			*p++ = value >> 8;
		}
	}
	// The data bank repeats the data disk.
	byte *disk = out.data() + 1 + 2 * (kWorldWords + kDiskCell - kDatBankStart);
	disk[0] = out[0];
	disk[1] = 0;
	for (uint32 i = 0; i < format.scriptSize; ++i)
		*p++ = mem->read8((uint16)(kScriptStart + i));

	memcpy(p, _savedTail.size() == kSaveTailSize ? _savedTail.data()
		: format.newGameTail, kSaveTailSize);
	if (_eclVm->getScriptId() != 0xFF && !_resumeSavedGame)
		buildSaveTail(p);
	p += kSaveTailSize;

	*p++ = (byte)_party.size();
	if (_savedNames.size() == kNamesSize)
		memcpy(p, _savedNames.data(), kNamesSize);
	else
		memset(p, 0, kNamesSize);
	for (uint i = 0; i < _party.size() && i < 8; ++i) {
		const Common::String base = Common::String::format("CHRDAT%c%u", slot, i + 1);
		p[i * kNameSize] = (byte)base.size();
		memcpy(p + i * kNameSize + 1, base.c_str(), base.size());
	}
	return true;
}

void Gen2Engine::buildSaveTail(byte *tail) const {
	const ECL::AddressSpace *mem = getEclMemory();
	const ECL::EclLayoutAccess layout = profile().gameConfig().getLayoutAccess();
	tail[0] = mem->read8(layout.vmGlobalField(kVmGlobalFieldDungeonX).vmAddr);
	tail[1] = mem->read8(layout.vmGlobalField(kVmGlobalFieldDungeonY).vmAddr);
	tail[2] = (mem->read8(layout.vmGlobalField(kVmGlobalFieldDungeonDir).vmAddr) & 3) * 2;
	tail[3] = mem->read8(layout.vmGlobalField(kVmGlobalFieldMapWallType).vmAddr);
	tail[4] = mem->read8(layout.vmGlobalField(kVmGlobalFieldMapSquareInfo).vmAddr);
	tail[5] = kInterfaceIndoors;
	tail[6] = getGameState() == GS_CAMPING ? kInterfaceCamping : kInterfaceIndoors;
	for (int slot = 1; slot <= 3; ++slot) {
		// Only the first slot of a set names it.
		const Classic::ClassicEngineHost::WallSetRuntimeState &walls =
			_eclHost->wallSetState(slot);
		const bool named = walls.loaded && walls.chunkIndex == 0;
		byte *entry = tail + 7 + (slot - 1) * 4;
		WRITE_LE_UINT16(entry, named ? walls.walldefBlockId : 0xFFFF);
		WRITE_LE_UINT16(entry + 2, named ? slot : 0xFFFF);
	}
}

void Gen2Engine::restoreMap() {
	const ECL::AddressSpace *mem = getEclMemory();
	const VmLayout &layout = profile().gameConfig().getVmLayout();
	if (mem->read8(layout.field(kVmFieldIndoorModeFlag).vmAddr) == 0)
		return;
	const byte *walls = _savedTail.data() + 7;
	if ((int16)READ_LE_UINT16(walls) > 0)
		_eclHost->loadGeoBlock(mem->read8(layout.field(kVmFieldGeoBlockId).vmAddr));
	for (int i = 0; i < 3; ++i) {
		const int16 set = (int16)READ_LE_UINT16(walls + i * 4);
		if (set > 0)
			_eclHost->loadWallSet((uint8)set, walls[i * 4 + 2]);
	}
}

bool Gen2Engine::saveGameSlotX86(char slotLetter, Common::String &errorMessage) {
	const char slot = upperSlot(slotLetter);
	if (slot < 'A' || slot > 'J') {
		errorMessage = "Invalid save slot";
		return false;
	}
	const Common::Path dir = resolveSavePath();
	const char *const ext = saveFormat().partyExt;

	uint n = 1;
	for (Common::List<Data::PlayerCharacter *>::const_iterator it = _party.begin();
			it != _party.end(); ++it, ++n) {
		Data::ADnDCharacter *pc = dynamic_cast<Data::ADnDCharacter *>(*it);
		const Common::String base = Common::String::format("CHRDAT%c%u", slot, n);
		if (!pc || !saveCharacterFiles(dir, base, ext, *pc)) {
			errorMessage = Common::String::format("Cannot write %s%s", base.c_str(), ext);
			return false;
		}
	}

	Common::Array<byte> data;
	if (!buildGameFile(slot, data)) {
		errorMessage = "The game state is not ready";
		return false;
	}
	Common::ScopedPtr<Common::WriteStream> out(
		findFile(dir, saveFileName(slot)).createWriteStream());
	if (!out || out->write(data.data(), data.size()) != data.size()) {
		errorMessage = Common::String::format("Cannot write %s", saveFileName(slot).c_str());
		return false;
	}
	return true;
}

bool Gen2Engine::saveGameSlotAs(char slotLetter, Common::Platform platform,
		Common::Path &savePath, Common::String &errorMessage) {
	if (platform != Common::kPlatformDOS) {
		errorMessage = "The saves are DOS only";
		return false;
	}
	savePath = resolveSavePath();
	return saveGameSlotX86(slotLetter, errorMessage);
}

bool Gen2Engine::loadGameSlotX86(char slotLetter, Common::String &errorMessage) {
	const char slot = upperSlot(slotLetter);
	ECL::AddressSpace *mem = getEclMemory();
	if (!mem) {
		errorMessage = "The game state is not ready";
		return false;
	}
	const SaveFormat &format = saveFormat();
	const uint32 fileSize = gameFileSize(format);
	const Common::Path dir = resolveSavePath();
	const Common::String fileName = saveFileName(slot);
	Common::FSNode node = findFile(dir, fileName);
	Common::ScopedPtr<Common::SeekableReadStream> in(
		node.exists() ? node.createReadStream() : nullptr);
	if (!in) {
		errorMessage = Common::String::format("Cannot open %s", fileName.c_str());
		return false;
	}
	if (in->size() != (int64)fileSize) {
		errorMessage = Common::String::format("%s has %d bytes instead of %u",
			fileName.c_str(), (int)in->size(), fileSize);
		return false;
	}
	Common::Array<byte> data(fileSize);
	if (in->read(data.data(), fileSize) != fileSize) {
		errorMessage = Common::String::format("Cannot read %s", fileName.c_str());
		return false;
	}

	const byte *tail = data.data() + tailOffset(format);
	const uint8 partyCount = tail[kSaveTailSize];
	const byte *names = tail + kSaveTailSize + 1;
	if (partyCount > 8) {
		errorMessage = Common::String::format("%s lists %u characters",
			fileName.c_str(), partyCount);
		return false;
	}

	// Every character first, so a bad save leaves the running game as it was.
	Common::Array<Data::ADnDCharacter *> loaded;
	for (uint i = 0; i < partyCount; ++i) {
		const byte *entry = names + i * kNameSize;
		const Common::String base((const char *)entry + 1, MIN<uint>(entry[0], 40));
		if (!findFile(dir, base + format.partyExt).exists())
			continue; // as the original, a missing member is left out
		Data::ADnDCharacter *pc = loadCharacterFiles(dir, base, format.partyExt, errorMessage);
		if (!pc) {
			for (uint j = 0; j < loaded.size(); ++j)
				delete loaded[j];
			return false;
		}
		loaded.push_back(pc);
	}

	const uint8 disk = data[0];
	getDaxManager().setGameArea(disk <= 15 ? disk : 0);
	mem->clearScript();
	const byte *p = data.data() + 1;
	const struct { uint16 start; uint32 words; } kBanks[] = {
		{ kWorldBankStart, kWorldWords }, { kDatBankStart, kDatWords },
		{ kHeapBankStart, kHeapWords }
	};
	for (uint b = 0; b < ARRAYSIZE(kBanks); ++b) {
		for (uint32 i = 0; i < kBanks[b].words; ++i, p += 2)
			mem->writeCell((uint16)(kBanks[b].start + i), READ_LE_UINT16(p));
	}
	if (format.scriptSize)
		mem->loadBytes(kScriptStart, Common::Span<const uint8>(p, format.scriptSize));
	_savedTail = Common::Array<byte>(tail, kSaveTailSize);
	_savedNames = Common::Array<byte>(names, kNamesSize);

	ECL::EclLayoutAccess layout = profile().gameConfig().getLayoutAccess();
	mem->write8(layout.vmGlobalField(kVmGlobalFieldDungeonX).vmAddr, tail[0]);
	mem->write8(layout.vmGlobalField(kVmGlobalFieldDungeonY).vmAddr, tail[1]);
	mem->write8(layout.vmGlobalField(kVmGlobalFieldDungeonDir).vmAddr, (tail[2] / 2) & 3);
	mem->write8(layout.vmGlobalField(kVmGlobalFieldMapWallType).vmAddr, tail[3]);
	mem->write8(layout.vmGlobalField(kVmGlobalFieldMapSquareInfo).vmAddr, tail[4]);

	setSelectedCharacter(nullptr);
	setTargetCharacter(nullptr);
	for (Common::List<Data::PlayerCharacter *>::iterator it = _party.begin();
			it != _party.end(); ++it)
		delete *it;
	_party.clear();
	for (uint i = 0; i < loaded.size(); ++i)
		_party.push_back(loaded[i]);
	if (!_party.empty())
		setSelectedCharacter(_party.front());
	mem->write8(layout.vmGlobalField(kVmGlobalFieldPartyCount).vmAddr,
		(uint8)_party.size());

	// LoadGame goes back to the party menu; the script starts from there.
	_eclHost->abandonOperations();
	rebuildAfterLoad(GS_START_MENU, false);
	restoreMap();
	_resumeSavedGame = true;
	return true;
}

bool Gen2Engine::isSaveSlotUsed(char slotLetter) const {
	return findFile(resolveSavePath(), saveFileName(upperSlot(slotLetter))).exists();
}

Common::String Gen2Engine::saveFileName(char slotLetter) const {
	return Common::String::format("SAVGAM%c.DAT", slotLetter);
}

Common::String Gen2Engine::rosterListFile() const {
	return Common::String();
}

Data::ADnDCharacter *Gen2Engine::loadRosterCharacter(const Common::Path &savePath,
		const Common::String &base, Common::String &errorMessage) {
	return loadCharacterFiles(savePath, base, saveFormat().rosterExt, errorMessage);
}

bool Gen2Engine::saveNewCharacter(Data::ADnDCharacter *character,
		const Common::Path &savePath) {
	return character && saveCharacterFiles(savePath,
		characterFileBase(character->name), saveFormat().rosterExt, *character);
}

bool Gen2Engine::listRoster(const Common::Path &dir,
		Common::StringArray &names) const {
	Common::FSList files;
	listFiles(dir, saveFormat().rosterExt, files);
	for (uint i = 0; i < files.size(); ++i)
		names.push_back(fileBase(files[i].getName()));
	return true;
}

bool Gen2Engine::rosterCharacterExists(const Common::String &name) const {
	return findFile(resolveSavePath(),
		characterFileBase(name) + saveFormat().rosterExt).exists();
}

void Gen2Engine::removeRosterCharacter(const Common::String &name) {
	const Common::Path dir = resolveSavePath();
	const Common::String base = characterFileBase(name);
	removeFile(dir, base + saveFormat().rosterExt);
	removeSideFiles(dir, base);
}

bool Gen2Engine::partyCommandAvailable(char command) const {
	// Changing class comes next.
	return command != 'H';
}

void Gen2Engine::startOver() {
	_eclHost->abandonOperations();
	_eclHost->closeBigPicture();
	setTargetCharacter(nullptr);
	while (!_party.empty()) {
		if (!_eclHost->removeLoadedCharacter(_party.front()))
			break;
	}
	setSelectedCharacter(nullptr);
	getTreasurePool().clear();

	_savedTail.clear();
	_savedNames.clear();
	getDaxManager().setGameArea(0);
	_eclVm->getMemory().clear();
	_eclVm->loadProgramFromMemory(0xFF); // no script
	_mapRuntimeNeedsInit = false;
	_mapRuntimeReady = false;
	_newEclPhase = kNewEclIdle;
	_campEntryPending = false;
	_travelPending = false;
	_dungeonMove = DungeonMoveState();
	initGameDefaults();
	rebuildAfterLoad(GS_START_MENU, false);
}

} // namespace Gen2
} // namespace Goldbox
