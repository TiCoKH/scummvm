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

#include "common/fs.h"
#include "common/file.h"
#include "common/str.h"
#include "common/config-manager.h"
#include "common/ustr.h"
#include "goldbox/gfx/backend/gfx_backend.h"
#include "goldbox/gfx/surface.h"
#include "goldbox/gfx/dax_font.h"
#include "goldbox/gfx/dax_tile.h"
#include "goldbox/data/daxblock.h"
#include "goldbox/data/format/dax_format.h"
#include "goldbox/data/strings_data.h"
#include "goldbox/poolrad/data/poolrad_character.h"
#include "goldbox/poolrad/data/poolrad_mouse_pointers.h"
#include "common/tokenizer.h"
#include "goldbox/poolrad/data/legacy_save_utils.h"
#include "goldbox/poolrad/data/poolrad_vm_layout.h"
#include "goldbox/poolrad/poolrad.h"
#include "goldbox/classic/ecl/classic_engine_host.h"
#include "goldbox/poolrad/native_save.h"
#include "goldbox/game_factory.h"
#include "goldbox/runtime/runtime_time.h"
#include "goldbox/poolrad/wilderness_travel.h"
#include "goldbox/poolrad/views/dialogs/poolrad_character_profile.h"
#include "goldbox/poolrad/views/views.h"
#include "goldbox/core/direction.h"
#include "common/translation.h"
#include "goldbox/poolrad/wilderness_map.h"
#include "goldbox/poolrad/wilderness_atlas.h"
#include "goldbox/core/coords.h"

#include "goldbox/classic/console.h"

#include <stdio.h>

namespace Goldbox {
namespace Poolrad {

using namespace Classic;
using Classic::g_engine;

namespace {

// ECL scripts of the three wilderness regions.
enum WildernessScriptId {
	kScriptWildernessWest = 0x19,
	kScriptWildernessCentral = 0x1A,
	kScriptWildernessEast = 0x1B
};

static char toUpperAscii(char c) {
	if (c >= 'a' && c <= 'z')
		return static_cast<char>(c - ('a' - 'A'));
	return c;
}

// Yarash world state: the mission and "land healed" area words, saved with
// the game.
class HostYarashWorldState : public WildernessMap::WorldState {
public:
	HostYarashWorldState(ECL::AddressSpace &mem, ECL::EclLayoutAccess layout)
		: _mem(mem), _layout(layout) {}

	uint8 mission() override {
		return _mem.read8(_layout.vmField(kVmFieldYarashMission).vmAddr);
	}

	bool yarashPyramidLeft() override {
		return _mem.read8(_layout.vmField(kVmFieldLandHealed).vmAddr) != 0;
	}

