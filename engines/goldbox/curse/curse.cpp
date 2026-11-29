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

#include "goldbox/curse/curse.h"
#include "common/file.h"
#include "goldbox/curse/curse_console.h"
#include "goldbox/curse/curse_frames.h"
#include "goldbox/curse/curse_saves.h"
#include "goldbox/curse/data/curse_character.h"
#include "goldbox/curse/views/dialogs/curse_character_profile.h"
#include "goldbox/curse/views/views.h"
#include "goldbox/events.h"
#include "goldbox/game_factory.h"
#include "goldbox/gfx/backend/gfx_backend.h"
#include "goldbox/gfx/icon_manager.h"

namespace Goldbox {
namespace Curse {

CurseEngine::CurseEngine(OSystem *syst, const GoldboxGameDescription *gameDesc) :
		Classic::ClassicEngine(syst, gameDesc) {
	setProfile(&_curseProfile);
}

CurseEngine::~CurseEngine() {
	delete _views;
}

GUI::Debugger *CurseEngine::getConsole() {
	return new Console();
}

bool CurseEngine::initializeGameData() {
	Common::File items;
	if (!items.open("items")) {
		warning("Cannot open the ITEMS file");
		return false;
	}
	Engine::gItemProps.load(items);
	items.close();

	if (!_strings.load(profile().stringsFile()))
		error("Failed to open %s", profile().stringsFile());
	return true;
}

bool CurseEngine::loadGameAssets() {
	Surface::setupPalette();

	// DAX families by data disk.
	static const uint16 kAllAreas = 0x7E;  // areas 1-6
	static const uint16 kTownAreas = 0x7C; // areas 2-6
	static const Data::DaxFileManager::Family kFamilies[] = {
		{ Data::DaxFamily::k8x8d, kAllAreas },
		{ Data::DaxFamily::kDungcom, 0 },
		{ Data::DaxFamily::kRandcom, 0 },
		{ Data::DaxFamily::kWildcom, 0 },
		{ Data::DaxFamily::kTiles, 0 },
		{ Data::DaxFamily::kSky, 0 },
		{ Data::DaxFamily::kGeo, kTownAreas },
		{ Data::DaxFamily::kPic, kAllAreas },
		{ Data::DaxFamily::kBigpic, 0x46 }, // areas 1, 2, 6
		{ Data::DaxFamily::kCPic, kAllAreas },
		{ Data::DaxFamily::kMonCha, kAllAreas },
		{ Data::DaxFamily::kMonItm, kAllAreas },
		{ Data::DaxFamily::kMonSpc, kAllAreas },
		{ Data::DaxFamily::kItem, kAllAreas },
		{ Data::DaxFamily::kSprit, kAllAreas },
		{ Data::DaxFamily::kWalldef, kTownAreas },
		{ Data::DaxFamily::kEcl, kAllAreas },
		{ Data::DaxFamily::kBody, kTownAreas },
		{ Data::DaxFamily::kHead, kTownAreas },
		{ Data::DaxFamily::kTitle, 0 },
		{ Data::DaxFamily::kCBody, 0 },
		{ Data::DaxFamily::kCHead, 0 },
		{ Data::DaxFamily::kComSpr, 0 }
	};
	getDaxManager().setFamilies(kFamilies, ARRAYSIZE(kFamilies));

	_iconManager = new Gfx::IconManager();
	_font = getGfx().createFont(getDaxManager());
	getGfx().loadArtwork();
	// The symbols: slot 4 from 8X8D block 202 (up to symbol 295, the border
	// glyphs), slot 0 from 203.
	initFixedTileCacheSlots(202, 203, 295);
	return true;
}

void CurseEngine::createViews() {
	_views = new Views::Views();
}

void CurseEngine::initGameDefaults() {
	if (!_eclVm)
		return;

	ECL::AddressSpace &mem = _eclVm->getMemory();
	ECL::EclLayoutAccess layout = profile().gameConfig().getLayoutAccess();

	// InitializeGame's values the party menu needs: no party, no picture,
	// the start position (7,13 facing north) and the script start.
	mem.write8(layout.vmGlobalField(kVmGlobalFieldDungeonX).vmAddr, 7);
	mem.write8(layout.vmGlobalField(kVmGlobalFieldDungeonY).vmAddr, 13);
	mem.write8(layout.vmGlobalField(kVmGlobalFieldDungeonDir).vmAddr, 0);
	mem.write8(layout.vmGlobalField(kVmGlobalFieldMapWallType).vmAddr, 1);
	mem.write8(layout.vmGlobalField(kVmGlobalFieldPartyCount).vmAddr, 0);
	mem.write8(layout.vmGlobalField(kVmGlobalFieldPictureHeadId).vmAddr, 0xFF);
	mem.write8(layout.vmField(kVmFieldGameSpeed).vmAddr, 1);
	mem.write8(layout.vmField(kVmFieldIndoorModeFlag).vmAddr, 1);
	mem.write8(layout.runtimeField(ECL::kEclRuntimeGameState),
		static_cast<uint8>(GS_START_MENU));
	if (g_events) {
		g_events->postEclStateMessage(EclVmMessage::ST_GAME_STATE,
			static_cast<uint16>(GS_START_MENU), EclVmMessage::VT_UINT8);
	}
	mem.write16LE(layout.runtimeField(ECL::kEclRuntimePc),
		profile().gameConfig().getScriptVmStart());

	_legacySharedState.byteGameState = GS_START_MENU;
	_legacySharedState.boolStateLoaded = false;
	_legacySharedState.byteMapId = 0;
	_legacySharedState.byteMenuStatus = 0;
	_legacySharedState.ptrCharacter = nullptr;
	_legacySharedState.boolSuspendFlag = false;
	_legacySharedState.bool3dRedraw = false;
	_legacySharedState.boolPictureReady = false;
}

Classic::LocationKind CurseEngine::classifyLocation(uint8 eclId,
		uint8 view3dFlag) const {
	// The overland map comes with the scripts.
	(void)eclId;
	(void)view3dFlag;
	return Classic::LocationKind::Dungeon;
}

namespace {

// FixMain's data disk for play (the demo plays from disk 1, script 82).
const uint8 kPlayDisk = 2;
const uint8 kFirstScript = 1;

// SAVGAMx.DAT: the data disk, the world, data and heap banks as words, the
// script, then the party position (5 bytes), the previous and current
// interface state, three wall sets (two words each), the party size and
// eight file names (String[40]).
const uint32 kWorldWords = 0x400;
const uint32 kDatWords = 0x400;
const uint32 kHeapWords = 0x200;
const uint32 kTailOffset = 1 + 2 * (kWorldWords + kDatWords + kHeapWords) + kScriptSize;
const uint32 kTailSize = 5 + 2 + 12;
const uint32 kNameSize = 41;
const uint32 kNamesSize = 8 * kNameSize;
const uint32 kGameFileSize = kTailOffset + kTailSize + 1 + kNamesSize;

char upperSlot(char slot) {
	return (slot >= 'a' && slot <= 'z') ? (char)(slot - 'a' + 'A') : slot;
}

} // namespace

bool CurseEngine::buildGameFile(char slot, Common::Array<byte> &out) const {
	const ECL::AddressSpace *mem = getEclMemory();
	if (!mem)
		return false;
	out.resize(kGameFileSize);
	byte *p = out.data();

	const uint8 area = getDaxManager().getGameArea();
	*p++ = area ? area : 1;
	const struct { uint16 start; uint32 words; } kBanks[] = {
		{ kWorldBankStart, kWorldWords }, { kDatBankStart, kDatWords },
		{ kHeapBankStart, kHeapWords }
	};
	for (uint b = 0; b < ARRAYSIZE(kBanks); ++b) {
		for (uint32 i = 0; i < kBanks[b].words; ++i) {
			*p++ = mem->read8((uint16)(kBanks[b].start + i));
			*p++ = 0;
		}
	}
	for (uint32 i = 0; i < kScriptSize; ++i)
		*p++ = mem->read8((uint16)(kScriptStart + i));

	if (_savedTail.size() == kTailSize) {
		memcpy(p, _savedTail.data(), kTailSize);
	} else {
		// A new game: the position, no interface state, the first wall set
		// in slot 1 and the other two empty.
		static const byte kNewTail[kTailSize] = {
			7, 13, 0, 0, 0, 0, 0, 0, 0, 1, 0,
			0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF
		};
		memcpy(p, kNewTail, kTailSize);
	}
	p += kTailSize;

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

bool CurseEngine::saveGameSlotX86(char slotLetter, Common::String &errorMessage) {
	const char slot = upperSlot(slotLetter);
	if (slot < 'A' || slot > 'J') {
		errorMessage = "Invalid save slot";
		return false;
	}
	const Common::Path dir = resolveSavePath();

	uint n = 1;
	for (Common::List<Data::PlayerCharacter *>::const_iterator it = _party.begin();
			it != _party.end(); ++it, ++n) {
		CurseCharacter *pc = dynamic_cast<CurseCharacter *>(*it);
		const Common::String base = Common::String::format("CHRDAT%c%u", slot, n);
		if (!pc || !saveCharacterFiles(dir, base, kPartyExt, *pc)) {
			errorMessage = Common::String::format("Cannot write %s%s", base.c_str(), kPartyExt);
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

bool CurseEngine::saveGameSlotAs(char slotLetter, Common::Platform platform,
		Common::Path &savePath, Common::String &errorMessage) {
	if (platform != Common::kPlatformDOS) {
		errorMessage = "Curse saves are DOS only";
		return false;
	}
	savePath = resolveSavePath();
	return saveGameSlotX86(slotLetter, errorMessage);
}

bool CurseEngine::loadGameSlotX86(char slotLetter, Common::String &errorMessage) {
	const char slot = upperSlot(slotLetter);
	ECL::AddressSpace *mem = getEclMemory();
	if (!mem) {
		errorMessage = "The game state is not ready";
		return false;
	}
	const Common::Path dir = resolveSavePath();
	const Common::String fileName = saveFileName(slot);
	Common::FSNode node = findFile(dir, fileName);
	Common::ScopedPtr<Common::SeekableReadStream> in(
		node.exists() ? node.createReadStream() : nullptr);
	if (!in) {
		errorMessage = Common::String::format("Cannot open %s", fileName.c_str());
		return false;
	}
	if (in->size() != (int64)kGameFileSize) {
		errorMessage = Common::String::format("%s has %d bytes instead of %u",
			fileName.c_str(), (int)in->size(), kGameFileSize);
		return false;
	}
	Common::Array<byte> data(kGameFileSize);
	if (in->read(data.data(), kGameFileSize) != kGameFileSize) {
		errorMessage = Common::String::format("Cannot read %s", fileName.c_str());
		return false;
	}

	const byte *tail = data.data() + kTailOffset;
	const uint8 partyCount = tail[kTailSize];
	const byte *names = tail + kTailSize + 1;
	if (partyCount > 8) {
		errorMessage = Common::String::format("%s lists %u characters",
			fileName.c_str(), partyCount);
		return false;
	}

	// Every character first, so a bad save leaves the running game as it was.
	Common::Array<CurseCharacter *> loaded;
	for (uint i = 0; i < partyCount; ++i) {
		const byte *entry = names + i * kNameSize;
		const Common::String base((const char *)entry + 1, MIN<uint>(entry[0], 40));
		if (!findFile(dir, base + kPartyExt).exists())
			continue; // as the original, a missing member is left out
		CurseCharacter *pc = loadCharacterFiles(dir, base, kPartyExt, errorMessage);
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
			mem->write8((uint16)(kBanks[b].start + i), p[0]);
	}
	mem->loadBytes(kScriptStart, Common::Span<const uint8>(p, kScriptSize));
	_savedTail = Common::Array<byte>(tail, kTailSize);
	_savedNames = Common::Array<byte>(names, kNamesSize);

	ECL::EclLayoutAccess layout = profile().gameConfig().getLayoutAccess();
	mem->write8(layout.vmGlobalField(kVmGlobalFieldDungeonX).vmAddr, tail[0]);
	mem->write8(layout.vmGlobalField(kVmGlobalFieldDungeonY).vmAddr, tail[1]);
	mem->write8(layout.vmGlobalField(kVmGlobalFieldDungeonDir).vmAddr, (tail[2] / 2) & 3);
	mem->write8(layout.vmGlobalField(kVmGlobalFieldMapWallType).vmAddr, tail[3]);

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

	// The scripts come later: the party goes back to the party menu.
	rebuildAfterLoad(GS_START_MENU, false);
	return true;
}

bool CurseEngine::isSaveSlotUsed(char slotLetter) const {
	return findFile(resolveSavePath(), saveFileName(upperSlot(slotLetter))).exists();
}

Common::String CurseEngine::saveFileName(char slotLetter) const {
	return Common::String::format("SAVGAM%c.DAT", slotLetter);
}

Common::String CurseEngine::rosterListFile() const {
	return Common::String();
}

Data::ADnDCharacter *CurseEngine::loadRosterCharacter(const Common::Path &savePath,
		const Common::String &base, Common::String &errorMessage) {
	return loadCharacterFiles(savePath, base, kRosterExt, errorMessage);
}

bool CurseEngine::saveNewCharacter(Data::ADnDCharacter *character,
		const Common::Path &savePath) {
	CurseCharacter *pc = dynamic_cast<CurseCharacter *>(character);
	return pc && saveCharacterFiles(savePath, characterFileBase(pc->name),
		kRosterExt, *pc);
}

bool CurseEngine::listRoster(const Common::Path &dir,
		Common::StringArray &names) const {
	Curse::listRoster(dir, names);
	return true;
}

Classic::Views::Dialogs::CharacterProfile *CurseEngine::createCharacterProfile(
		const Common::String &name) const {
	return new Views::Dialogs::CurseCharacterProfile(name);
}

void CurseEngine::drawViewBackdrop(Surface &s, uint8 dir) {
	ECL::AddressSpace *mem = getEclMemory();
	if (!mem) {
		ClassicEngine::drawViewBackdrop(s, dir);
		return;
	}
	_backdrop.draw(s, *mem, profile().gameConfig().getLayoutAccess(), dir);
}

uint8 CurseEngine::startScriptId(uint8 savedId) {
	if (savedId != 0)
		return savedId;
	// FixMain plays from disk 2; GameLoop starts a new game with script 1.
	getDaxManager().setGameArea(kPlayDisk);
	return kFirstScript;
}

bool CurseEngine::partyCommandAvailable(char command) const {
	// Changing class comes next.
	return command != 'H';
}

bool CurseEngine::drawGameFrame(Surface &s, int startX, int startY, int endX,
		int endY, uint32 bgColor, uint32 tpColorIndex) {
	drawFrame(s, startX, startY, endX, endY, bgColor, tpColorIndex);
	return true;
}

int kForceLinkCurse = 0;

namespace {
GameFactory::Registrar<CurseEngine> sCurseRegistrar(GAMETYPE_CURSE);
} // End of anonymous namespace

} // namespace Curse
} // namespace Goldbox
