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

#include "common/engine_data.h"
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
#include "goldbox/data/pascal_string_buffer.h"
#include "goldbox/data/strings_data.h"
#include "goldbox/poolrad/data/poolrad_character.h"
#include "common/tokenizer.h"
#include "goldbox/poolrad/data/legacy_save_utils.h"
#include "goldbox/poolrad/data/poolrad_rules_provider.h"
#include "goldbox/poolrad/data/poolrad_vm_layout.h"
#include "goldbox/poolrad/poolrad.h"
#include "goldbox/ecl/ecl_decoder.h"
#include "goldbox/poolrad/ecl/poolrad_engine_host_impl.h"
#include "goldbox/poolrad/native_save.h"
#include "goldbox/poolrad/poolrad_runtime_exchange.h"
#include "goldbox/game_factory.h"
#include "goldbox/spells/spell_casting.h"
#include "goldbox/runtime/runtime_time.h"
#include "goldbox/poolrad/rest_operation.h"
#include "goldbox/poolrad/wilderness_travel.h"
#include "goldbox/poolrad/wilderness_map.h"
#include "goldbox/poolrad/wilderness_atlas.h"
#include "goldbox/poolrad/spell_preparation.h"
#include "goldbox/poolrad/program_services.h"
#include "goldbox/core/direction.h"
#include "goldbox/core/coords.h"
//#include "goldbox/poolrad/gfx/cursors.h"

#include "goldbox/poolrad/console.h"

#include <stdio.h>