	void setYarashPyramidLeft(bool open) override {
		_mem.write8(_layout.vmField(kVmFieldLandHealed).vmAddr, open ? 1 : 0);
	}

private:
	ECL::AddressSpace &_mem;
	ECL::EclLayoutAccess _layout;
};

// A VM bank's first address and number of cells.
struct VmBankSpan {
	uint16 first;
	uint16 count;
};

static VmBankSpan vmBankSpan(const ECL::GameConfig &config, VmBankId bankId) {
	uint16 first = 0;
	uint16 last = 0;
	if (!config.getVmBankRange(bankId, first, last))
		error("The game has no VM bank %d", (int)bankId);
	const VmBankSpan span = { first, (uint16)(last - first + 1) };
	return span;
}

} // namespace

int kForceLinkPoolrad = 0;

namespace {
GameFactory::Registrar<PoolradEngine> sPoolradRegistrar(GAMETYPE_POOLRAD);
} // namespace

//Data::Character PoolradEngine::_party[MAX_CHARACTERS];

PoolradEngine::PoolradEngine(OSystem *syst, const GoldboxGameDescription *gameDesc) :
		Classic::ClassicEngine(syst, gameDesc) {
	setProfile(&_poolradProfile);
}

PoolradEngine::~PoolradEngine() {
	delete _views;
}

void PoolradEngine::initializePath(const Common::FSNode &gamePath) {
	ClassicEngine::initializePath(gamePath);
	//SearchMan.addDirectory("data", gamePath.getChild("rom").getChild("data"), 0, 3);
}

void PoolradEngine::createViews() {
	_views = new Views::Views();
}

void PoolradEngine::initGameDefaults() {
    if (!_eclVm)
        return;

    ECL::AddressSpace &mem = _eclVm->getMemory();
    ECL::EclLayoutAccess layout = profile().gameConfig().getLayoutAccess();

    // Mirror GAME_Init: zero all 4 VM banks.
    // VM constructor already zeroes flat memory, but be explicit for clarity.

    // Default position: x=15, y=1, dir=WEST(2)
    mem.write8(layout.vmGlobalField(kVmGlobalFieldDungeonX).vmAddr, 15);
    mem.write8(layout.vmGlobalField(kVmGlobalFieldDungeonY).vmAddr, 1);
    mem.write8(layout.vmGlobalField(kVmGlobalFieldDungeonDir).vmAddr, 2); // WEST

    // Map type defaults
    mem.write8(layout.vmGlobalField(kVmGlobalFieldMapWallType).vmAddr, 1);

    // Party count = 0
    mem.write8(layout.vmGlobalField(kVmGlobalFieldPartyCount).vmAddr, 0);

    // Picture head ID sentinel (0xFF = no picture loaded)
    mem.write8(layout.vmGlobalField(kVmGlobalFieldPictureHeadId).vmAddr, 0xFF);

    // Game speed default = 1
    mem.write8(layout.vmField(kVmFieldGameSpeed).vmAddr, 1);

    // Indoor mode = 1 (dungeon), map type = 1
    mem.write8(layout.vmField(kVmFieldIndoorModeFlag).vmAddr, 1);

    // Runtime game state = GS_START_MENU (0) while at main menu
    mem.write8(layout.runtimeField(ECL::kEclRuntimeGameState),
        static_cast<uint8>(GS_START_MENU));
	if (g_events) {
		g_events->postEclStateMessage(EclVmMessage::ST_GAME_STATE,
			static_cast<uint16>(GS_START_MENU), EclVmMessage::VT_UINT8);
	}

    // GAME_Init color register defaults (pre-scenario startup values).
    mem.write8(layout.vmGlobalField(kVmGlobalFieldColorFlagFloor).vmAddr, 219);
    mem.write8(layout.vmGlobalField(kVmGlobalFieldColorFlagHorizon).vmAddr, 232);

    // WORD_ECL_PC: the script start
    mem.write16LE(layout.runtimeField(ECL::kEclRuntimePc),
        profile().gameConfig().getScriptVmStart());

    // Legacy shared state mirrors
    _legacySharedState.byteGameState = GS_START_MENU;
    _legacySharedState.boolStateLoaded = false;
    _legacySharedState.byteMapId = 0;
    _legacySharedState.byteMenuStatus = 0;
    _legacySharedState.ptrCharacter = nullptr;
    _legacySharedState.boolSuspendFlag = false;
    _legacySharedState.bool3dRedraw = false;
    _legacySharedState.boolPictureReady = false;
}

bool PoolradEngine::initializeGameData() {
	// Initialise engine data for the game
//	Common::U32String errMsg;
//	if (!Common::load_engine_data("poolrad.dat", "poolrad", 1, 0, errMsg)) {
//		Common::String msg(errMsg);
//		error("%s", msg.c_str());
//	}
	Common::File items;
	if (!items.open("ITEMS")) {
		warning("Cannot open ITEMS file");
		return false;
	}
	Common::SeekableReadStream &in = items;
	Engine::gItemProps.load(in);
	items.close();

	if (!_strings.load(profile().stringsFile())) {
		error("Failed to open %s", profile().stringsFile());
	}
	if (getPlatform() == Common::kPlatformPC98) {
		ECL::setInlineStringTranslator(nullptr);
		_pc98English = ConfMan.hasKey("pc98_english") && ConfMan.getBool("pc98_english");
		getGfx().setEnglish(_pc98English);
		if (_pc98English)
			loadEnglishScripts();
		else if (getLanguage() == Common::JA_JPN)
			loadJapaneseStrings();
	}

	return true;
}

bool PoolradEngine::loadGameAssets() {
	Surface::setupPalette();

	loadDaxFiles();

	// Initialize icon manager
	_iconManager = new Gfx::IconManager();

	_font = getGfx().createFont(getDaxManager());
	getGfx().loadArtwork();

	// Engine-wide fixed tile cache preload (original Goldbox behavior):
	// slot 4 <- symbols block 202, slot 0 <- block 203.
	initFixedTileCacheSlots(202, 203);

	loadWildernessAtlas();

	return true;
}

const Gfx::PointerSet *PoolradEngine::mousePointers() const {
	return &kMousePointers;
}

void PoolradEngine::loadWildernessAtlas() {
	// The overworld tables live in the game program.
	static const char *const kPrograms[] = { "START.EXE", "data/program" };
	for (uint i = 0; i < ARRAYSIZE(kPrograms); ++i) {
		Common::File program;
		if (!program.open(Common::Path(kPrograms[i])))
			continue;
		if (_wildernessAtlas.load(program,
				Data::legacyRecordLayout().bigEndian))
			return;
	}
	warning("PoolradEngine: no overworld map, the wilderness stays empty");
}

void PoolradEngine::loadEnglishScripts() {
	_englishScripts.clear();
	Common::File f;
	if (!f.open("poolrad98english.dat") || f.readUint32BE() != MKTAG('G', 'B', '9', 'E')
			|| f.readUint16LE() != 1) {
		warning("poolrad98english.dat not found or invalid: the scripts stay Japanese");
		return;
	}
	const uint count = f.readUint16LE();
	for (uint i = 0; i < count && !f.eos(); ++i) {
		const uint8 block = f.readByte();
		const uint16 offset = f.readUint16LE();
		const uint16 length = f.readUint16LE();
		Common::String text = f.readString(0, length);
		_englishScripts[((uint32)block << 16) | offset] = text;
	}
	ECL::setInlineStringTranslator(&PoolradEngine::translateScriptString);
	debug(1, "poolrad98english.dat: %u script strings", (uint)_englishScripts.size());
}

bool PoolradEngine::translateScriptString(uint16 tagAddr, Common::String &text) {
	PoolradEngine *engine = static_cast<PoolradEngine *>(g_engine);
	if (!engine || !engine->_eclVm)
		return false;
	const uint16 scriptStart = engine->profile().gameConfig().getScriptVmStart();
	if (tagAddr < scriptStart)
		return false;
	const uint32 key = ((uint32)engine->_eclVm->getScriptId() << 16) | (uint16)(tagAddr - scriptStart);
	if (!engine->_englishScripts.contains(key))
		return false;
	text = engine->_englishScripts.getVal(key);
	return true;
}

void PoolradEngine::loadJapaneseStrings() {
	Goldbox::Data::StringsData japanese;
	if (!japanese.load("japanese_global_strings.yml")) {
		warning("japanese_global_strings.yml not found, the text stays English");
		return;
	}
	// The file is UTF-8; the game draws Shift-JIS (encoding.dat has the table).
	int failed = 0;
	for (Goldbox::Data::StringsData::iterator it = japanese.begin(); it != japanese.end(); ++it) {
		const Common::U32String text(it->_value, Common::kUtf8);
		const Common::String sjis = text.encode(Common::kWindows932);
		uint marks = 0, sourceMarks = 0;
		for (uint i = 0; i < sjis.size(); ++i)
			marks += sjis[i] == '?';
		for (uint i = 0; i < text.size(); ++i)
			sourceMarks += text[i] == '?';
		if (marks != sourceMarks) {
			++failed;
			continue;
		}
		_strings[it->_key] = sjis;
	}
	if (failed)
		warning("japanese_global_strings.yml: %d strings could not be converted to Shift-JIS "
			"(is encoding.dat missing?), they stay English", failed);
}

void PoolradEngine::loadDaxFiles() {
	// The DAX families and their DOS areas. Each platform format maps a
	// family to its own file names.
	static const uint16 kAllAreas = 0x1FE; // areas 1-8
	using Goldbox::Data::DaxFamily;
	static const Goldbox::Data::DaxFileManager::Family kFamilies[] = {
		{ DaxFamily::k8x8d, kAllAreas },
		{ DaxFamily::kBacpac, 0 },
		{ DaxFamily::kDungcom, 0 },
		{ DaxFamily::kRandcom, 0 },
		{ DaxFamily::kSqrpaci, 0 },
		{ DaxFamily::kWildcom, 0 },
		{ DaxFamily::kGeo, kAllAreas },
		{ DaxFamily::kPic, kAllAreas },
		{ DaxFamily::kCPic, kAllAreas },
		{ DaxFamily::kMonCha, kAllAreas },
		{ DaxFamily::kMonItm, kAllAreas },
		{ DaxFamily::kMonSpc, 0x1F4 }, // areas 2, 4-8
		{ DaxFamily::kItem, kAllAreas },
		{ DaxFamily::kSprit, kAllAreas },
		{ DaxFamily::kWalldef, kAllAreas },
		{ DaxFamily::kEcl, kAllAreas },
		{ DaxFamily::kFinal, 0x20 }, // area 5
		{ DaxFamily::kBody, kAllAreas },
		{ DaxFamily::kHead, kAllAreas },
		{ DaxFamily::kTitle, 0 },
		{ DaxFamily::kCBody, 0 },
		{ DaxFamily::kCHead, 0 },
		{ DaxFamily::kComSpr, 0 }
	};

	getDaxManager().setFamilies(kFamilies, ARRAYSIZE(kFamilies));
}

GUI::Debugger *PoolradEngine::getConsole() {
	return new Classic::Console();
}

Common::Error PoolradEngine::syncGameState(Common::Serializer &s) {
	// SAVE drives the native versioned schema here. LOAD is handled
	// transactionally in loadGameStream() over the raw stream, so this
	// seam is save-only in practice; NativeSave::sync() guards against a stray
	// Serializer-only load.
	return NativeSave::sync(s, *this);
}

Common::Error PoolradEngine::loadGameStream(Common::SeekableReadStream *stream) {
	// Transactional native load. Parse into a temporary,
	// validate against this engine, then swap in. A malformed/truncated/
	// wrong-profile/missing-resource load returns the first error with the
	// previous game intact.
	if (!stream) {
		return Common::Error(Common::kReadingFailed,
			"Goldbox: no stream to load from");
	}
	return NativeSave::loadNative(*stream, *this);
}

bool PoolradEngine::isSaveBoundaryStable() const {
	// Feed the live engine state into the pure predicate. There is no
	// half-applied-transaction signal yet, so hasPendingTransaction stays false;
	// the other gates already exclude mid-operation states.
	NativeSave::SaveBoundaryState st;
	st.gameState = getGameState();
	st.vmSuspended = _eclFlags.suspended;
	st.hasPendingHostRequest =
		(_eclHost && _eclHost->hasPendingAsync());
	st.hasPendingTransaction = false;
	return NativeSave::isSaveBoundaryStable(st);
}

bool PoolradEngine::canSaveGameStateCurrently(Common::U32String *msg) {
	// The engine-family sentinel and the live save-boundary predicate: no
	// saving in combat/rest/modal/suspended contexts.
	if (!nativeSaveAllowed(isSaveBoundaryStable())) {
		if (msg) {
			if (!kNativeSaveImplemented)
				*msg = _("Saving is not yet supported in this engine.");
			else
				*msg = _("Saving is not available right now.");
		}
		return false;
	}
	return true;
}

bool PoolradEngine::canLoadGameStateCurrently(Common::U32String *msg) {
	if (!ClassicEngine::canLoadGameStateCurrently(msg))
		return false;
	// Combat, prompts and other waits keep pointers to the old characters.
	const bool idle = !_eclFlags.suspended
		&& !(_eclHost && _eclHost->hasPendingAsync());
	if (isSaveBoundaryStable() || (getGameState() == GS_START_MENU && idle))
		return true;
	if (msg)
		*msg = _("Loading is not available right now.");
	return false;
}

bool PoolradEngine::isSaveSlotUsed(char slotLetter) const {
	return Data::isLegacySlotUsed(resolveSavePath(), slotLetter);
}

Common::String PoolradEngine::saveFileName(char slotLetter) const {
	return Data::legacyGameFileName(slotLetter);
}

Common::String PoolradEngine::rosterListFile() const {
	return Data::legacySaveLayout().rosterList;
}

::Goldbox::Data::ADnDCharacter *PoolradEngine::loadRosterCharacter(
		const Common::Path &savePath, const Common::String &base,
		Common::String &errorMessage) {
	return Data::loadRosterCharacter(savePath, base, errorMessage);
}

bool PoolradEngine::saveNewCharacter(::Goldbox::Data::ADnDCharacter *character,
		const Common::Path &savePath) {
	return Data::saveNewCharacter(character, savePath);
}

Classic::Views::Dialogs::CharacterProfile *PoolradEngine::createCharacterProfile(
		const Common::String &name) const {
	return new Views::Dialogs::PoolradCharacterProfile(name);
}

void PoolradEngine::drawOverland(Surface &s, uint8 mapType, const TilePos &pos) {
	_overlandMap.draw(s, mapType, pos, _wildernessAtlas);
}

void PoolradEngine::showEnding() {
	Views::WinGameView *ending =
		dynamic_cast<Views::WinGameView *>(findView("WinGame"));
	if (!ending)
		return;
	ending->start();
	replaceView(ending);
}

bool PoolradEngine::saveGameSlotX86(char slotLetter,
		Common::String &errorMessage) {
	return saveLegacyGame(slotLetter, resolveSavePath(),
		getDaxManager().getFormat(), errorMessage);
}

bool PoolradEngine::saveGameSlotAs(char slotLetter, Common::Platform platform,
		Common::Path &savePath, Common::String &errorMessage) {
	const ::Goldbox::Data::DaxFormat &format = Data::legacySaveFormat(platform);
	savePath = resolveGameDataPath();
	if (savePath.empty()) {
		errorMessage = "Game path is unknown";
		return false;
	}
	// The other version's save directory may not exist yet, nor its parents
	// (the Amiga's is data/save).
	Common::StringTokenizer dirs(format.saveFileLayout().directory, "/");
	while (!dirs.empty()) {
		savePath.joinInPlace(dirs.nextToken());
		Common::FSNode dir(savePath);
		if (!dir.isDirectory() && !dir.createDirectory()) {
			errorMessage = Common::String::format("Failed to create %s",
				savePath.toString(Common::Path::kNativeSeparator).c_str());
			return false;
		}
	}
	return saveLegacyGame(slotLetter, savePath, format, errorMessage);
}

bool PoolradEngine::saveLegacyGame(char slotLetter, const Common::Path &savePath,
		const ::Goldbox::Data::DaxFormat &format, Common::String &errorMessage) {
	errorMessage.clear();

	const char slot = toUpperAscii(slotLetter);
	if (slot < 'A' || slot > 'J') {
		errorMessage = "Invalid save slot";
		return false;
	}

	ECL::AddressSpace *mem = getEclMemory();
	if (!mem) {
		errorMessage = "ECL memory is not ready";
		return false;
	}

	Common::FSNode saveNode(savePath);
	if (!saveNode.isDirectory()) {
		if (!saveNode.createDirectory()) {
			errorMessage = "Failed to create save directory";
			return false;
		}
	}

	const ::Goldbox::Data::SaveFileLayout &files = format.saveFileLayout();
	const ::Goldbox::Data::RecordLayout &records = format.recordLayout();
	const Common::Path gameSavePath = savePath / Data::legacyGameFileName(slot, files);

	// The PC-98 keeps the game file and each kind of party record in folders.
	Common::Path gameDir, charDir, itemDir, effectDir;
	{
		Common::String gameFolder = Data::legacyGameFileName(slot, files);
		const size_t slash = gameFolder.findLastOf('/');
		gameFolder = slash == Common::String::npos ? Common::String()
			: gameFolder.substr(0, slash);
		if (!Data::makeLegacyDir(savePath, gameFolder.empty() ? nullptr
					: gameFolder.c_str(), gameDir)
				|| !Data::makeLegacyDir(savePath, files.partyCharDir, charDir)
				|| !Data::makeLegacyDir(savePath, files.partyItemDir, itemDir)
				|| !Data::makeLegacyDir(savePath, files.partyEffectDir, effectDir)) {
			errorMessage = "Failed to create save directory";
			return false;
		}
	}

	Common::DumpFile out;
	if (!out.open(gameSavePath)) {
		errorMessage = Common::String::format("Failed to create %s",
			gameSavePath.toString().c_str());
		return false;
	}

	// Banks 0-2 hold words; only the low byte is kept (byte-sized fields).
	// The saved wall sets are signed: an unused one is -1, which LoadGame
	// skips; 0x00FF would load wall set 255.
	const uint16 wallBlocks = profile().gameConfig().getVmLayout()
		.field(kVmFieldSavedWallBlocks).vmAddr;
	const uint16 wallSlots = profile().gameConfig().getVmLayout()
		.field(kVmFieldSavedWallSlots).vmAddr;
	auto writeVmBlockWord = [&](uint16 firstVmAddr, uint16 wordCount) {
		for (uint16 i = 0; i < wordCount; ++i) {
			const uint16 addr = static_cast<uint16>(firstVmAddr + i);
			const uint8 lo = mem->read8(addr);
			const bool signedWall = (addr >= wallBlocks && addr < wallBlocks + 3)
				|| (addr >= wallSlots && addr < wallSlots + 3);
			const uint8 hi = (signedWall && lo == 0xFF) ? 0xFF : 0;
			if (records.bigEndian)
				out.writeByte(hi);
			out.writeByte(lo);
			if (!records.bigEndian)
				out.writeByte(hi);
		}
	};

	auto writeVmBlockByte = [&](uint16 startAddr, uint32 size) {
		for (uint32 i = 0; i < size; ++i)
			out.writeByte(mem->read8(static_cast<uint16>(startAddr + i)));
	};

	// BYTE_FAVAIL: the DOS disk set (game area) the numbered DAX files come
	// from; the Amiga has no such byte. Until something sets the area, write
	// the 3 ScummVM wrote before.
	if (files.diskByte) {
		// SaveGame: DISK_NUM := virtualDisk, which leads the file too.
		uint8 disk = mem->read8(Data::PoolradVmLayout::kDiskNumberAddr);
		if (disk == 0)
			disk = Data::PoolradVmLayout::kPartyMenuDisk;
		mem->write8(Data::PoolradVmLayout::kDiskNumberAddr, disk);
		out.writeByte(disk);
	}

	// SaveLoad: zone0 settings := monsterPics * 2 + portraitsOn.
	mem->write8(profile().gameConfig().getVmLayout().field(kVmFieldOptionBits).vmAddr,
		(uint8)((_monsterPics ? 2 : 0) | (_portraitsOn ? 1 : 0)));

	const VmBankSpan world = vmBankSpan(profile().gameConfig(), kVmBankWorld);
	const VmBankSpan dat = vmBankSpan(profile().gameConfig(), kVmBankDat);
	const VmBankSpan heap = vmBankSpan(profile().gameConfig(), kVmBankHeap);
	writeVmBlockWord(world.first, world.count);
	writeVmBlockWord(dat.first, dat.count);
	writeVmBlockWord(heap.first, heap.count);
	// The script bank is byte-addressed: 0x1E00 bytes, PC-98 0x2668.
	writeVmBlockByte(profile().gameConfig().getScriptVmStart(), files.eclSize);

	::Goldbox::RuntimeMapSnapshot snapshot;
	if (!captureRuntimeMapSnapshot(snapshot)) {
		errorMessage = "Failed to capture runtime snapshot";
		out.close();
		return false;
	}

	const uint16 posX = snapshot.dungeonPos.x;
	const uint16 posY = snapshot.dungeonPos.y;
	const uint8 posDir = static_cast<uint8>(snapshot.dungeonDir & 0x03);
	const uint8 vmMapType = snapshot.mapType;

	// The party file names: 8 x string[nameLength] (DOS 40, PC-98 80).
	uint8 characterCount = 0;
	const uint nameStride = files.nameLength + 1u;
	Common::Array<byte> characterTable(8 * nameStride, 0);
	Common::Array<Common::String> usedBases;

	for (auto it = _party.begin(); it != _party.end(); ++it) {
		if (characterCount >= 8)
			break;

		Data::PoolradCharacter *pc =
			dynamic_cast<Data::PoolradCharacter *>(*it);
		if (!pc)
			continue;

		++characterCount;
		const Common::String base = Data::makeLegacyCharacterBaseName(pc,
			slot, characterCount, usedBases);
		usedBases.push_back(base);

		const uint baseLength = MIN<uint>(base.size(), files.nameLength);
		byte *entry = &characterTable[(characterCount - 1) * nameStride];
		if (records.cStringNames) {
			memcpy(entry, base.c_str(), baseLength);
		} else {
			entry[0] = static_cast<byte>(baseLength);
			memcpy(entry + 1, base.c_str(), baseLength);
		}

		const Common::Path savPath = charDir / (base + files.characterExt);
		Common::DumpFile charOut;
		if (!charOut.open(savPath)) {
			errorMessage = Common::String::format("Failed to save %s",
				savPath.toString().c_str());
			out.close();
			return false;
		}
		pc->save(charOut, records);
		charOut.close();

		const Common::Path itmPath = itemDir / (base + files.itemExt);
		const Common::Path spcPath = effectDir / (base + files.effectExt);

		if (!pc->inventory.items().empty()) {
			if (!pc->inventory.save(itmPath.toString(), records)) {
				errorMessage = Common::String::format("Failed to save %s",
					itmPath.toString().c_str());
				out.close();
				return false;
			}
		} else {
			(void)::remove(itmPath.toString().c_str());
		}

		if (!pc->effects.effects().empty()) {
			if (!pc->effects.save(spcPath.toString(), records)) {
				errorMessage = Common::String::format("Failed to save %s",
					spcPath.toString().c_str());
				out.close();
				return false;
			}
		} else {
			(void)::remove(spcPath.toString().c_str());
		}
	}

	// Save tail: party position (gbPosition: x, y, 8-way direction, wall
	// nibble, event id; the Amiga writes 10 bytes from it), map type, game
	// state, character count and the 8 character file names.
	out.writeByte(static_cast<byte>(posX & 0xFF));
	out.writeByte(static_cast<byte>(posY & 0xFF));
	out.writeByte(static_cast<byte>(posDir * 2));  // 4-way to 8-way
	out.writeByte(snapshot.wallNibble);
	out.writeByte(snapshot.eventId);
	for (uint i = 5; i < files.positionSize; ++i)
		out.writeByte(0);
	out.writeByte(vmMapType);
	out.writeByte(static_cast<byte>(getGameState()));
	out.writeByte(characterCount);
	out.write(characterTable.data(), characterTable.size());
	out.flush();
	out.close();

	if (!Data::markLegacySlotUsed(savePath, slot, files)) {
		errorMessage = "Failed to update the save slot list";
		return false;
	}

	return true;
}

bool PoolradEngine::loadGameSlotX86(char slotLetter,
		Common::String &errorMessage) {
	errorMessage.clear();
	debug(2, "PoolradEngine::loadGameSlotX86 requested slot=%c", slotLetter);

	const char slot = toUpperAscii(slotLetter);
	if (slot < 'A' || slot > 'J') {
		errorMessage = "Invalid save slot";
		return false;
	}

	ECL::AddressSpace *mem = getEclMemory();
	if (!mem) {
		errorMessage = "ECL memory is not ready";
		return false;
	}

	Common::Path savePath = resolveSavePath();

	const ::Goldbox::Data::SaveFileLayout &files = Data::legacySaveLayout();
	const ::Goldbox::Data::RecordLayout &records = Data::legacyRecordLayout();
	const Common::Path gameSavePath = savePath / Data::legacyGameFileName(slot);
	debug(2, "PoolradEngine::loadGameSlotX86 path=%s",
		gameSavePath.toString().c_str());

	Common::FSNode saveNode(gameSavePath);
	Common::SeekableReadStream *in = saveNode.createReadStream();
	if (!in) {
		errorMessage = Common::String::format("Failed to open %s",
			gameSavePath.toString().c_str());
		debug(2, "PoolradEngine::loadGameSlotX86 open failed: %s",
			errorMessage.c_str());
		return false;
	}

	// Another platform's save has another size.
	const uint32 expectedSize = Data::legacyGameFileSize(files);
	if (in->size() != static_cast<int64>(expectedSize)) {
		errorMessage = Common::String::format(
			"%s has %d bytes instead of %u: damaged, or another platform's save",
			gameSavePath.baseName().c_str(), (int)in->size(),
			(unsigned)expectedSize);
		delete in;
		return false;
	}

	// Parse the whole DAT file and every character into temporaries first, so
	// a bad save leaves the running game untouched.
	struct LegacyBank {
		uint16 vmAddr;
		uint16 count;
		bool words;
	};
	// VMBANK0-2 are word-addressed in the original: each logical VM address
	// is a word in the file, of which flat memory keeps the low byte (matching
	// VM_ReadVar / VM_ReadMemory). VMBANK3 (ECL script) is byte-addressed.
	const VmBankSpan world = vmBankSpan(profile().gameConfig(), kVmBankWorld);
	const VmBankSpan dat = vmBankSpan(profile().gameConfig(), kVmBankDat);
	const VmBankSpan heap = vmBankSpan(profile().gameConfig(), kVmBankHeap);
	const LegacyBank kLegacyBanks[] = {
		{ world.first, world.count, true },
		{ dat.first, dat.count, true },
		{ heap.first, heap.count, true },
		{ profile().gameConfig().getScriptVmStart(), files.eclSize, false }
	};
	static const uint kLegacyBankCount = ARRAYSIZE(kLegacyBanks);
	Common::Array<uint8> bankData[kLegacyBankCount];

	// BYTE_FAVAIL: the disk set (game area) the numbered DAX files come
	// from (DOS only).
	uint8 diskSet = 0;
	if (files.diskByte) {
		diskSet = in->readByte();
		if (diskSet > 15) {
			warning("PoolradEngine::loadGameSlotX86: disk set %u out of range",
				(unsigned)diskSet);
			diskSet = 0;
		}
	}

	for (uint b = 0; b < kLegacyBankCount; ++b) {
		const LegacyBank &bank = kLegacyBanks[b];
		bankData[b].resize(bank.count);
		if (bank.words) {
			for (uint16 i = 0; i < bank.count; ++i) {
				const uint16 word = records.bigEndian ? in->readUint16BE()
					: in->readUint16LE();
				bankData[b][i] = static_cast<uint8>(word & 0xFF);
			}
		} else {
			in->read(bankData[b].data(), bank.count);
		}
	}

	// Legacy save tail struct (8 bytes):
	// +0x00 u8 dungeonX, +0x01 u8 dungeonY, +0x02 u8 dir (8-way),
	// +0x03 u8 posNibble (walldef in facing dir), +0x04 u8 posEventId,
	// +0x05 u8 vmMapType, +0x06 u8 gameState, +0x07 u8 charCount.
	const uint8 dungeonX       = in->readByte();
	const uint8 dungeonY       = in->readByte();
	const uint8 dir8way        = in->readByte();
	const uint8 wallNibble     = in->readByte();
	const uint8 eventId        = in->readByte();
	in->skip(files.positionSize - 5);
	const uint8 vmMapType      = in->readByte();
	const uint8 byteGameState  = in->readByte();

	// Character table: 8 x string[nameLength] file names (DOS 40, PC-98 80).
	const uint8 characterCount = in->readByte();
	const uint nameStride = files.nameLength + 1u;
	Common::Array<byte> characterTable(8 * nameStride, 0);
	in->read(characterTable.data(), characterTable.size());

	const bool truncated = in->eos() || in->err();
	delete in;
	in = nullptr;
	if (truncated) {
		errorMessage = Common::String::format("%s is truncated or unreadable",
			gameSavePath.toString().c_str());
		return false;
	}

	// Convert 8-way direction to 4-way for VM memory storage.
	const uint8 posDir = static_cast<uint8>((dir8way / 2) & 0x03);

	debug(2, "PoolradEngine::loadGameSlotX86 tail x=%u y=%u dir8=%u dir4=%u nibble=%u event=%u mapType=%u gameState=%u charCount=%u",
		(unsigned)dungeonX, (unsigned)dungeonY, (unsigned)dir8way,
		(unsigned)posDir, (unsigned)wallNibble, (unsigned)eventId,
		(unsigned)vmMapType, (unsigned)byteGameState,
		(unsigned)characterCount);

	if (characterCount > 8) {
		errorMessage = Common::String::format(
			"%s lists %u characters (max 8)",
			gameSavePath.toString().c_str(), (unsigned)characterCount);
		return false;
	}

	Common::Array<Data::PoolradCharacter *> loadedChars;
	Common::String missingFiles;
	for (uint8 i = 0; i < characterCount; ++i) {
		const byte *entry = &characterTable[i * nameStride];
		const uint8 entryLen = entry[0];
		Common::String base;
		if (records.cStringNames) {
			for (uint j = 0; j < files.nameLength && entry[j] != '\0'; ++j)
				base += static_cast<char>(entry[j]);
		} else if (entryLen <= files.nameLength) {
			base = Common::String(reinterpret_cast<const char *>(entry + 1), entryLen);
		} else {
			// Compatibility fallback: older ScummVM builds wrote
			// null-terminated entries without a Pascal length prefix.
			for (uint j = 0; j < nameStride && entry[j] != '\0'; ++j)
				base += static_cast<char>(entry[j]);
		}
		// Keep only the file base should a name carry a folder.
		base = Data::legacyBaseFromName(base);
		if (base.empty())
			continue;

		debug(2, "PoolradEngine::loadGameSlotX86 char[%u] base=%s",
			(unsigned)(i + 1), base.c_str());

		const Common::Path charSavPath = Data::legacyDir(savePath, files.partyCharDir)
			/ (base + files.characterExt);
		Common::FSNode charNode(charSavPath);
		Common::SeekableReadStream *charStream = charNode.createReadStream();
		if (!charStream) {
			debug(2, "PoolradEngine::loadGameSlotX86 missing .SAV for base=%s",
				base.c_str());
			if (!missingFiles.empty())
				missingFiles += ", ";
			missingFiles += base + files.characterExt;
			continue;
		}

		// Character files use the platform's record layout.
		Data::PoolradCharacter *pc = new Data::PoolradCharacter();
		const bool charFailed = !pc->loadFile(*charStream, records);
		delete charStream;
		if (charFailed) {
			delete pc;
			if (!missingFiles.empty())
				missingFiles += ", ";
			missingFiles += base + files.characterExt;
			continue;
		}

		Common::Path itmResolvedPath;
		Common::SeekableReadStream *itmStream = nullptr;
		const bool itmLoaded = Data::openLegacyCompanionStream(
			Data::legacyDir(savePath, files.partyItemDir), base,
			files.itemExt, itmResolvedPath, itmStream);
		// .ITM/.SPC are optional, but one that exists must parse whole.
		bool companionFailed = false;
		if (itmLoaded) {
			if (!itmStream || !pc->inventory.loadFromStream(*itmStream, records)) {
				companionFailed = true;
				if (!missingFiles.empty())
					missingFiles += ", ";
				missingFiles += itmResolvedPath.baseName();
			}
			delete itmStream;
			itmStream = nullptr;
			pc->resolveEquippedItems();
		}

		Common::Path spcResolvedPath;
		Common::SeekableReadStream *spcStream = nullptr;
		const bool spcLoaded = Data::openLegacyCompanionStream(
			Data::legacyDir(savePath, files.partyEffectDir), base,
			files.effectExt, spcResolvedPath, spcStream);
		if (spcLoaded) {
			if (!spcStream || !pc->effects.loadFromStream(*spcStream, records)) {
				companionFailed = true;
				if (!missingFiles.empty())
					missingFiles += ", ";
				missingFiles += spcResolvedPath.baseName();
			}
			delete spcStream;
			spcStream = nullptr;
		}
		if (companionFailed) {
			delete pc;
			continue;
		}

		debug(2, "PoolradEngine::loadGameSlotX86 companion files for %s: ITM=%s (%u items) SPC=%s (%u effects)",
			base.c_str(),
			itmLoaded ? "loaded" : "missing/failed",
			(unsigned)pc->inventory.items().size(),
			spcLoaded ? "loaded" : "missing/failed",
			(unsigned)pc->effects.effects().size());
		if (itmLoaded)
			debug(2, "PoolradEngine::loadGameSlotX86 ITM path=%s",
				itmResolvedPath.toString().c_str());
		if (spcLoaded)
			debug(2, "PoolradEngine::loadGameSlotX86 SPC path=%s",
				spcResolvedPath.toString().c_str());

		loadedChars.push_back(pc);
	}

	if (!missingFiles.empty()) {
		for (uint i = 0; i < loadedChars.size(); ++i)
			delete loadedChars[i];
		errorMessage = Common::String::format(
			"Incomplete save: cannot read %s", missingFiles.c_str());
		return false;
	}

	// -------------------------------------------------------------------------
	// Everything parsed: commit to VM memory and the party.
	// -------------------------------------------------------------------------
	if (files.diskByte)
		getDaxManager().setGameArea(diskSet);

	// A DOS or Amiga save fills only 0x1E00 bytes of the PC-98 buffer.
	mem->clearScript();
	for (uint b = 0; b < kLegacyBankCount; ++b) {
		mem->loadBytes(kLegacyBanks[b].vmAddr, Common::Span<const uint8>(
			bankData[b].data(), bankData[b].size()));
	}

	// SaveLoad: monsterPics := settings div 2, portraitsOn := settings and 1.
	{
		const uint8 settings = mem->read8(
			profile().gameConfig().getVmLayout().field(kVmFieldOptionBits).vmAddr);
		_monsterPics = (settings >> 1) != 0;
		_portraitsOn = (settings & 1) != 0;
	}

	// Restore system bank position (not included in VM bank dumps).
	ECL::EclLayoutAccess layout = profile().gameConfig().getLayoutAccess();

	mem->write8(layout.vmGlobalField(kVmGlobalFieldDungeonX).vmAddr, dungeonX);
	mem->write8(layout.vmGlobalField(kVmGlobalFieldDungeonY).vmAddr, dungeonY);
	mem->write8(layout.vmGlobalField(kVmGlobalFieldDungeonDir).vmAddr, posDir);
	mem->write8(layout.vmGlobalField(kVmGlobalFieldMapWallType).vmAddr, wallNibble);
	mem->write8(layout.vmGlobalField(kVmGlobalFieldMapSquareInfo).vmAddr, eventId);

	setSelectedCharacter(nullptr);
	setTargetCharacter(nullptr);
	for (auto it = _party.begin(); it != _party.end(); ++it)
		delete *it;
	_party.clear();
	for (uint i = 0; i < loadedChars.size(); ++i)
		_party.push_back(loadedChars[i]);
	if (!_party.empty())
		setSelectedCharacter(_party.front());

	mem->write8(layout.vmGlobalField(kVmGlobalFieldPartyCount).vmAddr,
		static_cast<uint8>(_party.size()));
	debug(2, "PoolradEngine::loadGameSlotX86 rebuilt party size=%u",
		(unsigned)_party.size());

	// -------------------------------------------------------------------------
	// Reload world graphics / ECL script based on saved game state.
	// -------------------------------------------------------------------------
	const uint8 savedMapId =
		mem->read8(layout.vmField(kVmFieldSavedEclId).vmAddr);
	const uint8 geoBlockId =
		mem->read8(layout.vmField(kVmFieldGeoBlockId).vmAddr);
	const uint8 wallPrimary =
		mem->read8(layout.vmField(kVmFieldWallSetPrimary).vmAddr);
	const uint8 wallSecondary =
		mem->read8(layout.vmField(kVmFieldWallSetSecondary).vmAddr);
	debug(2, "PoolradEngine::loadGameSlotX86 loaded state: savedMapId=%u geoBlockId=%u wallPrimary=%u wallSecondary=%u vmMapType=%u gameState=%u",
		(unsigned)savedMapId, (unsigned)geoBlockId,
		(unsigned)wallPrimary, (unsigned)wallSecondary,
		(unsigned)vmMapType, (unsigned)byteGameState);

	const bool loadIntoRuntime =
		(static_cast<GameState>(byteGameState) != GS_START_MENU);

	if (loadIntoRuntime) {
		// Non-GS_START_MENU: BOOL_GAME_LOADED=true path.
		restoreLoadedMapResources(savedMapId, vmMapType);
	} else {
		// GS_START_MENU: BOOL_GAME_LOADED=false path. The player presses
		// 'B' (Begin), which loads the script (see loadStartScript).
		_legacySharedState.boolStateLoaded = false;
	}

	// -------------------------------------------------------------------------
	// If 3D terrain mode was active, signal that 3D rendering needs to restart.
	// The _mapRuntimeNeedsInit flag (set by setGameState below) already covers
	// this via initializeMapRuntimeForState; note it here for Amiga diff tracing.
	// m68k-only: would call GFX_3DRender(false) explicitly here if != 0.
	// -------------------------------------------------------------------------

	// -------------------------------------------------------------------------
	// Update legacy shared state and transition to the saved game state.
	// -------------------------------------------------------------------------
	_legacySharedState.byteMapId =
		mem->read8(layout.vmField(kVmFieldGeoBlockId).vmAddr);

	debug(2, "PoolradEngine::loadGameSlotX86 applying setGameState(%u)",
		(unsigned)byteGameState);
	// Original GB_EngineMain only enters with GS_DUNGEON_MAP or GS_WILDERNESS_MAP.
	// Other states (CAMPING, SHOP, COMBAT) are transient sub-loops that always
	// resume into a map state. Resolve to the correct map state on load.
	// Reconstruct the authoritative location TYPE from the persisted
	// active script id + indoor/3D-view flag (the location type and coords,
	// not re-derived from the indoor flag alone). A transient sub-loop state
	// (CAMPING/SHOP/COMBAT) always resumes into the map state its location
	// implies.
	const uint8 loadedMapId = mem->read8(layout.vmField(kVmFieldSavedEclId).vmAddr);
	const uint8 loadedIndoorFlag =
		mem->read8(layout.vmField(kVmFieldIndoorModeFlag).vmAddr);
	const uint8 loadedView3dFlag = (loadedIndoorFlag != 0) ? 1 : 0;
	_location.kind = classifyLocation(loadedMapId, loadedView3dFlag);
	_location.syncRegion();
	_location.activeEclId = loadedMapId;
	_location.activeGeoId =
		mem->read8(layout.vmField(kVmFieldGeoBlockId).vmAddr);
	_location.dungeonPos = MapPos(
		static_cast<int8>(mem->read8(
			layout.vmGlobalField(kVmGlobalFieldDungeonX).vmAddr)),
		static_cast<int8>(mem->read8(
			layout.vmGlobalField(kVmGlobalFieldDungeonY).vmAddr)));
	_location.dungeonDir =
		mem->read8(layout.vmGlobalField(kVmGlobalFieldDungeonDir).vmAddr) & 0x03;
	_location.wildernessPos = TilePos(
		mem->read8(layout.vmField(kVmFieldWildernessX).vmAddr),
		mem->read8(layout.vmField(kVmFieldWildernessY).vmAddr));
	_location.indoorRender = (loadedIndoorFlag != 0);

	GameState resolvedState = static_cast<GameState>(byteGameState);
	if (resolvedState != GS_DUNGEON_MAP && resolvedState != GS_WILDERNESS_MAP
			&& resolvedState != GS_START_MENU) {
		resolvedState = mapStateForLocation(_location);
		debug(2, "PoolradEngine::loadGameSlotX86 resolved transient state %u -> %u",
			(unsigned)byteGameState, (unsigned)resolvedState);
	}
	rebuildAfterLoad(resolvedState, loadIntoRuntime);
	debug(2, "PoolradEngine::loadGameSlotX86 complete: engine gameState now=%d",
		(int)getGameState());

	return true;
}

namespace {

// Host side of a wilderness step: the overworld atlas, the "land healed"
// area word for the river, the 12-hour clock and the position commit.
class HostWildernessEnvironment : public WildernessTravel::Environment {
public:
	HostWildernessEnvironment(ECL::AddressSpace &mem,
			ECL::EclLayoutAccess layout,
			const Goldbox::TimeFieldAddresses &clockAddrs,
			Common::List<Goldbox::Data::PlayerCharacter *> &party,
			Goldbox::Data::Effects::EffectHandlerBase *handler,
			Goldbox::GameState gameState,
			LocationContext &location,
			const WildernessAtlas &atlas)
		: _mem(mem), _layout(layout), _clockAddrs(clockAddrs), _party(party),
		  _handler(handler), _gameState(gameState), _location(location),
		  _atlas(atlas), _transitionsDue(false) {}