namespace Goldbox {
namespace Poolrad {

namespace {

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

static const Goldbox::TimeFieldAddresses kPoolradClockAddrs = {{
	0x49C5, // units
	0x49C7, // minuteOnes
	0x49C8, // minuteTens
	0x49C9, // hour
	0x49CA, // day
	0x49CB, // month
	0x49CC  // yearLo
}};

static const uint8 kCampfirePicId = 29;

} // namespace

PoolradEngine *g_engine;

int kForceLinkPoolrad = 0;

namespace {
GameFactory::Registrar<PoolradEngine> sPoolradRegistrar(GAMETYPE_POOLRAD);
} // namespace

//Data::Character PoolradEngine::_party[MAX_CHARACTERS];

PoolradEngine::PoolradEngine(OSystem *syst, const GoldboxGameDescription *gameDesc) :
		Goldbox::Engine(syst, gameDesc) {
	g_engine = this;
	Goldbox::Data::Rules::setRulesProvider(&PoolradRulesProvider::instance());
}

PoolradEngine::~PoolradEngine() {
	g_engine = nullptr;
	delete _views;
	delete _iconManager;
}

void PoolradEngine::initializePath(const Common::FSNode &gamePath) {
	Engine::initializePath(gamePath);
	//SearchMan.addDirectory("data", gamePath.getChild("rom").getChild("data"), 0, 3);
}

void PoolradEngine::setup() {
	// Keep the framework entrypoint explicit in Poolrad while reusing
	// the generic phased setup pipeline from Goldbox::Engine.
	Engine::setup();
}

void PoolradEngine::initGameDefaults() {
    if (!_eclVm)
        return;

    ECL::AddressSpace &mem = _eclVm->getMemory();
    ECL::EclLayoutAccess layout = _eclConfig.getLayoutAccess();

    // Mirror GAME_Init: zero all 4 VM banks.
    // VM constructor already zeroes flat memory, but be explicit for clarity.
    // Bank ranges: GEO 0x4900-0x4CFF, DAT 0x6B00-0x6EFF,
    //              HEAP 0x9700-0x98FF, ECL 0x9900-0xB6FF.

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

    // WORD_ECL_PC = 0x9900 (script start, matches original)
    mem.write16LE(layout.runtimeField(ECL::kEclRuntimePc), 0x9900);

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
//	Engine::gItemProps.debugStorage(); //TODO: Remove this line later
	items.close();

	if (!_strings.load("global_strings.yml")) {
		error("Failed to open global_strings.yml");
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
	PoolradEngine *engine = Poolrad::g_engine;
	if (!engine || !engine->_eclVm || tagAddr < 0x9900)
		return false;
	const uint32 key = ((uint32)engine->_eclVm->getScriptId() << 16) | (uint16)(tagAddr - 0x9900);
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
	// DAX families in load order; "%d" is the DOS area number. Each platform
	// format maps a family to its own file names.
	static const uint16 kAllAreas = 0x1FE; // areas 1-8
	static const struct {
		const char *pattern;
		uint16 dosAreas;
	} kFamilies[] = {
		{ "8x8d%d", kAllAreas },
		{ "bacpac", 0 },
		{ "dungcom", 0 },
		{ "randcom", 0 },
		{ "sqrpaci", 0 },
		{ "wildcom", 0 },
		{ "geo%d", kAllAreas },
		{ "pic%d", kAllAreas },
		{ "cpic%d", kAllAreas },
		{ "mon%dcha", kAllAreas },
		{ "mon%ditm", kAllAreas },
		{ "mon%dspc", 0x1F4 }, // areas 2, 4-8
		{ "item%d", kAllAreas },
		{ "sprit%d", kAllAreas },
		{ "walldef%d", kAllAreas },
		{ "ecl%d", kAllAreas },
		{ "final%d", 0x20 }, // area 5
		{ "body%d", kAllAreas },
		{ "head%d", kAllAreas },
		{ "title", 0 },
		{ "cbody", 0 },
		{ "chead", 0 },
		{ "comspr", 0 }
	};

	for (uint i = 0; i < ARRAYSIZE(kFamilies); ++i)
		getDaxManager().loadFamily(kFamilies[i].pattern, kFamilies[i].dosAreas);
}

bool PoolradEngine::initializeRuntimeSystems() {
	// Wire subsystem pointers on base Engine
	EffectHandler *eh = new EffectHandler();
	eh->setupHandlers();
	_effectHandler = eh;

	_spellCasting = new Spells::SpellCastingService();

	// Setup game views
	_views = new Views::Views();
	addView("Title");

	// Phase 1: initialise ECL VM runtime
	// 1. Construct VM (memory is owned by VM; no syscall handler yet).
	_eclVm.reset(new ECL::EclVM(&_eclConfig));
	// The PC-98 ECL keeps its (Japanese) inline strings as plain text.
	ECL::setPlainInlineStrings(getPlatform() == Common::kPlatformPC98);
	// 2. Construct game host (needs a pointer into VM memory).
	_eclHost.reset(new PoolradEngineHostImpl(this, &_eclVm->getMemory()));
	// 3. Wire host as the VM's syscall dispatch target.
	_eclVm->setSyscallHandler(_eclHost.get());
	// 4. Runtime exchange bridge (generic contract + Poolrad mapping).
	_runtimeExchange.reset(new PoolradRuntimeExchange(this));

	// Phase 2: write GAME_Init defaults so VM memory is valid for
	// save/load even from the main menu (matches original behavior).
	initGameDefaults();

	return true;
}

void PoolradEngine::onGameStateEnter(GameState prev, GameState next) {
	Views::View *view = nullptr;
	debug(2, "PoolradEngine::onGameStateEnter prev=%d next=%d", (int)prev,
		(int)next);

	if (isMapRuntimeState(next) && (!isMapRuntimeState(prev) || prev != next)) {
		// Camp keeps the map context: entering or leaving it only redraws
		// the map view (EclVm.EnterCamp), it never re-runs ONINIT.
		const bool campFromMap = (next == GS_CAMPING && isMapRuntimeState(prev));
		const bool campToMap = (prev == GS_CAMPING
			&& (next == GS_DUNGEON_MAP || next == GS_WILDERNESS_MAP));
		if (!campFromMap && !campToMap) {
			_mapRuntimeNeedsInit = true;
			debug(2, "PoolradEngine::onGameStateEnter map runtime init requested for state=%d",
				(int)next);
		}
	}

	switch (next) {
	case GS_START_MENU:
		debug(2, "PoolradEngine::onGameStateEnter -> replaceView(Title, true)");
		replaceView("Title", true);
		view = dynamic_cast<Views::View *>(findView("Title"));
		if (view) {
			view->onEnter(next);
		}
		break;
	case GS_SHOP:
		debug(2, "PoolradEngine::onGameStateEnter -> replaceView(InGame) [SHOP]");
		// InGameView kModeShop: drawMainScreenWindows(true) + NPC portrait at (3,3).
		replaceView("InGame");
		view = dynamic_cast<Views::View *>(findView("InGame"));
		if (view)
			view->onEnter(next);
		break;
	case GS_CAMPING:
		debug(2, "PoolradEngine::onGameStateEnter -> replaceView(InGame) [CAMPING]");
		// Host-layer resource preparation for camp mode: preload campfire
		// picture so the viewport draw path can consume PictureDisplayCache.
		getPictureDisplayCache().load(0xFF, kCampfirePicId);
		// InGameView kModeCamping: drawMainScreenWindows(true) + camp state area.
		replaceView("InGame");
		view = dynamic_cast<Views::View *>(findView("InGame"));
		if (view)
			view->onEnter(next);
		break;
	case GS_DUNGEON_MAP:
		debug(2, "PoolradEngine::onGameStateEnter -> replaceView(InGame) [DUNGEON]");
		// InGameView kModeDungeon: drawMainScreenWindows(true) + 3D view + party panel.
		replaceView("InGame");
		view = dynamic_cast<Views::View *>(findView("InGame"));
		if (view)
			view->onEnter(next);
		break;
	case GS_WILDERNESS_MAP:
		debug(2, "PoolradEngine::onGameStateEnter -> replaceView(InGame) [WILDERNESS]");
		// InGameView kModeWilderness: drawMainScreenWindows(false) + area-map block.
		replaceView("InGame");
		view = dynamic_cast<Views::View *>(findView("InGame"));
		if (view)
			view->onEnter(next);
		break;
	case GS_AFTER_COMBAT:
		debug(2, "PoolradEngine::onGameStateEnter -> replaceView(InGame) [AFTER_COMBAT]");
		// InGameView kModeAfterCombat: drawMainScreenWindows(true) + loot panel.
		replaceView("InGame");
		view = dynamic_cast<Views::View *>(findView("InGame"));
		if (view)
			view->onEnter(next);
		break;
	case GS_COMBAT:
		debug(2, "PoolradEngine::onGameStateEnter -> replaceView(InGame) [COMBAT]");
		// InGameView kModeCombat: layout to be defined.
		replaceView("InGame");
		view = dynamic_cast<Views::View *>(findView("InGame"));
		if (view)
			view->onEnter(next);
		break;
	case GS_END_GAME:
		debug(2, "PoolradEngine::onGameStateEnter -> GameOver [END_GAME]");
		getGameText().clearMessageArea();
		replaceView(findView("GameOver"), true);
		break;
	default:
		debug(2, "PoolradEngine::onGameStateEnter no explicit view mapping for state=%d",
			(int)next);
		break;
	}
}

GUI::Debugger *PoolradEngine::getConsole() {
	return new Console();
}

ECL::AddressSpace *PoolradEngine::getEclMemory() {
	if (!_eclVm)
		return nullptr;
	return &_eclVm->getMemory();
}

const ECL::AddressSpace *PoolradEngine::getEclMemory() const {
	if (!_eclVm)
		return nullptr;
	return &_eclVm->getMemory();
}

bool PoolradEngine::isSaveBoundaryStable() const {
	// Feed the live engine state into the pure, headless-testable predicate
	// (GB13-033 24.2, Requirement 30.3). hasPendingTransaction is reserved for
	// 24.3's transaction tracking; there is no half-applied-transaction signal
	// to query yet, so it is left false (conservative: the other gates already
	// exclude mid-operation states).
	NativeSave::SaveBoundaryState st;
	st.gameState = getGameState();
	st.vmSuspended = _eclFlags.suspended;
	st.hasPendingHostRequest =
		(_eclHost && _eclHost->hasPendingAsync());
	st.hasPendingTransaction = false;
	return NativeSave::isSaveBoundaryStable(st);
}

Common::Error PoolradEngine::syncGameState(Common::Serializer &s) {
	// GB13-033: SAVE drives the native versioned schema here. LOAD is handled
	// transactionally in loadGameStream() over the raw stream (24.3), so this
	// seam is save-only in practice; NativeSave::sync() guards against a stray
	// Serializer-only load.
	return NativeSave::sync(s, *this);
}

Common::Error PoolradEngine::loadGameStream(Common::SeekableReadStream *stream) {
	// GB13-033 24.3: transactional native load. Parse into a temporary,
	// validate against this engine, then swap in. A malformed/truncated/
	// wrong-profile/missing-resource load returns the first error with the
	// previous game intact.
	if (!stream) {
		return Common::Error(Common::kReadingFailed,
			"Goldbox: no stream to load from");
	}
	return NativeSave::loadNative(*stream, *this);
}

bool PoolradEngine::canSaveGameStateCurrently(Common::U32String *msg) {
	// GB13-033 24.2 (Requirement 30.3): AND the engine-family sentinel with the
	// live save-boundary predicate. While kNativeSaveImplemented is false this
	// is always false (native save is not advertised); once 24.3 flips it on,
	// saving is still DISABLED in combat/rest/modal/suspended contexts.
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

Data::DaxBlockGeo *PoolradEngine::getGeoBlockById(uint8 mapId) {
	return dynamic_cast<Data::DaxBlockGeo *>(
		getDaxGeo().getBlockById(mapId));
}

Data::DaxBlockGeo *PoolradEngine::getActiveGeoBlock() {
	// The renderer needs the GEO block that was actually loaded into
	// RuntimeGeoBlock (kVmFieldGeoBlockId), NOT the ECL script ID
	// (byteMapId / kVmFieldSavedEclId). These can differ when a map
	// uses a different ECL script than its GEO block number.
	const RuntimeGeoBlock &rtGeo = getRuntimeGeo();
	if (!rtGeo.isLoaded())
		return nullptr;
	return getGeoBlockById(rtGeo.blockId());
}

bool PoolradEngine::captureRuntimeMapSnapshot(
		::Goldbox::RuntimeMapSnapshot &snapshot) const {
	const RuntimeExchange *exchange = getRuntimeExchange();
	if (!exchange)
		return false;

	return exchange->captureMapSnapshot(snapshot) && snapshot.valid;
}

bool PoolradEngine::getActiveMapPosition(uint16 &x, uint16 &y,
		uint8 &dir) const {
	::Goldbox::RuntimeMapSnapshot snapshot;
	if (!captureRuntimeMapSnapshot(snapshot))
		return false;

	x = snapshot.dungeonPos.x;
	y = snapshot.dungeonPos.y;
	dir = snapshot.dungeonDir;
	return true;
}

void PoolradEngine::closeWinGame() {
	RuntimeExchange *exchange = getRuntimeExchange();
	if (exchange)
		exchange->signalAsync(RuntimeExchange::kAsyncWinGameDone);
	restoreCallerLocation();

	replaceView("InGame");
	Views::View *view = dynamic_cast<Views::View *>(findView("InGame"));
	if (view)
		view->onEnter(getGameState());
	if (_eclHost)
		_eclHost->refreshViewport();
}

uint8 PoolradEngine::getGameSpeed() const {
	const ECL::AddressSpace *mem = getEclMemory();
	if (!mem)
		return 1;

	const ECL::EclLayoutAccess layout = _eclConfig.getLayoutAccess();
	const uint8 speed = mem->read8(layout.vmField(kVmFieldGameSpeed).vmAddr);
	return (speed == 0) ? 1 : speed;
}

void PoolradEngine::closePartyMenuService() {
	RuntimeExchange *exchange = getRuntimeExchange();
	if (exchange)
		exchange->signalAsync(RuntimeExchange::kAsyncPartyMenuDone);
	restoreCallerLocation();

	replaceView("InGame");
	Views::View *view = dynamic_cast<Views::View *>(findView("InGame"));
	if (view)
		view->onEnter(getGameState());
	if (_eclHost)
		_eclHost->refreshViewport();
}

uint8 PoolradEngine::trainingHallClasses() const {
	const ECL::AddressSpace *mem = getEclMemory();
	if (!mem)
		return 0;

	const ECL::EclLayoutAccess layout = _eclConfig.getLayoutAccess();
	const VmFieldLocation loc =
		layout.vmGlobalField(kVmGlobalFieldTrainingClasses);
	if (!VmLayout::isValid(loc))
		return 0;
	return mem->read8(loc.vmAddr);
}

void PoolradEngine::setLegacyMenuStatus(uint8 status) {
	_legacySharedState.byteMenuStatus = status;

	if (!_eclVm)
		return;

	ECL::EclLayoutAccess layout = _eclConfig.getLayoutAccess();
	ECL::AddressSpace &mem = _eclVm->getMemory();
	const uint16 menuStatusAddr = layout.runtimeField(ECL::kEclRuntimeMenuStatus);
	if (ECL::EclRuntimeLayout::isValidVmAddr(menuStatusAddr))
		mem.write8(menuStatusAddr, status);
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
	auto writeVmBlockWord = [&](uint16 firstVmAddr, uint16 wordCount) {
		for (uint16 i = 0; i < wordCount; ++i) {
			const uint16 addr = static_cast<uint16>(firstVmAddr + i);
			if (records.bigEndian)
				out.writeByte(0);
			out.writeByte(mem->read8(addr));
			if (!records.bigEndian)
				out.writeByte(0);
		}
	};

	auto writeVmBlockByte = [&](uint16 startAddr, uint32 size) {
		for (uint32 i = 0; i < size; ++i)
			out.writeByte(mem->read8(static_cast<uint16>(startAddr + i)));
	};

	// BYTE_FAVAIL: the DOS disk set the numbered DAX files come from. Not
	// used by ScummVM; the Amiga has no such byte.
	if (files.diskByte)
		out.writeByte(3);

	// SaveLoad: zone0 settings := monsterPics * 2 + portraitsOn.
	mem->write8(0x49FF, (uint8)((_monsterPics ? 2 : 0) | (_portraitsOn ? 1 : 0)));

	writeVmBlockWord(0x4900, 0x0400); // VMBANK0_WORLD_STATE (0x0400 words = 0x0800 bytes)
	writeVmBlockWord(0x6B00, 0x0400); // VMBANK1_PARTY_STATE (0x0400 words = 0x0800 bytes)
	writeVmBlockWord(0x9700, 0x0200); // VMBANK2_COMBAT_STATE (0x0200 words = 0x0400 bytes)
	// VMBANK3_ECL_SCRIPT (byte-addressed): 0x1E00 bytes, PC-98 0x2668.
	writeVmBlockByte(0x9900, files.eclSize);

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

uint8 PoolradEngine::currentEclId() {
	ECL::AddressSpace *mem = getEclMemory();
	if (!mem)
		return 0;
	ECL::EclLayoutAccess layout = _eclConfig.getLayoutAccess();
	return mem->read8(layout.vmField(kVmFieldSavedEclId).vmAddr);
}

static Common::String lowerExt(const char *ext) {
	Common::String lower(ext);
	lower.toLowercase();
	return lower;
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
	const LegacyBank kLegacyBanks[] = {
		{ 0x4900, 0x0400, true },  // VMBANK0_WORLD_STATE
		{ 0x6B00, 0x0400, true },  // VMBANK1_PARTY_STATE
		{ 0x9700, 0x0200, true },  // VMBANK2_COMBAT_STATE
		{ 0x9900, files.eclSize, false }  // VMBANK3_ECL_SCRIPT (PC-98 0x2668)
	};
	static const uint kLegacyBankCount = ARRAYSIZE(kLegacyBanks);
	Common::Array<uint8> bankData[kLegacyBankCount];

	// Skip the leading BYTE_FAVAIL disk set byte (DOS only).
	if (files.diskByte)
		in->readByte();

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
		pc->load(*charStream, records);
		// A short file reads past its end without an I/O error.
		const bool charFailed = charStream->err() || charStream->eos();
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
			Data::legacyDir(savePath, files.partyItemDir), base, slot,
			files.itemExt, lowerExt(files.itemExt), itmResolvedPath, itmStream);
		// .ITM/.SPC are optional, but one that exists must parse whole.
		bool companionFailed = false;
		if (itmLoaded && itmStream) {
			if (!pc->inventory.loadFromStream(*itmStream, records)) {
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
			Data::legacyDir(savePath, files.partyEffectDir), base, slot,
			files.effectExt, lowerExt(files.effectExt), spcResolvedPath, spcStream);
		if (spcLoaded && spcStream) {
			if (!pc->effects.loadFromStream(*spcStream, records)) {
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
	// A DOS or Amiga save fills only 0x1E00 bytes of the PC-98 buffer.
	for (uint16 i = 0; i < PoolradMemoryLayout::eclScriptSize(); ++i)
		mem->write8(static_cast<uint16>(0x9900 + i), 0);
	for (uint b = 0; b < kLegacyBankCount; ++b) {
		mem->loadBytes(kLegacyBanks[b].vmAddr, Common::Span<const uint8>(
			bankData[b].data(), bankData[b].size()));
	}

	// SaveLoad: monsterPics := settings div 2, portraitsOn := settings and 1.
	{
		const uint8 settings = mem->read8(0x49FF);
		_monsterPics = (settings >> 1) != 0;
		_portraitsOn = (settings & 1) != 0;
	}

	// Restore system bank position (not included in VM bank dumps).
	ECL::EclLayoutAccess layout = _eclConfig.getLayoutAccess();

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

	// Debug: dump key addresses after VM bank restore to verify save data integrity.
	{
		const uint8 val4AC5 = mem->read8(0x4AC5);
		const uint16 val4AC5_w = mem->read16LE(0x4AC5);
		const uint8 val4A17 = mem->read8(0x4A17);
		const uint16 val4A17_w = mem->read16LE(0x4A17);
		debug(1, "PoolradEngine::loadGameSlotX86 POST-RESTORE: "
			"mem[0x4AC5]=0x%02X (word=0x%04X) mem[0x4A17]=0x%02X (word=0x%04X)",
			(unsigned)val4AC5, (unsigned)val4AC5_w,
			(unsigned)val4A17, (unsigned)val4A17_w);
		// Dump a few bytes around 0x4AC5 for context.
		debug(1, "PoolradEngine::loadGameSlotX86 DUMP 0x4AC0-0x4ACF: "
			"%02X %02X %02X %02X %02X %02X %02X %02X "
			"%02X %02X %02X %02X %02X %02X %02X %02X",
			(unsigned)mem->read8(0x4AC0), (unsigned)mem->read8(0x4AC1),
			(unsigned)mem->read8(0x4AC2), (unsigned)mem->read8(0x4AC3),
			(unsigned)mem->read8(0x4AC4), (unsigned)mem->read8(0x4AC5),
			(unsigned)mem->read8(0x4AC6), (unsigned)mem->read8(0x4AC7),
			(unsigned)mem->read8(0x4AC8), (unsigned)mem->read8(0x4AC9),
			(unsigned)mem->read8(0x4ACA), (unsigned)mem->read8(0x4ACB),
			(unsigned)mem->read8(0x4ACC), (unsigned)mem->read8(0x4ACD),
			(unsigned)mem->read8(0x4ACE), (unsigned)mem->read8(0x4ACF));
	}

	if (loadIntoRuntime) {
		// Non-GS_START_MENU: BOOL_GAME_LOADED=true path.
		restoreLoadedMapResources(savedMapId, vmMapType);
	} else {
		// GS_START_MENU: BOOL_GAME_LOADED=false path.
		// Original stays at title screen; player presses 'B' (Begin) which
		// triggers GB_EngineMain -> ECL_LoadBlock(BYTE_MAP_ID) -> ON_INIT.
		// Pre-load the ECL block from DAX now so it's ready for the 'B'
		// transition. The actual state change happens in the title view.
		const uint8 mapId = savedMapId;
		debug(2, "PoolradEngine::loadGameSlotX86 GS_START_MENU: preloading ECL block %u from DAX",
			(unsigned)mapId);

		Goldbox::Data::DaxBlock *eclBlock =
			getDaxManager().getEcl().getBlockById(mapId);
		if (eclBlock && eclBlock->_data.size() > 2 && _eclVm) {
			// Original zeroes VMBANK3 (0x1E00 bytes, PC-98 0x2668) before loading.
			for (uint16 i = 0; i < PoolradMemoryLayout::eclScriptSize(); ++i)
				mem->write8(static_cast<uint16>(0x9900 + i), 0);
			// ECL_LoadBlock skips first 2 bytes (size header) then copies
			// into VMBANK3. loadProgram handles the full sequence.
			Common::Span<const uint8> eclData(
				eclBlock->_data.data() + 2,
				eclBlock->_data.size() - 2);
			_eclVm->loadProgram(eclData, mapId);
			debug(2, "PoolradEngine::loadGameSlotX86 ECL block %u loaded (%u bytes)",
				(unsigned)mapId,
				(unsigned)(eclBlock->_data.size() - 2));
		} else {
			warning("PoolradEngine::loadGameSlotX86 ECL block %u not found or too small",
				(unsigned)mapId);
		}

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
	// GB13-021: reconstruct the authoritative location TYPE from the persisted
	// active script id + indoor/3D-view flag (the location type and coords,
	// not re-derived from the indoor flag alone). A transient sub-loop state
	// (CAMPING/SHOP/COMBAT) always resumes into the map state its location
	// implies.
	const uint8 loadedMapId = mem->read8(layout.vmField(kVmFieldSavedEclId).vmAddr);
	const uint8 loadedIndoorFlag =
		mem->read8(layout.vmField(kVmFieldIndoorModeFlag).vmAddr);
	const uint8 loadedView3dFlag = (loadedIndoorFlag != 0) ? 1 : 0;
	_location.kind = LocationContext::classify(loadedMapId, loadedView3dFlag);
	_location.syncRegion();
	_location.activeEclId = loadedMapId;
	_location.activeGeoId = loadedMapId;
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

void PoolradEngine::restoreLoadedMapResources(uint8 eclId,
		uint8 legacyMapType) {
	ECL::AddressSpace *mem = getEclMemory();
	if (!mem)
		return;
	ECL::EclLayoutAccess layout = _eclConfig.getLayoutAccess();

	// Original GB_EngineMain skips ECL_LoadBlock (bytes already in VMBANK3
	// from save) but still calls ECL_LoadHeader to parse entry points.
	if (_eclVm)
		_eclVm->loadProgramFromMemory(eclId);

	if (_eclHost) {
		if (legacyMapType < 2) {
			_eclHost->loadGeoBlock(
				mem->read8(layout.vmField(kVmFieldGeoBlockId).vmAddr));

			static const uint16 kGeoSavedWallBlockBase = 0x4AF9;
			static const uint16 kGeoSavedWallSlotBase  = 0x4AFC;
			for (uint8 wallSlot = 1; wallSlot <= 3; ++wallSlot) {
				const int16 blockId = static_cast<int16>(static_cast<int8>(mem->read8(
					static_cast<uint16>(kGeoSavedWallBlockBase + wallSlot))));
				const uint8 setSlot = mem->read8(
					static_cast<uint16>(kGeoSavedWallSlotBase + wallSlot));
				if (blockId >= 0)
					_eclHost->loadWallSet(static_cast<uint8>(blockId & 0xFF), setSlot);
			}
		} else {
			_eclHost->loadIconBlock();
		}

		// GFX_SetDefaultColors(6,7,0,0xb) before GB_EngineMain.
		_eclHost->setDefaultSkyboxColors();
	}

	const uint16 skyboxFlag = layout.runtimeField(
		ECL::kEclRuntimeSkyboxRedrawFlag);
	if (ECL::EclRuntimeLayout::isValidVmAddr(skyboxFlag))
		mem->write8(skyboxFlag, 1);
	if (g_events) {
		g_events->postEclStateMessage(EclVmMessage::ST_SKYBOX_DIRTY, 1,
			EclVmMessage::VT_UINT8);
	}
}

void PoolradEngine::rebuildAfterLoad(GameState state, bool intoRuntime) {
	// Completions minted before the load must not touch the loaded state.
	if (_eclHost)
		_eclHost->bumpPendingGeneration();

	_eclFlags.suspended = false;
	_hasSavedCallerLocation = false;
	_legacySharedState.byteGameState = state;
	_legacySharedState.boolStateLoaded = intoRuntime;
	if (_eclVm)
		_eclVm->stateLoaded = intoRuntime;

	// A runtime load re-enters even when the state is unchanged, and rebuilds
	// the map also when loading from camp, which onGameStateEnter treats as a
	// plain redraw. A transfer load keeps the current menu.
	setGameState(state, intoRuntime);
	if (intoRuntime && isMapRuntimeState(state))
		_mapRuntimeNeedsInit = true;
}

bool PoolradEngine::getDebugWallSetState(int slot,
		DebugWallSetState &state) const {
	if (!_eclHost || slot < 1 || slot > 3)
		return false;

	const PoolradEngineHostImpl::WallSetRuntimeState &hostState =
		_eclHost->wallSetState(slot);
	state.loaded = hostState.loaded;
	state.walldefBlockId = hostState.walldefBlockId;
	state.tileBlockId = hostState.tileBlockId;
	state.chunkIndex = hostState.chunkIndex;
	return true;
}

bool PoolradEngine::queueInGameCommand(Views::InGameView::InGameCommand cmd) {
	Views::InGameView *inGameView = getInGameView();
	if (!inGameView)
		return false;

	inGameView->queueCommand(cmd);
	return true;
}

bool PoolradEngine::tick() {
	bool handled = Goldbox::Events::tick();

	if (_mapRuntimeNeedsInit && !_eclFlags.suspended &&
			isMapRuntimeState(getGameState())) {
		initializeMapRuntimeForState(getGameState());
	}

	if (_eclFlags.suspended && _eclHost && _eclVm) {
		_eclHost->tickAsyncMenuPicture();
		bool readyToResume = false;
		const bool hasAsync = _eclHost->hasPendingAsync();
		const bool asyncReady = hasAsync ? _eclHost->isPendingAsyncReady() : false;
		if (!hasAsync) {
			readyToResume = true;
		} else if (asyncReady) {
			const VmResult finalizeResult = _eclHost->finalizePendingAsync();
			if (finalizeResult == VM_OK) {
				readyToResume = true;
			} else if (finalizeResult == VM_ERROR || finalizeResult == VM_HALTED) {
				_eclFlags.suspended = false;
				if (_campEntryPending) {
					_campEntryPending = false;
					if (finalizeResult == VM_HALTED)
						enterCampAfterOnRest();
				}
				if (_wildernessMove.pending) {
					if (finalizeResult == VM_HALTED)
						continueWildernessMove();
					else
						_wildernessMove = WildernessMoveState();
				}
			}
		}
		if (readyToResume) {
			_eclFlags.suspended = false;
			const VmResult resume =
				executeEclAtScriptAddress(_eclVm->getPC());
			if (resume == VM_YIELD) {
				_eclFlags.suspended = true;
			} else if (_campEntryPending) {
				_campEntryPending = false;
				enterCampAfterOnRest();
			} else if (_wildernessMove.pending) {
				if (resume == VM_ERROR)
					_wildernessMove = WildernessMoveState();
				else
					continueWildernessMove();
			} else if (_mapRuntimeReady
					&& (_eclVm->eclReady || _newEclPhase != kNewEclIdle))
				runNewEclDone();
			else if (!_mapRuntimeReady && isMapRuntimeState(getGameState())) {
				// ONINIT yielded and has now completed. Do post-init refresh.
				if (getGameState() != GS_WILDERNESS_MAP) {
					if (_eclVm->screenRefresh) {
						Views::InGameView *igv = getInGameView();
						if (igv)
							igv->applyScreenByState(getGameState());
						_eclVm->screenRefresh = false;
						_eclFlags.screenRefresh = false;
					}
					if (_eclHost)
						_eclHost->refreshViewport();
				}
				// Sync VM position → InGameView.
				Views::InGameView *syncIgv = getInGameView();
				if (syncIgv && _eclVm) {
					ECL::AddressSpace &m = _eclVm->getMemory();
					ECL::EclLayoutAccess l = _eclConfig.getLayoutAccess();
					const uint16 x = m.read8(l.vmGlobalField(kVmGlobalFieldDungeonX).vmAddr);
					const uint16 y = m.read8(l.vmGlobalField(kVmGlobalFieldDungeonY).vmAddr);
					const uint8 d = static_cast<uint8>(m.read8(l.vmGlobalField(kVmGlobalFieldDungeonDir).vmAddr) & 0x03);
					syncIgv->setMapPosition(x, y, static_cast<uint8>(d * 2));
				}
				_mapRuntimeReady = true;
				if (g_events) {
					g_events->postEclStateMessage(
						EclVmMessage::ST_INGAME_MENU_VISIBLE,
						1, EclVmMessage::VT_UINT8);
				}
			}
		}
	}

	if (isMapRuntimeState(getGameState())) {
		dispatchPlayerCommand();
		refreshLegacySharedRuntimeState();
	}

	return handled;
}

VmResult PoolradEngine::executeEclAtScriptAddress(uint16 scriptPc,
		uint32 maxSteps) {
	if (!_eclVm)
		return VM_ERROR;

	const VmResult r = _eclVm->runAtScriptAddress(scriptPc, maxSteps);
	_eclFlags.suspended = (r == VM_YIELD);
	return r;
}

GameState PoolradEngine::mapStateForLocation(const LocationContext &ctx) {
	// GB13-021: the map state a location implies, used for service return
	// instead of unconditionally choosing GS_DUNGEON_MAP. Wilderness kinds
	// (west/central/east) resume GS_WILDERNESS_MAP; dungeon resumes
	// GS_DUNGEON_MAP.
	return ctx.isWilderness() ? GS_WILDERNESS_MAP : GS_DUNGEON_MAP;
}

void PoolradEngine::saveCallerLocation() {
	// Capture the caller location before a camp/shop/temple/battle sub-loop so
	// its EXIT can resume the map state it came from (GB13-021 AC 3).
	_savedCallerLocation = _location;
	_hasSavedCallerLocation = true;
}

bool PoolradEngine::restoreCallerLocation() {
	// Restore the saved caller location on service EXIT. A NEW ECL transition
	// does not call this; it replaces _location via initializeMapRuntimeForState
	// instead.
	if (!_hasSavedCallerLocation)
		return false;
	_location = _savedCallerLocation;
	_hasSavedCallerLocation = false;
	return true;
}

bool PoolradEngine::isMapRuntimeState(GameState state) const {
	return state == GS_DUNGEON_MAP || state == GS_WILDERNESS_MAP
		|| state == GS_SHOP || state == GS_CAMPING
		|| state == GS_AFTER_COMBAT || state == GS_COMBAT;
}

Views::InGameView *PoolradEngine::getInGameView() {
	UIElement *view = findView("InGame");
	if (!view)
		return nullptr;
	return dynamic_cast<Views::InGameView *>(view);
}

void PoolradEngine::applyLocationContext(
		const ::Goldbox::RuntimeMapSnapshot &snapshot, GameState dungeonState) {
	ECL::EclLayoutAccess layout = _eclConfig.getLayoutAccess();
	ECL::AddressSpace &mem = _eclVm->getMemory();
	const uint16 rtGameStateAddr = layout.runtimeField(ECL::kEclRuntimeGameState);

	// GB13-021 NewEclDone: start every on-load entry as Dungeon, then assign a
	// wilderness kind ONLY when the 3D-view flag is zero (indoor flag clear)
	// AND the active script id is one of the three wilderness scripts
	// (25/26/27 = 0x19/0x1A/0x1B). classify() is the single boundary; it
	// distinguishes west/central/east (region 0/13/26) rather than collapsing
	// them. The authoritative location context is the TYPE owner; the game
	// state and mapType are derived from it.
	const uint8 mapId = snapshot.mapId;
	const uint8 view3dFlag = snapshot.indoorMode ? 1 : 0;
	_location.kind = LocationContext::classify(mapId, view3dFlag);
	_location.syncRegion();
	_location.activeEclId = mapId;
	_location.activeGeoId = snapshot.mapId;
	_location.dungeonPos = snapshot.dungeonPos;
	_location.dungeonDir = snapshot.dungeonDir & 0x03;
	_location.wildernessPos = snapshot.wildernessPos;
	_location.indoorRender = snapshot.indoorMode;

	// GB13-024 (Req 39.4): YarashComplete one-time world change at the
	// NewEclDone CENTRAL-REGION gate. Runs ONCE when (mission == 254 AND
	// pyramid-left == 0), opening the river by flipping the persistent
	// pyramid-left flag. Guarded by that same persistent flag so it is
	// idempotent across redraw and survives service/battle return and
	// save/load. This does NOT change the GB13-021 location classification
	// above - it only consults the already-classified kind and the persistent
	// world-state, then mutates the one-time flag. The exact mission=254 field
	// and river-open bit are OPEN; the once-only STRUCTURE is driven through
	// the HostYarashWorldState predicates, never a guessed address.
	if (_location.kind == LocationKind::WildernessCentral) {
		HostYarashWorldState yarashWorld(mem, layout);
		WildernessMap::runYarashComplete(yarashWorld);
	}

	if (_location.isWilderness())
		_legacySharedState.byteGameState = GS_WILDERNESS_MAP;
	else
		_legacySharedState.byteGameState = dungeonState;

	if (ECL::EclRuntimeLayout::isValidVmAddr(rtGameStateAddr)) {
		mem.write8(rtGameStateAddr,
			static_cast<uint8>(_legacySharedState.byteGameState));
		if (g_events) {
			g_events->postEclStateMessage(EclVmMessage::ST_GAME_STATE,
				static_cast<uint16>(_legacySharedState.byteGameState),
				EclVmMessage::VT_UINT8);
		}
	}
}

void PoolradEngine::initializeMapRuntimeForState(GameState state) {
	debug(3, "PoolradEngine::initializeMapRuntimeForState state=%d", (int)state);
	_mapRuntimeNeedsInit = false;
	_mapRuntimeReady = false;
	_newEclPhase = kNewEclIdle;
	_campEntryPending = false;
	_wildernessMove = WildernessMoveState();

	// Clear menu row 24 immediately (visible before message dispatch).
	Graphics::Screen *screen = getScreen();
	if (screen) {
		screen->fillRect(Common::Rect(0, 24 * FONT_H, screen->w, 25 * FONT_H), 0);
	}

	// Hide the in-game menu during ONINIT.
	if (g_events) {
		g_events->postEclStateMessage(EclVmMessage::ST_INGAME_MENU_VISIBLE,
			0, EclVmMessage::VT_UINT8);
	}

	_eclFlags.wallsetReady = false;
	_eclFlags.geoReady = false;
	_eclFlags.mapDataReady = false;
	_eclFlags.screenRefresh = true;
	_eclFlags.eclReady = false;
	_eclFlags.suspended = false;

	if (!_eclVm)
		return;

	_eclVm->wallsetReady = false;
	_eclVm->geoReady = false;
	_eclVm->mapdataInload = false;
	_eclVm->characterInload = false;
	_eclVm->eclReady = false;
	_eclVm->screenRefresh = true;

	ECL::EclLayoutAccess layout = _eclConfig.getLayoutAccess();
	ECL::AddressSpace &mem = _eclVm->getMemory();
	::Goldbox::RuntimeMapSnapshot snapshot;
	if (!captureRuntimeMapSnapshot(snapshot))
		return;

	const uint8 mapId = snapshot.mapId;
	_legacySharedState.byteMapId = mapId;

	applyLocationContext(snapshot, state);

	// G_SaveMapId writeback (original writes BYTE_MAP_ID to world state
	// before ECL_ONINIT and at the top of the main loop).
	const uint16 saveMapIdAddr = layout.vmField(kVmFieldSavedEclId).vmAddr;
	if (VmLayout::isValid(layout.vmField(kVmFieldSavedEclId)))
		mem.write8(saveMapIdAddr, mapId);

	// Dispatch ON_INIT at runtime bootstrap point (ENGINE_Execute(ECL_ONINIT)).
	debug(3, "PoolradEngine::initializeMapRuntimeForState dispatching ECL ON_INIT mapId=%u",
		(unsigned)mapId);
	const bool wasStateLoaded = _eclVm->stateLoaded;
	const VmResult initResult = runEclEntryPoint(ECL::kEclRuntimeOnInitEntry);

	// After ON_INIT, re-apply saved position. ON_INIT resets position to
	// map defaults (via LOAD_AREA_GEO), but the original restores
	// STRUCT_POSITION from the save tail after ON_INIT completes.
	if (wasStateLoaded) {
		_eclVm->stateLoaded = false;
		const uint16 xAddr = layout.vmGlobalField(kVmGlobalFieldDungeonX).vmAddr;
		const uint16 yAddr = layout.vmGlobalField(kVmGlobalFieldDungeonY).vmAddr;
		const uint16 dirAddr = layout.vmGlobalField(kVmGlobalFieldDungeonDir).vmAddr;
		mem.write8(xAddr, snapshot.dungeonPos.x & 0xFF);
		mem.write8(yAddr, snapshot.dungeonPos.y & 0xFF);
		mem.write8(dirAddr, snapshot.dungeonDir & 0x03);
		debug(3, "PoolradEngine::initializeMapRuntimeForState POST-ONINIT restored pos x=%u y=%u dir=%u",
			(unsigned)snapshot.dungeonPos.x, (unsigned)snapshot.dungeonPos.y,
			(unsigned)snapshot.dungeonDir);
	}

	// Post-ONINIT viewport refresh (mirrors GB_EngineMain after ENGINE_Execute):
	//   if (BYTE_GAME_STATE != GS_WILDERNESS_MAP) {
	//       if (BOOL_SCREEN_REFRESH) { GAME_ScreenByState(); BOOL_SCREEN_REFRESH=false; }
	//       GFX_ViewPortUpdate();
	//   }
	if (initResult != VM_YIELD && state != GS_WILDERNESS_MAP) {
		if (_eclVm->screenRefresh) {
			Views::InGameView *igv = getInGameView();
			if (igv)
				igv->applyScreenByState(state);
			_eclVm->screenRefresh = false;
			_eclFlags.screenRefresh = false;
		}
		if (_eclHost)
			_eclHost->refreshViewport();

		// Sync VM position/direction → InGameView after ONINIT.
		Views::InGameView *syncIgv = getInGameView();
		if (syncIgv) {
			ECL::AddressSpace &syncMem = _eclVm->getMemory();
			ECL::EclLayoutAccess syncLayout = _eclConfig.getLayoutAccess();
			const uint16 x = syncMem.read8(
				syncLayout.vmGlobalField(kVmGlobalFieldDungeonX).vmAddr);
			const uint16 y = syncMem.read8(
				syncLayout.vmGlobalField(kVmGlobalFieldDungeonY).vmAddr);
			const uint8 dir = static_cast<uint8>(
				syncMem.read8(syncLayout.vmGlobalField(kVmGlobalFieldDungeonDir).vmAddr) & 0x03);
			syncIgv->setMapPosition(x, y, static_cast<uint8>(dir * 2));
		}
	}

	if (initResult == VM_YIELD) {
		_eclFlags.suspended = true;
		return;
	}

	_mapRuntimeReady = true;

	// Show the in-game menu now that ON_INIT and viewport refresh are done
	// (equivalent to reaching DIALOG_InGame in the original).
	if (g_events) {
		g_events->postEclStateMessage(EclVmMessage::ST_INGAME_MENU_VISIBLE,
			1, EclVmMessage::VT_UINT8);
	}
}

void PoolradEngine::refreshLegacySharedRuntimeState() {
	_legacySharedState.byteGameState = getGameState();
	_legacySharedState.ptrCharacter = getSelectedCharacter();
	_legacySharedState.boolSuspendFlag = _eclFlags.suspended;

	if (!_eclVm)
		return;

	ECL::EclLayoutAccess layout = _eclConfig.getLayoutAccess();
	ECL::AddressSpace &mem = _eclVm->getMemory();

	_legacySharedState.boolStateLoaded = _eclVm->stateLoaded;

	::Goldbox::RuntimeMapSnapshot snapshot;
	if (!captureRuntimeMapSnapshot(snapshot))
		return;

	_legacySharedState.byteMapId = snapshot.mapId;
	const uint16 menuStatusAddr = layout.runtimeField(ECL::kEclRuntimeMenuStatus);
	if (ECL::EclRuntimeLayout::isValidVmAddr(menuStatusAddr))
		_legacySharedState.byteMenuStatus = mem.read8(menuStatusAddr);
	_legacySharedState.bool3dRedraw = snapshot.skyboxRedraw;
	_legacySharedState.boolPictureReady = (snapshot.pictureHeadId != 0xFF);

	_eclFlags.eclReady = _eclVm->eclReady;
	_eclFlags.geoReady = _eclVm->geoReady;
	_eclFlags.wallsetReady = _eclVm->wallsetReady;
	_eclFlags.screenRefresh = _eclVm->screenRefresh;

	const bool newMapDataReady = _eclVm->geoReady && _eclVm->wallsetReady;
	if (newMapDataReady && _eclVm->screenRefresh && !_eclFlags.mapDataReady) {
		// Original: BOOL_SCREEN_REFRESH = false after ScreenByState fires.
		_eclVm->screenRefresh = false;
		_eclFlags.screenRefresh = false;
	}
	_eclFlags.mapDataReady = newMapDataReady;
}

VmResult PoolradEngine::runEclEntryPoint(ECL::EclRuntimeFieldId entryField,
		uint32 maxSteps) {
	if (!_eclVm)
		return VM_ERROR;

	// Map runtime field ID to entry point index (0-4).
	uint8 entryIndex = 0xFF;
	switch (entryField) {
	case ECL::kEclRuntimeOnMoveEntry:          entryIndex = 0; break;
	case ECL::kEclRuntimeOnSearchEntry:        entryIndex = 1; break;
	case ECL::kEclRuntimeOnRestEntry:          entryIndex = 2; break;
	case ECL::kEclRuntimeOnRestInterruptEntry: entryIndex = 3; break;
	case ECL::kEclRuntimeOnInitEntry:          entryIndex = 4; break;
	default: return VM_ERROR;
	}

	// Use immutable parsed entry points (not runtime memory which scripts can overwrite).
	const uint16 entryPc = _eclVm->getEntryPointPc(entryIndex);
	debug(3, "PoolradEngine::runEclEntryPoint field=%d index=%u entryPc=0x%04X",
		(int)entryField, (unsigned)entryIndex, entryPc);
	if (entryPc == 0) {
		debug(3, "PoolradEngine::runEclEntryPoint entryPc=0, skipping");
		return VM_OK;
	}

	const VmResult result = executeEclAtScriptAddress(entryPc, maxSteps);
	debug(3, "PoolradEngine::runEclEntryPoint result=%d eclReady=%d",
		(int)result, (int)_eclVm->eclReady);
	_eclFlags.eclReady = _eclVm->eclReady;
	return result;
}

VmResult PoolradEngine::runProgramService(uint8 programID) {
	if (!_eclVm)
		return VM_ERROR;

	const ProgramService service = resolveProgramService(programID);
	if (service == kServiceUnknown) {
		warning("PoolradEngine::runProgramService: unknown PROGRAM id %u",
			(unsigned)programID);
		return VM_ERROR;
	}

	switch (service) {
	case kServiceCamp: {
		// PROGRAM 9 = EnterCamp. Mirror the kCmdEncamp flow: ONREST, then the
		// camp sub-loop (GS_CAMPING), then the optional camp interruption
		// (ONRESTINTR), then restore the saved instruction position and EXIT.
		//
		// A NEW ECL during the camp flow replaces the script; the obsolete
		// saved PC is NOT resumed in that case (decideServiceWait suppresses
		// the resume on eclReplaced). Quit unwinds cleanly from every wait.
		//
		// OPEN (trace-gated): the PRECISE saved-PC/EXIT tail and the exact
		// nested-ONRESTINTR ordering vs. the original Inst_PROGRAM/EnterCamp
		// are not byte-confirmed from the implementation package; the
		// confirmable structure (ONREST -> camp -> optional ONRESTINTR ->
		// saved-PC/EXIT with quit/NEW-ECL guards) is implemented here.
		saveCallerLocation();

		_eclVm->eclReady = false;
		const VmResult onRest = runEclEntryPoint(ECL::kEclRuntimeOnRestEntry);
		if (onRest == VM_YIELD) {
			_eclFlags.suspended = true;
			return VM_YIELD;
		}

		ServiceWaitSignals sig;
		sig.quitting = shouldQuit();
		// A NEW ECL inside ONREST replaces the script: eclReady set means the
		// script requested a context replacement, so the saved PC is obsolete.
		sig.eclReplaced = _eclVm->eclReady;
		ServiceWaitDecision dec = decideServiceWait(sig);
		if (dec.exitCleanly)
			return VM_OK;
		if (!dec.resumeSavedPc) {
			// NEW ECL replaced the script during ONREST: do not resume the
			// obsolete PC; the replacement script drives from here.
			return VM_OK;
		}

		// ONREST allowed the rest (EXIT): drive the shared camp/rest operation
		// and decide, from its completion reason, whether to run the camp
		// interruption entry (ONRESTINTR).
		const bool interrupted = runRest();

		if (interrupted) {
			_eclVm->eclReady = false;
			const VmResult onIntr =
				runEclEntryPoint(ECL::kEclRuntimeOnRestInterruptEntry);
			if (onIntr == VM_YIELD) {
				_eclFlags.suspended = true;
				return VM_YIELD;
			}
			// A NEW ECL inside ONRESTINTR likewise replaces the script.
			ServiceWaitSignals intrSig;
			intrSig.quitting = shouldQuit();
			intrSig.eclReplaced = _eclVm->eclReady;
			ServiceWaitDecision intrDec = decideServiceWait(intrSig);
			if (intrDec.exitCleanly || !intrDec.resumeSavedPc)
				return VM_OK;
		}

		// Normal completion: restore the caller location/interface and EXIT so
		// the PROGRAM opcode resumes at the saved instruction position.
		restoreCallerLocation();
		return VM_OK;
	}

	case kServiceWinGame: {
		// PROGRAM 8 = Ending.WinGame: the ending plays out, then the script
		// goes on with the interface as it was.
		Views::WinGameView *ending =
			dynamic_cast<Views::WinGameView *>(findView("WinGame"));
		if (!_eclHost || !ending)
			return VM_OK;
		const VmResult r = _eclHost->beginWinGameAsync();
		if (r != VM_YIELD)
			return r;

		saveCallerLocation();
		ending->start();
		replaceView(ending);
		_eclFlags.suspended = true;
		return VM_YIELD;
	}

	case kServiceTraining: {
		// PROGRAM 0 = the party menu (training halls). The script waits until
		// BEGIN, then goes on where it was; the selection is kept.
		if (!_eclHost)
			return VM_OK;
		Views::MainmenuView *menu =
			dynamic_cast<Views::MainmenuView *>(findView("Mainmenu"));
		if (!menu)
			return VM_OK;
		const VmResult r = _eclHost->beginPartyMenuAsync();
		if (r != VM_YIELD)
			return r;

		saveCallerLocation();
		menu->setScriptService(true);
		replaceView(menu);
		_eclFlags.suspended = true;
		return VM_YIELD;
	}

	default:
		return VM_ERROR;
	}
}

void PoolradEngine::syncViewDirection(uint8 cardinal) {
	if (!_eclVm)
		return;
	ECL::EclLayoutAccess layout = _eclConfig.getLayoutAccess();
	ECL::AddressSpace &mem = _eclVm->getMemory();
	const uint16 dirAddr = layout.vmGlobalField(kVmGlobalFieldDungeonDir).vmAddr;
	mem.write8(dirAddr, cardinal & 0x03);
	if (g_events) {
		g_events->postEclVmMessage(dirAddr, static_cast<uint8>(cardinal & 0x03));
		g_events->postEclStateMessage(EclVmMessage::ST_POSITION_DIRTY, 1,
			EclVmMessage::VT_UINT8);
	}
	if (_eclHost)
		_eclHost->refreshViewport();
}

void PoolradEngine::restoreSelectionIfPresent(
		::Goldbox::Data::PlayerCharacter *savedSelection) {
	// GB13-022 (Req 28.4): re-select the saved character only if it is still a
	// live party member. Party membership is the stable identity here: a
	// character removed mid-command (GB13-006 removeLoadedCharacter) is no
	// longer found, so no stale pointer is restored.
	if (!savedSelection)
		return;
	for (Common::List<Goldbox::Data::PlayerCharacter *>::const_iterator it =
			_party.begin(); it != _party.end(); ++it) {
		if (*it == savedSelection) {
			setSelectedCharacter(savedSelection);
			return;
		}
	}
	// Saved selection is gone: leave the current selection as-is (no stale
	// restore). The dispatcher does not reset to the party front.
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
	const Goldbox::TimeFieldAddresses &_clockAddrs;
	Common::List<Goldbox::Data::PlayerCharacter *> &_party;
	Goldbox::Data::Effects::EffectHandlerBase *_handler;
	Goldbox::GameState _gameState;
	LocationContext &_location;
	const WildernessAtlas &_atlas;
	bool _transitionsDue;
};

} // namespace

void PoolradEngine::dispatchPlayerCommand() {
	if (!_eclVm || _eclFlags.suspended)
		return;

	// Don't accept player commands until ONINIT has fully completed.
	if (!_mapRuntimeReady)
		return;

	Views::InGameView *inGameView = getInGameView();
	if (!inGameView || !inGameView->hasPendingCommand())
		return;

	const Views::InGameView::InGameCommand cmd =
		inGameView->consumePendingCommand();
	if (cmd == Views::InGameView::kCmdNone)
		return;

	ECL::EclLayoutAccess layout = _eclConfig.getLayoutAccess();
	ECL::AddressSpace &mem = _eclVm->getMemory();

	// GB13-022 (Req 28.4): PRESERVE the selected character across the command
	// instead of resetting to the party front. The original reset
	// PTR_SELECTED_CHAR to PTR_PARTY_ARRAY (party.front()) on every command;
	// that reset is removed. We save the real selection at the loop boundary
	// here and restore it at each non-yield return boundary below. On a yield
	// the selection is left untouched so it survives the suspend/resume (and a
	// NEW ECL transition); a character removed mid-yield is handled because the
	// restore below only re-selects a member still present in the party.
	::Goldbox::Data::PlayerCharacter *const savedSelection =
		getSelectedCharacter();

	// G_SaveMapId writeback: kVmFieldSavedEclId is maintained by the
	// NEWECL handler and initializeMapRuntimeForState. Don't overwrite
	// it here — byteMapId tracks GEO block ID which can differ from ECL ID.

	// Wilderness step (MovePartyWilderness): the step script, then the move
	// unless the script blocked it (blocked terrain or the closed river cost
	// no time; a permitted step, even a clamped one, costs 12 hours), then
	// the square's script.
	if (cmd == Views::InGameView::kCmdWildernessMove) {
		if (!_location.isWilderness()) {
			// Defensive: a wilderness command outside a wilderness context is
			// ignored (no dungeon fallthrough), selection preserved.
			restoreSelectionIfPresent(savedSelection);
			return;
		}

		// The step script runs first; it may stop the step (movement block
		// 0xFF) or leave the area. A yielded script finishes the step from
		// tick() once it completes.
		_wildernessMove.pending = true;
		_wildernessMove.dir = inGameView->getTravelDir();
		_wildernessMove.selection = savedSelection;
		if (runEclEntryPoint(ECL::kEclRuntimeOnMoveEntry) == VM_YIELD) {
			_eclFlags.suspended = true;
			return;
		}
		continueWildernessMove();
		return;
	}

	if (cmd == Views::InGameView::kCmdEncamp) {
		_eclVm->eclReady = false;
		const VmResult r = runEclEntryPoint(ECL::kEclRuntimeOnRestEntry);
		if (r == VM_YIELD) {
			// The camp menu still follows once ONREST completes.
			_campEntryPending = true;
			_eclFlags.suspended = true;
			return;
		}
		restoreSelectionIfPresent(savedSelection);
		enterCampAfterOnRest();
		return;
	}

	if (cmd == Views::InGameView::kCmdLeaveCamp) {
		restoreSelectionIfPresent(savedSelection);
		leaveCamp(inGameView->wasCampInterrupted());
		return;
	}

	if (cmd == Views::InGameView::kCmdSearch) {
		// 'S' toggle: XOR bit 0 of D_SearchFlags in VM memory.
		// No script runs - this is the persistent search-while-walking mode.
		const uint16 searchAddr =
			layout.vmGlobalField(kVmGlobalFieldSearchFlags).vmAddr;
		const uint8 flags = mem.read8(searchAddr);
		const uint8 newFlags = static_cast<uint8>(flags ^ 1);
		mem.write8(searchAddr, newFlags);
		if (g_events)
			g_events->postEclVmMessage(searchAddr, newFlags);
		restoreSelectionIfPresent(savedSelection);
		return;
	}

	if (cmd == Views::InGameView::kCmdLook) {
		// 'L' (Look): one-shot search.
		// D_SearchFlags |= 2, advance time, run ECL_ONSEARCH once, restore flags.
		const uint16 searchAddr =
			layout.vmGlobalField(kVmGlobalFieldSearchFlags).vmAddr;
		const uint8 savedSearchFlag = static_cast<uint8>(mem.read8(searchAddr) & 1);
		const uint8 lookFlags = static_cast<uint8>(savedSearchFlag | 2);
		mem.write8(searchAddr, lookFlags);
		if (g_events)
			g_events->postEclVmMessage(searchAddr, lookFlags);

		// GB13-022 (Req 28.3, DEFECT B): Look advances ONE TURN, charged once.
		// The original charged two minutes here (field=1, amount=2); that is
		// wrong - Look is a one-shot search, so it uses the same one-turn form
		// (field=2, amount=1) as the search-move path in this same dispatcher.
		if (_eclVm) {
			timeAddUnits(_eclVm->getMemory(), kPoolradClockAddrs,
				_party, effectsRuntime(), getGameState(), 2, 1,
				getEffectHostBridge());
		}

		// Now enter the search-loop path: set flags=1, run ONSEARCH, restore.
		mem.write8(searchAddr, 1);
		if (g_events)
			g_events->postEclVmMessage(searchAddr, static_cast<uint8>(1));
		// Refresh MapSquareInfo so ONSEARCH script can check bit 7.
		if (_eclHost)
			_eclHost->readGeoAtPosition();
		const VmResult onSearch = runEclEntryPoint(ECL::kEclRuntimeOnSearchEntry);
		mem.write8(searchAddr, savedSearchFlag);
		if (g_events)
			g_events->postEclVmMessage(searchAddr, savedSearchFlag);
		if (onSearch == VM_YIELD) {
			// Yield: leave the selection untouched so it survives the resume
			// (GB13-022 Req 28.4). Flags were already restored above.
			_eclFlags.suspended = true;
			return;
		}

		if (!runNewEclDone())
			return;
		restoreSelectionIfPresent(savedSelection);
		return;
	}

	if (cmd != Views::InGameView::kCmdMove)
		return;

	// GB13-022 (Req 28.1/28.2, DEFECT C): reordered exploration phases. The
	// original committed the destination coordinates AND charged time BEFORE
	// running ONMOVE. The corrected order is PREPARE_INTENT -> EXEC_ONMOVE ->
	// RESOLVE: prepare a prospective destination + leave flag WITHOUT writing
	// x/y or charging time, run ONMOVE first, and only then commit position and
	// advance the clock once. The resumable phase semantics are encoded and
	// unit tested in poolrad/exploration_operation.*; this dispatcher is the
	// thin host driver that wires those phases onto the engine calls while
	// preserving the existing yield/resume contract.
	const uint16 moveDirAddr =
		layout.vmGlobalField(kVmGlobalFieldDungeonDir).vmAddr;
	const uint16 moveXAddr = layout.vmGlobalField(kVmGlobalFieldDungeonX).vmAddr;
	const uint16 moveYAddr = layout.vmGlobalField(kVmGlobalFieldDungeonY).vmAddr;
	const uint8 moveCardinal =
		static_cast<uint8>((inGameView->getMapDir() / 2) & 0x03);
	// zone0^.previousX/Y: the EclVm loop steps again if the move changed it.
	const uint8 previousX = mem.read8(moveXAddr);
	const uint8 previousY = mem.read8(moveYAddr);

	// Prospective destination, computed in PREPARE_INTENT (NOT yet committed).
	int pendingDestX = 0;
	int pendingDestY = 0;
	bool pendingValid = false; // false => blocked (wall or closed door): no move

	// ----- PREPARE_INTENT -------------------------------------------------
	{
		// Sync facing direction to VM memory (position stays authoritative in
		// VM memory; only direction is changed by InGameView).
		mem.write8(moveDirAddr, moveCardinal);

		// Save the pre-move position to SavedMapX/SavedMapY. Scripts use
		// SAVE(0x49F0, 0xC04B) to restore the pre-move position.
		mem.write8(layout.vmField(kVmFieldSavedMapX).vmAddr,
			mem.read8(moveXAddr));
		mem.write8(layout.vmField(kVmFieldSavedMapY).vmAddr,
			mem.read8(moveYAddr));

		// Edge/leave flag (TriedToLeaveMap): cleared at the start of the step,
		// set below if the prospective destination clamps at a border. This is
		// part of preparation in the original - NOT a side-effect-free prepare.
		const uint16 leaveAddr =
			layout.vmGlobalField(kVmGlobalFieldTriedToLeaveMap).vmAddr;
		mem.write8(leaveAddr, 0);

		const Direction wireDir = static_cast<Direction>(moveCardinal * 2);

		// Barrier predicate (original MAP_StepForward wall check).
		RuntimeGeoBlock &rtGeo = getRuntimeGeo();
		bool blocked = false;
		bool solidWall = false;
		if (rtGeo.isLoaded()) {
			const int cx = static_cast<int>(mem.read8(moveXAddr));
			const int cy = static_cast<int>(mem.read8(moveYAddr));
			const uint8 wallFlag = rtGeo.getWallFlag(
				MapPos(static_cast<int8>(cx), static_cast<int8>(cy)), wireDir);
			if (wallFlag == 0 || wallFlag >= 2) {
				// wallFlag 0 = solid wall, 2/3 = locked door.
				// Locked door: DoorDialog/bash/pick/Knock handled by
				// tryOpenDoor(), holding pending movement until it finishes.
				if (wallFlag >= 2 && _eclHost)
					_eclHost->tryOpenDoor();
				blocked = true;
				solidWall = (wallFlag == 0);
			}
		}

		if (blocked) {
			// No move, no time commit. Notify direction and restore selection.
			// ResolveMovement bumps on a wall; the door dialog plays its own.
			if (solidWall)
				playSfx(kSfxImpact);
			if (g_events)
				g_events->postEclVmMessage(moveDirAddr, moveCardinal);
			restoreSelectionIfPresent(savedSelection);
			return;
		}

		// Compute the prospective (clamped) destination WITHOUT committing it.
		int x = static_cast<int>(mem.read8(moveXAddr));
		int y = static_cast<int>(mem.read8(moveYAddr));
		x += kDirDeltaX[inGameView->getMapDir()];
		y += kDirDeltaY[inGameView->getMapDir()];

		bool clamped = false;
		if (x > 15) { x = 15; clamped = true; }
		if (x < 0)  { x = 0;  clamped = true; }
		if (y > 15) { y = 15; clamped = true; }
		if (y < 0)  { y = 0;  clamped = true; }
		if (clamped)
			mem.write8(leaveAddr, 1); // edge/leave flag (part of preparation)

		pendingDestX = x;
		pendingDestY = y;
		pendingValid = true;
	}

	// Read geo event data at the current position (MAP_getGEOData equivalent)
	// so ONMOVE can decide which event to trigger. No coordinate/time commit.
	if (_eclHost)
		_eclHost->readGeoAtPosition();

	// ----- EXEC_ONMOVE (runs BEFORE any commit) ---------------------------
	const VmResult onMove = runEclEntryPoint(ECL::kEclRuntimeOnMoveEntry);
	if (onMove == VM_YIELD) {
		// Suspend at the ONMOVE boundary: NO coordinate/time commit happened.
		// Selection is left untouched so it survives the resume.
		_eclFlags.suspended = true;
		return;
	}

	// ----- RESOLVE --------------------------------------------------------
	// If ONMOVE fired NEW ECL (eclReady), the NEW-ECL transition path below
	// replaces the normal move: do NOT commit the prospective coordinates or
	// charge time. Otherwise commit the destination and advance the clock once.
	if (!_eclVm->eclReady && pendingValid) {
		// Commit coordinates now (write DungeonX/DungeonY).
		mem.write8(moveXAddr, static_cast<uint8>(pendingDestX));
		mem.write8(moveYAddr, static_cast<uint8>(pendingDestY));
		// MovePartyForward3D
		playSfx(kSfxStep);
		if (g_events) {
			g_events->postEclVmMessage(moveDirAddr, moveCardinal);
			g_events->postEclVmMessage(moveXAddr,
				static_cast<uint8>(pendingDestX));
			g_events->postEclVmMessage(moveYAddr,
				static_cast<uint8>(pendingDestY));
			g_events->postEclStateMessage(EclVmMessage::ST_POSITION_DIRTY, 1,
				EclVmMessage::VT_UINT8);
		}

		// Advance the clock exactly ONCE based on search mode. One minute for
		// an ordinary dungeon move (field=1, amount=1), one turn for a search
		// move (field=2, amount=1). Charged only on this path (never twice).
		const uint16 searchAddr =
			layout.vmGlobalField(kVmGlobalFieldSearchFlags).vmAddr;
		const uint8 searchFlags = mem.read8(searchAddr);
		if ((searchFlags & 1) == 0)
			timeAddUnits(mem, kPoolradClockAddrs, _party,
				effectsRuntime(), getGameState(), 1, 1,
				getEffectHostBridge());
		else
			timeAddUnits(mem, kPoolradClockAddrs, _party,
				effectsRuntime(), getGameState(), 2, 1,
				getEffectHostBridge());
	}

	// Sync VM position back to InGameView after ONMOVE/commit.
	{
		const uint16 x = mem.read8(moveXAddr);
		const uint16 y = mem.read8(moveYAddr);
		const uint8 d = static_cast<uint8>(mem.read8(moveDirAddr) & 0x03);
		inGameView->setMapPosition(x, y, static_cast<uint8>(d * 2));
	}

	if (!_eclVm->eclReady) {
		// Legacy post-ONMOVE branch: try door, check bump.
		// DIALOG_OpenDoor: attempt to open door in facing direction.
		if (_eclHost)
			_eclHost->tryOpenDoor();

		// The EclVm loop's own step when the move changed the position, on
		// top of the one MovePartyForward3D played.
		if (mem.read8(moveXAddr) != previousX ||
				mem.read8(moveYAddr) != previousY)
			playSfx(kSfxStep);

		_legacySharedState.bool3dRedraw = false;
		_legacySharedState.boolPictureReady = true;

		// Always run ONSEARCH unconditionally after movement.
		// The script itself handles PRINTCLEAR, PICTURE(255), and checks
		// D_SearchFlags internally to decide what to do.
		if (_eclHost)
			_eclHost->readGeoAtPosition();

		const VmResult onSearch = runEclEntryPoint(ECL::kEclRuntimeOnSearchEntry);

		if (onSearch == VM_YIELD)
			_eclFlags.suspended = true;
		else if (!runNewEclDone())
			return;
		// GB13-022 (Req 28.4): restore the saved selection (stable-id checked)
		// only after the yielded scripts/transitions completed on this path.
		restoreSelectionIfPresent(savedSelection);
		return;
	}

	// eclReady == true: NEWECL fired during ON_MOVE.
	if (!runNewEclDone())
		return;

	// GB13-022 (Req 28.4): NEW-ECL transition drained - restore the saved
	// selection (stable-id checked) at the loop boundary before awaiting input.
	restoreSelectionIfPresent(savedSelection);
}

void PoolradEngine::continueWildernessMove() {
	if (!_wildernessMove.pending || !_eclVm)
		return;
	_wildernessMove.pending = false;
	::Goldbox::Data::PlayerCharacter *const savedSelection =
		_wildernessMove.selection;
	_wildernessMove.selection = nullptr;

	if (_eclVm->eclReady) {
		if (runNewEclDone())
			restoreSelectionIfPresent(savedSelection);
		return;
	}

	Views::InGameView *inGameView = getInGameView();
	if (!inGameView || !_location.isWilderness()) {
		restoreSelectionIfPresent(savedSelection);
		return;
	}

	ECL::EclLayoutAccess layout = _eclConfig.getLayoutAccess();
	ECL::AddressSpace &mem = _eclVm->getMemory();
	HostWildernessEnvironment wildEnv(mem, layout, kPoolradClockAddrs,
		_party, effectsRuntime(), getGameState(), _location,
		_wildernessAtlas);
	const uint16 blockAddr =
		layout.vmGlobalField(kVmGlobalFieldMovementBlock).vmAddr;
	if (mem.read8(blockAddr) < 0xFF) {
		WildernessTravel travel;
		travel.step(wildEnv, _wildernessMove.dir);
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

void PoolradEngine::enterCampAfterOnRest() {
	// A NEW ECL from ONREST replaces the map; the camp is not opened.
	if (_eclVm && _eclVm->eclReady) {
		runNewEclDone();
		return;
	}

	// ONREST may have left the map (combat, shop, party defeated).
	const GameState state = getGameState();
	if (state != GS_DUNGEON_MAP && state != GS_WILDERNESS_MAP)
		return;

	// InGameView::applyScreenByState activates CampMenuDialog.
	setGameState(GS_CAMPING);
}

void PoolradEngine::leaveCamp(bool interrupted) {
	if (getGameState() == GS_CAMPING)
		setGameState(mapStateForLocation(_location));

	// Show the menu before ONRESTINTR so the host's prompt handling
	// hides and restores it like for any other script.
	Views::InGameView *inGameView = getInGameView();
	if (inGameView)
		inGameView->setInGameMenuVisible(true);

	if (!interrupted || !_eclVm)
		return;

	_eclVm->eclReady = false;
	const VmResult r =
		runEclEntryPoint(ECL::kEclRuntimeOnRestInterruptEntry);
	if (r == VM_YIELD) {
		_eclFlags.suspended = true;
		return;
	}
	if (_eclVm->eclReady)
		runNewEclDone();
}

bool PoolradEngine::runNewEclDone() {
	if (!_eclVm)
		return true;

	ECL::EclLayoutAccess layout = _eclConfig.getLayoutAccess();
	ECL::AddressSpace &mem = _eclVm->getMemory();

	// NewEclDone (eclvm.pas): on-load entry, map redraw, on-move entry, then
	// the search entry unless on-move ran NEWECL; repeat while NEWECL fires.
	// _newEclPhase records the step a yielded script belongs to, so tick()
	// can finish the sequence once the script resumes.
	for (;;) {
		switch (_newEclPhase) {
		case kNewEclIdle:
			if (!_eclVm->eclReady)
				return true;
			_eclVm->eclReady = false;
			if (_eclHost)
				_eclHost->readGeoAtPosition();
			mem.write8(layout.vmGlobalField(kVmGlobalFieldTriedToLeaveMap).vmAddr, 0);
			// EclInit selects the 3D view before the on-load entry runs.
			mem.write8(layout.vmField(kVmFieldIndoorModeFlag).vmAddr, 1);
			_newEclPhase = kNewEclOnInit;
			if (runEclEntryPoint(ECL::kEclRuntimeOnInitEntry) == VM_YIELD) {
				_eclFlags.suspended = true;
				return false;
			}
			// fall through
		case kNewEclOnInit: {
			::Goldbox::RuntimeMapSnapshot snapshot;
			if (captureRuntimeMapSnapshot(snapshot)) {
				const LocationKind kind = LocationContext::classify(
					snapshot.mapId, snapshot.indoorMode ? 1 : 0);
				if (kind != _location.kind)
					applyLocationContext(snapshot, GS_DUNGEON_MAP);
				_location.activeEclId = snapshot.mapId;
				// DisplayMapView re-reads the event byte from the GEO the
				// on-load entry just loaded.
				if (snapshot.indoorMode && _eclHost)
					_eclHost->readGeoAtPosition();
			}
			if (_eclHost)
				_eclHost->refreshViewport();

			// A NEWECL inside the on-load entry does not restart the sequence.
			_eclVm->eclReady = false;
			_newEclPhase = kNewEclOnMove;
			if (runEclEntryPoint(ECL::kEclRuntimeOnMoveEntry) == VM_YIELD) {
				_eclFlags.suspended = true;
				return false;
			}
		}
			// fall through
		case kNewEclOnMove:
			_newEclPhase = kNewEclOnSearch;
			if (!_eclVm->eclReady
					&& runEclEntryPoint(ECL::kEclRuntimeOnSearchEntry) == VM_YIELD) {
				_eclFlags.suspended = true;
				return false;
			}
			// fall through
		case kNewEclOnSearch:
		default:
			_newEclPhase = kNewEclIdle;
			break;
		}
	}
}

RuntimeExchange *PoolradEngine::getRuntimeExchange() {
	return _runtimeExchange.get();
}

const RuntimeExchange *PoolradEngine::getRuntimeExchange() const {
	return _runtimeExchange.get();
}

namespace {

// Host implementation of the rest side effects. Forwards the clock advance to
// timeAddUnits (field = minutes, amount = 5), heals via the ordinary HP
// restoration (clamped to max), and rolls d100 through the engine RNG. Kept
// out of the pure RestOperation so the timer/heal/prep logic stays testable.
class HostRestEnvironment : public RestOperation::Environment {
public:
	HostRestEnvironment(ECL::AddressSpace &mem,
			const Goldbox::TimeFieldAddresses &clockAddrs,
			Common::List<Goldbox::Data::PlayerCharacter *> &party,
			Goldbox::Data::Effects::EffectHandlerBase *handler,
			Goldbox::GameState gameState)
		: _mem(mem), _clockAddrs(clockAddrs), _party(party),
		  _handler(handler), _gameState(gameState) {}

	void advanceFiveMinutes() override {
		// Original GameTime.AdvanceTime(5, MINUTES): field = 1 (minutes),
		// amount = 5. Same call shape poolrad.cpp already uses for search.
		Goldbox::timeAddUnits(_mem, _clockAddrs, _party, _handler,
			_gameState, 1, 5, getEffectHostBridge());
	}

	bool restoreOneHitPoint(Data::PoolradCharacter *member) override {
		// Ordinary restoration: +1 HP, never above max, never a full heal.
		// Mirrors FxEngine.RestoreHitPoints(cur, 1, False).
		if (!member)
			return false;
		if (member->hitPoints.current >= member->hitPoints.max)
			return false;
		++member->hitPoints.current;
		return true;
	}

	int rollInterruptionPercent() override {
		return VmInterface::rollDice(1, 100);
	}

private:
	ECL::AddressSpace &_mem;
	const Goldbox::TimeFieldAddresses &_clockAddrs;
	Common::List<Goldbox::Data::PlayerCharacter *> &_party;
	Goldbox::Data::Effects::EffectHandlerBase *_handler;
	Goldbox::GameState _gameState;
};

} // namespace

bool PoolradEngine::runRest() {
	if (!beginRest(campRestMinutes()))
		return false;
	while (stepRest(64)) {
	}
	return restInterrupted();
}

uint16 PoolradEngine::campRestMinutes() {
	uint16 maxMinutes = 0;
	for (Common::List<Goldbox::Data::PlayerCharacter *>::iterator it =
			_party.begin(); it != _party.end(); ++it) {
		Data::PoolradCharacter *member =
			dynamic_cast<Data::PoolradCharacter *>(*it);
		if (!member)
			continue;
		const uint16 minutes = SpellPreparation(member).campPrepTime();
		if (minutes > maxMinutes)
			maxMinutes = minutes;
	}
	return maxMinutes;
}

bool PoolradEngine::beginRest(uint32 minutes) {
	if (!_eclVm)
		return false;

	ECL::AddressSpace &mem = _eclVm->getMemory();
	ECL::EclLayoutAccess layout = _eclConfig.getLayoutAccess();

	// Gather the party as PoolradCharacters in list order.
	Common::Array<Data::PoolradCharacter *> party;
	for (Common::List<Goldbox::Data::PlayerCharacter *>::iterator it =
			_party.begin(); it != _party.end(); ++it) {
		party.push_back(static_cast<Data::PoolradCharacter *>(*it));
	}

	// Area safe-rest fields (zone1[REST_SAFE_TIME], zone1[REST_INTERRUPT_PCT]).
	const uint8 safeTime = mem.read8(
		layout.vmGlobalField(kVmGlobalFieldRestSafeTime).vmAddr);
	const uint8 interruptPct = mem.read8(
		layout.vmGlobalField(kVmGlobalFieldRestInterruptChance).vmAddr);

	_restOp.start(party, minutes, safeTime, interruptPct);
	return true;
}

bool PoolradEngine::stepRest(int maxTicks) {
	if (!_eclVm || !_restOp.isResting())
		return false;

	HostRestEnvironment env(_eclVm->getMemory(), kPoolradClockAddrs, _party,
		effectsRuntime(), getGameState());
	for (int i = 0; i < maxTicks && _restOp.isResting(); ++i)
		_restOp.advanceTick(env);
	return _restOp.isResting();
}

} // namespace Poolrad
} // namespace Goldbox