	// The step was taken: the square's script runs next.
	bool transitionsDue() const { return _transitionsDue; }

	void currentLocal(int &localX, int &localY) override {
		localX = (int)_mem.read8(_layout.vmField(kVmFieldWildernessX).vmAddr);
		localY = (int)_mem.read8(_layout.vmField(kVmFieldWildernessY).vmAddr);
	}

	uint8 regionOffset() override {
		// Reuse the region offset already computed by LocationContext
		// (0/13/26). Keep it in sync with the kind before reading.
		_location.syncRegion();
		return _location.region;
	}

	bool yarashPyramidLeft() override {
		return _mem.read8(_layout.vmField(kVmFieldLandHealed).vmAddr) != 0;
	}

	uint8 readAtlasTerrain(int atlasX, int atlasY) override {
		return _atlas.terrainIdAt(atlasX, atlasY);
	}

	void commitLocal(int localX, int localY) override {
		const uint8 x = (uint8)(localX & 0xFF);
		const uint8 y = (uint8)(localY & 0xFF);
		_mem.write8(_layout.vmField(kVmFieldWildernessX).vmAddr, x);
		_mem.write8(_layout.vmField(kVmFieldWildernessY).vmAddr, y);
		_location.wildernessPos = TilePos(x, y);
		if (g_events) {
			g_events->postEclVmMessage(
				_layout.vmField(kVmFieldWildernessX).vmAddr, x);
			g_events->postEclVmMessage(
				_layout.vmField(kVmFieldWildernessY).vmAddr, y);
		}
	}

	void advanceTwelveHours() override {
		// A permitted overworld step costs 12 HOURS (field = 3 (hour),
		// amount = 12) - DOS-reference timing - charged once per permitted
		// move, including a clamped no-op move.
		Goldbox::timeAddUnits(_mem, _clockAddrs, _party, _handler,
			_gameState, 3, 12, getEffectHostBridge());
	}

	void runScriptTransitions() override {
		// The engine runs the square's script once the step is committed.
		_transitionsDue = true;
	}

private:
	ECL::AddressSpace &_mem;
	ECL::EclLayoutAccess _layout;
	const Goldbox::TimeFieldAddresses _clockAddrs;
	Common::List<Goldbox::Data::PlayerCharacter *> &_party;
	Goldbox::Data::Effects::EffectHandlerBase *_handler;
	Goldbox::GameState _gameState;
	LocationContext &_location;
	const WildernessAtlas &_atlas;
	bool _transitionsDue;
};

} // namespace

Classic::LocationKind PoolradEngine::classifyLocation(uint8 eclId, uint8 view3dFlag) const {
	// NewEclDone: the wilderness scripts, without the 3D view.
	if (view3dFlag != 0)
		return LocationKind::Dungeon;
	switch (eclId) {
	case kScriptWildernessWest:
		return LocationKind::WildernessWest;
	case kScriptWildernessCentral:
		return LocationKind::WildernessCentral;
	case kScriptWildernessEast:
		return LocationKind::WildernessEast;
	default:
		return LocationKind::Dungeon;
	}
}

void PoolradEngine::onLocationChanged() {
	// YarashComplete, at the central region: once the mission is done, the
	// pyramid-left flag opens the river. The flag also guards the change.
	if (_location.kind == LocationKind::WildernessCentral) {
		HostYarashWorldState yarashWorld(_eclVm->getMemory(),
			profile().gameConfig().getLayoutAccess());
		WildernessMap::runYarashComplete(yarashWorld);
	}
}

void PoolradEngine::beginTravelStep(::Goldbox::Data::PlayerCharacter *selection) {
	Classic::Views::InGameView *inGameView = getInGameView();
	if (inGameView) {
		switch (inGameView->getMapDir()) {
		case DIR_S:
			_travelDir = WildernessTravel::TRAVEL_SOUTH;
			break;
		case DIR_W:
			_travelDir = WildernessTravel::TRAVEL_WEST;
			break;
		case DIR_E:
			_travelDir = WildernessTravel::TRAVEL_EAST;
			break;
		default:
			_travelDir = WildernessTravel::TRAVEL_NORTH;
			break;
		}
	}
	_travelSelection = selection;
}

void PoolradEngine::finishTravelStep() {
	if (!_travelPending || !_eclVm)
		return;
	_travelPending = false;
	::Goldbox::Data::PlayerCharacter *const savedSelection = _travelSelection;
	_travelSelection = nullptr;

	if (_eclVm->eclReady) {
		if (runNewEclDone())
			restoreSelectionIfPresent(savedSelection);
		return;
	}

	Classic::Views::InGameView *inGameView = getInGameView();
	if (!inGameView || !_location.isWilderness()) {
		restoreSelectionIfPresent(savedSelection);
		return;
	}

	ECL::EclLayoutAccess layout = profile().gameConfig().getLayoutAccess();
	ECL::AddressSpace &mem = _eclVm->getMemory();
	HostWildernessEnvironment wildEnv(mem, layout, clockAddresses(layout),
		_party, effectsRuntime(), getGameState(), _location,
		_wildernessAtlas);
	const uint16 blockAddr =
		layout.vmGlobalField(kVmGlobalFieldMovementBlock).vmAddr;
	if (mem.read8(blockAddr) < 0xFF) {
		WildernessTravel travel;
		travel.step(wildEnv, _travelDir);
	}
	mem.write8(blockAddr, 0);

	// Sync the committed wilderness position back to the view. No step
	// sound: MovePartyWilderness plays none.
	const uint16 wx = mem.read8(layout.vmField(kVmFieldWildernessX).vmAddr);
	const uint16 wy = mem.read8(layout.vmField(kVmFieldWildernessY).vmAddr);
	inGameView->setMapPosition(wx, wy, inGameView->getMapDir());

	if (wildEnv.transitionsDue()) {
		const VmResult onSearch =
			runEclEntryPoint(ECL::kEclRuntimeOnSearchEntry);
		if (onSearch == VM_YIELD) {
			_eclFlags.suspended = true;
			return;
		}
		if (!runNewEclDone())
			return;
	}
	restoreSelectionIfPresent(savedSelection);
}

} // namespace Poolrad
} // namespace Goldbox
