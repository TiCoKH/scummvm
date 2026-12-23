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

#include "goldbox/classic/classic_engine.h"
#include "goldbox/core/coords.h"
#include "goldbox/core/direction.h"
#include "goldbox/data/adnd_character.h"
#include "goldbox/data/daxblock.h"
#include "goldbox/data/format/dax_format.h"
#include "goldbox/ecl/game_config.h"
#include "goldbox/game_profile.h"
#include "goldbox/gfx/surface.h"
#include "goldbox/gfx/viewport_background.h"
#include "goldbox/classic/classic_runtime_exchange.h"
#include "goldbox/classic/program_services.h"
#include "goldbox/classic/spell_preparation.h"
#include "goldbox/classic/views/dialogs/character_profile.h"
#include "goldbox/classic/views/dialogs/store_dialog.h"
#include "goldbox/classic/views/dialogs/temple_dialog.h"
#include "goldbox/classic/views/dialogs/treasure_dialog.h"
#include "goldbox/classic/views/shared_views.h"
#include "goldbox/runtime/runtime_time.h"
#include "goldbox/spells/spell_casting.h"
#include "goldbox/spells/spell_rules.h"

namespace Goldbox {
namespace Classic {

ClassicEngine *g_engine = nullptr;

ClassicEngine::ClassicEngine(OSystem *syst, const GoldboxGameDescription *gameDesc)
	: Goldbox::Engine(syst, gameDesc) {
	g_engine = this;
}

ClassicEngine::~ClassicEngine() {
	g_engine = nullptr;
	delete _sharedViews;
	delete _iconManager;
	_iconManager = nullptr;
}

void ClassicEngine::drawViewBackdrop(Surface &s, uint8 dir) {
	(void)dir;
	const Common::Rect view = Gfx::ViewportBackground::viewportRect();
	s.blitFrom(getViewportBackground().surface(), view,
		Common::Point(view.left, view.top));
}

Views::Dialogs::CharacterProfile *ClassicEngine::createCharacterProfile(
		const Common::String &name) const {
	return new Views::Dialogs::CharacterProfile(name);
}

Views::Dialogs::ShopBaseDialog *ClassicEngine::createServiceDialog(
		uint8 shopType) const {
	switch (shopType) {
	case Views::Dialogs::SHOP_STORE:
		return new Views::Dialogs::StoreDialog("Store");
	case Views::Dialogs::SHOP_TEMPLE:
		return new Views::Dialogs::TempleDialog("Temple");
	case Views::Dialogs::SHOP_TREASURE:
		return new Views::Dialogs::TreasureDialog("Treasure");
	default:
		return nullptr;
	}
}

bool ClassicEngine::areaMapAvailable() const {
	::Goldbox::RuntimeMapSnapshot snapshot;
	return !captureRuntimeMapSnapshot(snapshot) || !snapshot.hideCoords;
}

Data::Items::CharacterItem ClassicEngine::rollTreasureItem(
		Data::Items::IItemRollSource &source) const {
	return Data::Items::generateRandomItem(source, Goldbox::Engine::gItemProps);
}

bool ClassicEngine::initializeRuntimeSystems() {
	// Wire subsystem pointers on base Engine
	_effectHandler = profile().createEffectHandler();

	_spellCasting = new Spells::SpellCastingService();
	profile().spellRules().setupSpells(_spellCasting->registry());

	// Setup game views
	createViews();
	_sharedViews = new Views::SharedViews();
	addView("Title");

	// Phase 1: initialise ECL VM runtime
	// 1. Construct VM (memory is owned by VM; no syscall handler yet).
	_eclVm.reset(new ECL::EclVM(&profile().gameConfig()));
	ECL::setPlainInlineStrings(getDaxManager().getFormat().plainInlineStrings());
	// 2. Construct game host (needs a pointer into VM memory).
	_eclHost.reset(new ClassicEngineHost(this, &_eclVm->getMemory()));
	// 3. Wire host as the VM's syscall dispatch target.
	_eclVm->setSyscallHandler(_eclHost.get());
	// 4. Runtime exchange bridge.
	_runtimeExchange.reset(new ClassicRuntimeExchange(this));

	// Phase 2: write GAME_Init defaults so VM memory is valid for
	// save/load even from the main menu (matches original behavior).
	initGameDefaults();

	return true;
}

void ClassicEngine::resetToStartMenu() {
	ECL::AddressSpace &mem = _eclVm->getMemory();
	const ECL::EclLayoutAccess layout = profile().gameConfig().getLayoutAccess();

	mem.write8(layout.runtimeField(ECL::kEclRuntimeGameState),
		static_cast<uint8>(GS_START_MENU));
	if (g_events) {
		g_events->postEclStateMessage(EclVmMessage::ST_GAME_STATE,
			static_cast<uint16>(GS_START_MENU), EclVmMessage::VT_UINT8);
	}
	mem.write16LE(layout.runtimeField(ECL::kEclRuntimePc),
		profile().gameConfig().getScriptVmStart());

	_resumeSavedGame = false;
	_legacySharedState.byteGameState = GS_START_MENU;
	_legacySharedState.boolStateLoaded = false;
	_legacySharedState.byteMapId = 0;
	_legacySharedState.byteMenuStatus = 0;
	_legacySharedState.ptrCharacter = nullptr;
	_legacySharedState.boolSuspendFlag = false;
	_legacySharedState.bool3dRedraw = false;
	_legacySharedState.boolPictureReady = false;
}

void ClassicEngine::onGameStateEnter(GameState prev, GameState next) {
	Views::View *view = nullptr;
	debug(2, "ClassicEngine::onGameStateEnter prev=%d next=%d", (int)prev,
		(int)next);

	if (isMapRuntimeState(next) && (!isMapRuntimeState(prev) || prev != next)) {
		// Camp keeps the map context: entering or leaving it only redraws
		// the map view (EclVm.EnterCamp), it never re-runs ONINIT.
		const bool campFromMap = (next == GS_CAMPING && isMapRuntimeState(prev));
		const bool campToMap = (prev == GS_CAMPING
			&& (next == GS_DUNGEON_MAP || next == GS_WILDERNESS_MAP));
		if (!campFromMap && !campToMap) {
			_mapRuntimeNeedsInit = true;
			debug(2, "ClassicEngine::onGameStateEnter map runtime init requested for state=%d",
				(int)next);
		}
	}

	if (prev == GS_START_MENU && isMapRuntimeState(next) && _eclVm
			&& !_eclVm->stateLoaded)
		loadStartScript();

	switch (next) {
	case GS_START_MENU:
		debug(2, "ClassicEngine::onGameStateEnter -> replaceView(%s, true)",
			startMenuView());
		replaceView(startMenuView(), true);
		view = dynamic_cast<Views::View *>(findView(startMenuView()));
		if (view) {
			view->onEnter(next);
		}
		break;
	case GS_SHOP:
		debug(2, "ClassicEngine::onGameStateEnter -> replaceView(InGame) [SHOP]");
		// InGameView kModeShop: drawMainScreenWindows(true) + NPC portrait at (3,3).
		replaceView("InGame");
		view = dynamic_cast<Views::View *>(findView("InGame"));
		if (view)
			view->onEnter(next);
		break;
	case GS_CAMPING:
		debug(2, "ClassicEngine::onGameStateEnter -> replaceView(InGame) [CAMPING]");
		// Host-layer resource preparation for camp mode: preload campfire
		// picture so the viewport draw path can consume PictureDisplayCache.
		getPictureDisplayCache().load(0xFF, campPictureId());
		// InGameView kModeCamping: drawMainScreenWindows(true) + camp state area.
		replaceView("InGame");
		view = dynamic_cast<Views::View *>(findView("InGame"));
		if (view)
			view->onEnter(next);
		break;
	case GS_DUNGEON_MAP:
		debug(2, "ClassicEngine::onGameStateEnter -> replaceView(InGame) [DUNGEON]");
		// InGameView kModeDungeon: drawMainScreenWindows(true) + 3D view + party panel.
		replaceView("InGame");
		view = dynamic_cast<Views::View *>(findView("InGame"));
		if (view)
			view->onEnter(next);
		break;
	case GS_WILDERNESS_MAP:
		debug(2, "ClassicEngine::onGameStateEnter -> replaceView(InGame) [WILDERNESS]");
		// InGameView kModeWilderness: drawMainScreenWindows(false) + area-map block.
		replaceView("InGame");
		view = dynamic_cast<Views::View *>(findView("InGame"));
		if (view)
			view->onEnter(next);
		break;
	case GS_AFTER_COMBAT:
		debug(2, "ClassicEngine::onGameStateEnter -> replaceView(InGame) [AFTER_COMBAT]");
		// InGameView kModeAfterCombat: drawMainScreenWindows(true) + loot panel.
		replaceView("InGame");
		view = dynamic_cast<Views::View *>(findView("InGame"));
		if (view)
			view->onEnter(next);
		break;
	case GS_COMBAT:
		debug(2, "ClassicEngine::onGameStateEnter -> replaceView(InGame) [COMBAT]");
		// InGameView kModeCombat: layout to be defined.
		replaceView("InGame");
		view = dynamic_cast<Views::View *>(findView("InGame"));
		if (view)
			view->onEnter(next);
		break;
	case GS_END_GAME:
		debug(2, "ClassicEngine::onGameStateEnter -> GameOver [END_GAME]");
		getGameText().clearMessageArea();
		replaceView(findView("GameOver"), true);
		break;
	default:
		debug(2, "ClassicEngine::onGameStateEnter no explicit view mapping for state=%d",
			(int)next);
		break;
	}
}

ECL::AddressSpace *ClassicEngine::getEclMemory() {
	if (!_eclVm)
		return nullptr;
	return &_eclVm->getMemory();
}

const ECL::AddressSpace *ClassicEngine::getEclMemory() const {
	if (!_eclVm)
		return nullptr;
	return &_eclVm->getMemory();
}

Common::SharedPtr<Goldbox::Data::DaxBlockGeo> ClassicEngine::getGeoBlockById(uint8 mapId) {
	return loadDax(Data::DaxFamily::kGeo, mapId).dynamicCast<Data::DaxBlockGeo>();
}

Common::SharedPtr<Goldbox::Data::DaxBlockGeo> ClassicEngine::getActiveGeoBlock() {
	// The renderer needs the GEO block that was actually loaded into
	// RuntimeGeoBlock (kVmFieldGeoBlockId), NOT the ECL script ID
	// (byteMapId / kVmFieldSavedEclId). These can differ when a map
	// uses a different ECL script than its GEO block number.
	const RuntimeGeoBlock &rtGeo = getRuntimeGeo();
	if (!rtGeo.isLoaded())
		return Common::SharedPtr<Data::DaxBlockGeo>();
	return getGeoBlockById(rtGeo.blockId());
}

bool ClassicEngine::captureRuntimeMapSnapshot(
		::Goldbox::RuntimeMapSnapshot &snapshot) const {
	const RuntimeExchange *exchange = getRuntimeExchange();
	if (!exchange)
		return false;

	return exchange->captureMapSnapshot(snapshot) && snapshot.valid;
}

bool ClassicEngine::getActiveMapPosition(uint16 &x, uint16 &y,
		uint8 &dir) const {
	::Goldbox::RuntimeMapSnapshot snapshot;
	if (!captureRuntimeMapSnapshot(snapshot))
		return false;

	x = snapshot.dungeonPos.x;
	y = snapshot.dungeonPos.y;
	dir = snapshot.dungeonDir;
	return true;
}

void ClassicEngine::closeWinGame() {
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

uint8 ClassicEngine::getGameSpeed() const {
	const ECL::AddressSpace *mem = getEclMemory();
	if (!mem)
		return 1;

	const ECL::EclLayoutAccess layout = profile().gameConfig().getLayoutAccess();
	const uint8 speed = mem->read8(layout.vmField(kVmFieldGameSpeed).vmAddr);
	return (speed == 0) ? 1 : speed;
}

void ClassicEngine::closePartyMenuService() {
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

uint8 ClassicEngine::trainingHallClasses() const {
	const ECL::AddressSpace *mem = getEclMemory();
	if (!mem)
		return 0;

	const ECL::EclLayoutAccess layout = profile().gameConfig().getLayoutAccess();
	const VmFieldLocation loc =
		layout.vmGlobalField(kVmGlobalFieldTrainingClasses);
	if (!VmLayout::isValid(loc))
		return 0;
	return mem->read8(loc.vmAddr);
}

void ClassicEngine::setLegacyMenuStatus(uint8 status) {
	_legacySharedState.byteMenuStatus = status;

	if (!_eclVm)
		return;

	ECL::EclLayoutAccess layout = profile().gameConfig().getLayoutAccess();
	ECL::AddressSpace &mem = _eclVm->getMemory();
	const uint16 menuStatusAddr = layout.runtimeField(ECL::kEclRuntimeMenuStatus);
	if (ECL::EclRuntimeLayout::isValidVmAddr(menuStatusAddr))
		mem.write8(menuStatusAddr, status);
}

uint8 ClassicEngine::currentEclId() {
	ECL::AddressSpace *mem = getEclMemory();
	if (!mem)
		return 0;
	ECL::EclLayoutAccess layout = profile().gameConfig().getLayoutAccess();
	return mem->read8(layout.vmField(kVmFieldSavedEclId).vmAddr);
}

void ClassicEngine::loadStartScript() {
	// EclVm.GameLoop loads the saved script id unless a saved game, which
	// holds its script, was loaded.
	ECL::AddressSpace *mem = getEclMemory();
	if (!mem)
		return;
	const uint16 savedIdAddr =
		profile().gameConfig().getVmLayout().field(kVmFieldSavedEclId).vmAddr;
	const uint8 eclId = startScriptId(mem->read8(savedIdAddr));
	if (!profile().gameConfig().previousScriptDuringInit())
		mem->write8(savedIdAddr, eclId);
	Goldbox::Data::DaxBlockPtr block = loadDax(::Goldbox::Data::DaxFamily::kEcl, eclId);
	if (!block || block->_data.size() <= 2) {
		warning("ClassicEngine::loadStartScript: ECL block %u not found", (unsigned)eclId);
		return;
	}

	// The block starts with a 2-byte size.
	mem->clearScript();
	const bool resumed = _resumeSavedGame;
	_resumeSavedGame = false;
	if (resumed)
		_eclVm->stateLoaded = true; // loadProgram() clears it again
	_eclVm->loadProgram(Common::Span<const uint8>(block->_data.data() + 2,
		block->_data.size() - 2), eclId);
	if (resumed) {
		// EclInit sets these for a saved game too.
		const VmLayout &layout = profile().gameConfig().getVmLayout();
		mem->write8(layout.field(kVmFieldNoMagicFlag).vmAddr, 0);
		mem->write8(layout.field(kVmFieldIndoorModeFlag).vmAddr, 1);
	}
}

void ClassicEngine::addPartyMember(Goldbox::Data::PlayerCharacter *member) {
	_party.push_back(member);
	if (_eclHost)
		_eclHost->syncPartyWindow(getSelectedCharacter());
}

void ClassicEngine::restoreLoadedMapResources(uint8 eclId,
		uint8 legacyMapType) {
	ECL::AddressSpace *mem = getEclMemory();
	if (!mem)
		return;
	ECL::EclLayoutAccess layout = profile().gameConfig().getLayoutAccess();

	// Original GB_EngineMain skips ECL_LoadBlock (bytes already in VMBANK3
	// from save) but still calls ECL_LoadHeader to parse entry points.
	if (_eclVm)
		_eclVm->loadProgramFromMemory(eclId);

	if (_eclHost) {
		if (legacyMapType < 2) {
			_eclHost->loadGeoBlock(
				mem->read8(layout.vmField(kVmFieldGeoBlockId).vmAddr));

			const uint16 wallBlocks = layout.vmField(kVmFieldSavedWallBlocks).vmAddr;
			const uint16 wallSlots = layout.vmField(kVmFieldSavedWallSlots).vmAddr;
			for (uint8 wallSlot = 1; wallSlot <= 3; ++wallSlot) {
				const int16 blockId = static_cast<int16>(static_cast<int8>(mem->read8(
					static_cast<uint16>(wallBlocks + wallSlot - 1))));
				const uint8 setSlot = mem->read8(
					static_cast<uint16>(wallSlots + wallSlot - 1));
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

void ClassicEngine::rebuildAfterLoad(GameState state, bool intoRuntime) {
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

bool ClassicEngine::getDebugWallSetState(int slot,
		DebugWallSetState &state) const {
	if (!_eclHost || slot < 1 || slot > 3)
		return false;

	const ClassicEngineHost::WallSetRuntimeState &hostState =
		_eclHost->wallSetState(slot);
	state.loaded = hostState.loaded;
	state.walldefBlockId = hostState.walldefBlockId;
	state.tileBlockId = hostState.tileBlockId;
	state.chunkIndex = hostState.chunkIndex;
	return true;
}

bool ClassicEngine::queueInGameCommand(Views::InGameView::InGameCommand cmd) {
	Views::InGameView *inGameView = getInGameView();
	if (!inGameView)
		return false;

	inGameView->queueCommand(cmd);
	return true;
}

bool ClassicEngine::tick() {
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
				if (getGameState() == GS_END_GAME) {
					// A beaten party finishes neither its step nor its rest.
					_campEntryPending = false;
					_dungeonMove = DungeonMoveState();
					_travelPending = false;
				}
				if (_campEntryPending) {
					_campEntryPending = false;
					if (finalizeResult == VM_HALTED)
						enterCampAfterOnRest();
				}
				if (_dungeonMove.pending) {
					if (finalizeResult == VM_HALTED)
						finishDungeonMove();
					else
						_dungeonMove = DungeonMoveState();
				}
				if (_travelPending) {
					if (finalizeResult == VM_HALTED)
						finishTravelStep();
					else
						_travelPending = false;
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
			} else if (_dungeonMove.pending) {
				if (resume == VM_ERROR)
					_dungeonMove = DungeonMoveState();
				else
					finishDungeonMove();
			} else if (_travelPending) {
				if (resume == VM_ERROR)
					_travelPending = false;
				else
					finishTravelStep();
			} else if (_mapRuntimeReady
					&& (_eclVm->eclReady || _newEclPhase != kNewEclIdle)) {
				if (runNewEclDone() && _mapMenuPending)
					showMapMenu();
			} else if (!_mapRuntimeReady && isMapRuntimeState(getGameState())) {
				// ONINIT yielded and has now completed. Do post-init refresh.
				commitCurrentScriptId();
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
					ECL::EclLayoutAccess l = profile().gameConfig().getLayoutAccess();
					const uint16 x = m.read8(l.vmGlobalField(kVmGlobalFieldDungeonX).vmAddr);
					const uint16 y = m.read8(l.vmGlobalField(kVmGlobalFieldDungeonY).vmAddr);
					const uint8 d = static_cast<uint8>(m.read8(l.vmGlobalField(kVmGlobalFieldDungeonDir).vmAddr) & 0x03);
					syncIgv->setMapPosition(x, y, static_cast<uint8>(d * 2));
				}
				finishFirstScript();
			}
		}
	}

	if (isMapRuntimeState(getGameState())) {
		dispatchPlayerCommand();
		refreshLegacySharedRuntimeState();
	}

	return handled;
}

VmResult ClassicEngine::executeEclAtScriptAddress(uint16 scriptPc,
		uint32 maxSteps) {
	if (!_eclVm)
		return VM_ERROR;

	const VmResult r = _eclVm->runAtScriptAddress(scriptPc, maxSteps);
	_eclFlags.suspended = (r == VM_YIELD);
	return r;
}

GameState ClassicEngine::mapStateForLocation(const LocationContext &ctx) {
	// The map state a location implies, used for service return
	// instead of unconditionally choosing GS_DUNGEON_MAP. Wilderness kinds
	// (west/central/east) resume GS_WILDERNESS_MAP; dungeon resumes
	// GS_DUNGEON_MAP.
	return ctx.isWilderness() ? GS_WILDERNESS_MAP : GS_DUNGEON_MAP;
}

void ClassicEngine::saveCallerLocation() {
	// Capture the caller location before a camp/shop/temple/battle sub-loop so
	// its EXIT can resume the map state it came from.
	_savedCallerLocation = _location;
	_hasSavedCallerLocation = true;
}

bool ClassicEngine::restoreCallerLocation() {
	// Restore the saved caller location on service EXIT. A NEW ECL transition
	// does not call this; it replaces _location via initializeMapRuntimeForState
	// instead.
	if (!_hasSavedCallerLocation)
		return false;
	_location = _savedCallerLocation;
	_hasSavedCallerLocation = false;
	return true;
}

bool ClassicEngine::isMapRuntimeState(GameState state) const {
	return state == GS_DUNGEON_MAP || state == GS_WILDERNESS_MAP
		|| state == GS_SHOP || state == GS_CAMPING
		|| state == GS_AFTER_COMBAT || state == GS_COMBAT;
}

Views::InGameView *ClassicEngine::getInGameView() {
	UIElement *view = findView("InGame");
	if (!view)
		return nullptr;
	return dynamic_cast<Views::InGameView *>(view);
}

void ClassicEngine::applyLocationContext(
		const ::Goldbox::RuntimeMapSnapshot &snapshot, GameState dungeonState) {
	ECL::EclLayoutAccess layout = profile().gameConfig().getLayoutAccess();
	ECL::AddressSpace &mem = _eclVm->getMemory();
	const uint16 rtGameStateAddr = layout.runtimeField(ECL::kEclRuntimeGameState);

	// The location context owns the location type; the game state and mapType
	// are derived from it.
	const uint8 mapId = snapshot.mapId;
	const uint8 view3dFlag = snapshot.indoorMode ? 1 : 0;
	_location.kind = classifyLocation(mapId, view3dFlag);
	_location.syncRegion();
	_location.activeEclId = mapId;
	_location.activeGeoId = snapshot.geoId;
	_location.dungeonPos = snapshot.dungeonPos;
	_location.dungeonDir = snapshot.dungeonDir & 0x03;
	_location.wildernessPos = snapshot.wildernessPos;
	_location.indoorRender = snapshot.indoorMode;

	onLocationChanged();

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

void ClassicEngine::initializeMapRuntimeForState(GameState state) {
	debug(3, "ClassicEngine::initializeMapRuntimeForState state=%d", (int)state);
	_mapRuntimeNeedsInit = false;
	_mapRuntimeReady = false;
	_newEclPhase = kNewEclIdle;
	_mapMenuPending = false;
	_campEntryPending = false;
	_travelPending = false;
	_dungeonMove = DungeonMoveState();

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

	ECL::EclLayoutAccess layout = profile().gameConfig().getLayoutAccess();
	ECL::AddressSpace &mem = _eclVm->getMemory();
	::Goldbox::RuntimeMapSnapshot snapshot;
	if (!captureRuntimeMapSnapshot(snapshot))
		return;

	const bool keepPrevious = profile().gameConfig().previousScriptDuringInit();
	if (keepPrevious)
		snapshot.mapId = _eclVm->getScriptId();
	const uint8 mapId = snapshot.mapId;
	_legacySharedState.byteMapId = mapId;

	applyLocationContext(snapshot, state);

	// G_SaveMapId writeback (original writes BYTE_MAP_ID to world state
	// before ECL_ONINIT and at the top of the main loop).
	const uint16 saveMapIdAddr = layout.vmField(kVmFieldSavedEclId).vmAddr;
	if (!keepPrevious && VmLayout::isValid(layout.vmField(kVmFieldSavedEclId)))
		mem.write8(saveMapIdAddr, mapId);

	// Dispatch ON_INIT at runtime bootstrap point (ENGINE_Execute(ECL_ONINIT)).
	debug(3, "ClassicEngine::initializeMapRuntimeForState dispatching ECL ON_INIT mapId=%u",
		(unsigned)mapId);
	const bool wasStateLoaded = _eclVm->stateLoaded;
	const VmResult initResult = runEclEntryPoint(ECL::kEclRuntimeOnInitEntry);
	if (initResult != VM_YIELD)
		commitCurrentScriptId();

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
		debug(3, "ClassicEngine::initializeMapRuntimeForState POST-ONINIT restored pos x=%u y=%u dir=%u",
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
			ECL::EclLayoutAccess syncLayout = profile().gameConfig().getLayoutAccess();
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

	finishFirstScript();
}

void ClassicEngine::finishFirstScript() {
	_mapRuntimeReady = true;

	// Pool's GameLoop leaves the new script for after the next command.
	if (_eclVm->eclReady && profile().gameConfig().previousScriptDuringInit()
			&& !runNewEclDone()) {
		_mapMenuPending = true;
		return;
	}
	showMapMenu();
}

void ClassicEngine::showMapMenu() {
	_mapMenuPending = false;
	// Show the in-game menu now that ON_INIT and viewport refresh are done
	// (equivalent to reaching DIALOG_InGame in the original).
	if (g_events) {
		g_events->postEclStateMessage(EclVmMessage::ST_INGAME_MENU_VISIBLE,
			1, EclVmMessage::VT_UINT8);
	}
}

void ClassicEngine::refreshLegacySharedRuntimeState() {
	_legacySharedState.byteGameState = getGameState();
	_legacySharedState.ptrCharacter = getSelectedCharacter();
	_legacySharedState.boolSuspendFlag = _eclFlags.suspended;

	if (!_eclVm)
		return;

	ECL::EclLayoutAccess layout = profile().gameConfig().getLayoutAccess();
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

VmResult ClassicEngine::runEclEntryPoint(ECL::EclRuntimeFieldId entryField,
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
	debug(3, "ClassicEngine::runEclEntryPoint field=%d index=%u entryPc=0x%04X",
		(int)entryField, (unsigned)entryIndex, entryPc);
	if (entryPc == 0) {
		debug(3, "ClassicEngine::runEclEntryPoint entryPc=0, skipping");
		return VM_OK;
	}

	const VmResult result = executeEclAtScriptAddress(entryPc, maxSteps);
	debug(3, "ClassicEngine::runEclEntryPoint result=%d eclReady=%d",
		(int)result, (int)_eclVm->eclReady);
	_eclFlags.eclReady = _eclVm->eclReady;
	return result;
}

VmResult ClassicEngine::runProgramService(uint8 programID) {
	if (!_eclVm)
		return VM_ERROR;

	const ProgramService service = resolveProgramService(programID);
	if (service == kServiceUnknown) {
		warning("ClassicEngine::runProgramService: unknown PROGRAM id %u",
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
		if (!_eclHost || !hasEnding())
			return VM_OK;
		const VmResult r = _eclHost->beginWinGameAsync();
		if (r != VM_YIELD)
			return r;

		saveCallerLocation();
		showEnding();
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

void ClassicEngine::syncViewDirection(uint8 cardinal) {
	if (!_eclVm)
		return;
	ECL::EclLayoutAccess layout = profile().gameConfig().getLayoutAccess();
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

void ClassicEngine::restoreSelectionIfPresent(
		::Goldbox::Data::PlayerCharacter *savedSelection) {
	// Re-select the saved character only if it is still a
	// live party member. Party membership is the stable identity here: a
	// character removed mid-command (removeLoadedCharacter) is no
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

void ClassicEngine::dispatchPlayerCommand() {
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

	ECL::EclLayoutAccess layout = profile().gameConfig().getLayoutAccess();
	ECL::AddressSpace &mem = _eclVm->getMemory();

	// PRESERVE the selected character across the command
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
		_travelPending = true;
		beginTravelStep(savedSelection);
		if (runEclEntryPoint(ECL::kEclRuntimeOnMoveEntry) == VM_YIELD) {
			_eclFlags.suspended = true;
			return;
		}
		finishTravelStep();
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

		// Look advances one turn, charged once.
		// The original charged two minutes here (field=1, amount=2); that is
		// wrong - Look is a one-shot search, so it uses the same one-turn form
		// (field=2, amount=1) as the search-move path in this same dispatcher.
		if (_eclVm) {
			timeAddUnits(_eclVm->getMemory(), clockAddresses(layout),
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
			// Flags were already restored above.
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

	// Exploration phases in the original order. The
	// original committed the destination coordinates AND charged time BEFORE
	// running ONMOVE. The corrected order is PREPARE_INTENT -> EXEC_ONMOVE ->
	// RESOLVE: prepare a prospective destination + leave flag WITHOUT writing
	// x/y or charging time, run ONMOVE first, and only then commit position and
	// advance the clock once. The resumable phase semantics are encoded and
	// unit tested in classic/exploration_operation.*; this dispatcher is the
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
		// SAVE(SavedMapX, DungeonX) to restore the pre-move position.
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
	// A yielded ONMOVE finishes the step from tick() once it completes.
	_dungeonMove.pending = true;
	_dungeonMove.destX = static_cast<uint8>(pendingDestX);
	_dungeonMove.destY = static_cast<uint8>(pendingDestY);
	_dungeonMove.cardinal = moveCardinal;
	_dungeonMove.previousX = previousX;
	_dungeonMove.previousY = previousY;
	_dungeonMove.selection = savedSelection;
	const VmResult onMove = runEclEntryPoint(ECL::kEclRuntimeOnMoveEntry);
	if (onMove == VM_YIELD) {
		// Suspend at the ONMOVE boundary: NO coordinate/time commit happened.
		// Selection is left untouched so it survives the resume.
		_eclFlags.suspended = true;
		return;
	}
	finishDungeonMove();
}

void ClassicEngine::finishDungeonMove() {
	if (!_dungeonMove.pending || !_eclVm)
		return;
	_dungeonMove.pending = false;
	Goldbox::Data::PlayerCharacter *const savedSelection = _dungeonMove.selection;
	_dungeonMove.selection = nullptr;
	Views::InGameView *inGameView = getInGameView();
	if (!inGameView) {
		restoreSelectionIfPresent(savedSelection);
		return;
	}

	ECL::EclLayoutAccess layout = profile().gameConfig().getLayoutAccess();
	ECL::AddressSpace &mem = _eclVm->getMemory();
	const uint16 moveDirAddr =
		layout.vmGlobalField(kVmGlobalFieldDungeonDir).vmAddr;
	const uint16 moveXAddr = layout.vmGlobalField(kVmGlobalFieldDungeonX).vmAddr;
	const uint16 moveYAddr = layout.vmGlobalField(kVmGlobalFieldDungeonY).vmAddr;
	const uint8 moveCardinal = _dungeonMove.cardinal;
	const uint8 previousX = _dungeonMove.previousX;
	const uint8 previousY = _dungeonMove.previousY;
	const int pendingDestX = _dungeonMove.destX;
	const int pendingDestY = _dungeonMove.destY;
	const bool pendingValid = true;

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
			timeAddUnits(mem, clockAddresses(layout), _party,
				effectsRuntime(), getGameState(), 1, 1,
				getEffectHostBridge());
		else
			timeAddUnits(mem, clockAddresses(layout), _party,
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
		// Restore the saved selection (stable-id checked)
		// only after the yielded scripts/transitions completed on this path.
		restoreSelectionIfPresent(savedSelection);
		return;
	}

	// eclReady == true: NEWECL fired during ON_MOVE.
	if (!runNewEclDone())
		return;

	// NEW-ECL transition drained - restore the saved
	// selection (stable-id checked) at the loop boundary before awaiting input.
	restoreSelectionIfPresent(savedSelection);
}

void ClassicEngine::enterCampAfterOnRest() {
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

void ClassicEngine::leaveCamp(bool interrupted) {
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

void ClassicEngine::commitCurrentScriptId() {
	// GameLoop and NewEclDone: unless the on-load entry switched scripts
	// again, the saved script id becomes the current script.
	if (!_eclVm || _eclVm->eclReady
			|| !profile().gameConfig().previousScriptDuringInit())
		return;
	const VmLayout &layout = profile().gameConfig().getVmLayout();
	if (VmLayout::isValid(layout.field(kVmFieldSavedEclId)))
		_eclVm->getMemory().write8(layout.field(kVmFieldSavedEclId).vmAddr,
			_eclVm->getScriptId());
}

bool ClassicEngine::runNewEclDone() {
	if (!_eclVm)
		return true;

	ECL::EclLayoutAccess layout = profile().gameConfig().getLayoutAccess();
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
			commitCurrentScriptId();
			::Goldbox::RuntimeMapSnapshot snapshot;
			if (captureRuntimeMapSnapshot(snapshot)) {
				if (profile().gameConfig().previousScriptDuringInit())
					snapshot.mapId = _eclVm->getScriptId();
				const LocationKind kind = classifyLocation(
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

RuntimeExchange *ClassicEngine::getRuntimeExchange() {
	return _runtimeExchange.get();
}

const RuntimeExchange *ClassicEngine::getRuntimeExchange() const {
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
		// amount = 5. Same call shape as for search.
		Goldbox::timeAddUnits(_mem, _clockAddrs, _party, _handler,
			_gameState, 1, 5, getEffectHostBridge());
	}

	bool restoreOneHitPoint(Goldbox::Data::ADnDCharacter *member) override {
		// FxEngine.RestoreHitPoints(cur, 1, False): +1 HP, and an
		// unconscious member healed this way wakes up.
		if (!member || member->hitPoints.current >= member->hitPoints.max)
			return false;
		return member->healHp(1, false);
	}

	int rollInterruptionPercent() override {
		return VmInterface::rollDice(1, 100);
	}

private:
	ECL::AddressSpace &_mem;
	const Goldbox::TimeFieldAddresses _clockAddrs;
	Common::List<Goldbox::Data::PlayerCharacter *> &_party;
	Goldbox::Data::Effects::EffectHandlerBase *_handler;
	Goldbox::GameState _gameState;
};

} // namespace

bool ClassicEngine::runRest() {
	if (!beginRest(campRestMinutes()))
		return false;
	while (stepRest(64)) {
	}
	return restInterrupted();
}

uint16 ClassicEngine::campRestMinutes() {
	uint16 maxMinutes = 0;
	for (Common::List<Goldbox::Data::PlayerCharacter *>::iterator it =
			_party.begin(); it != _party.end(); ++it) {
		Goldbox::Data::ADnDCharacter *member =
			dynamic_cast<Goldbox::Data::ADnDCharacter *>(*it);
		if (!member)
			continue;
		const uint16 minutes = SpellPreparation(member).campPrepTime();
		if (minutes > maxMinutes)
			maxMinutes = minutes;
	}
	return maxMinutes;
}

bool ClassicEngine::beginRest(uint32 minutes) {
	if (!_eclVm)
		return false;

	ECL::AddressSpace &mem = _eclVm->getMemory();
	ECL::EclLayoutAccess layout = profile().gameConfig().getLayoutAccess();

	// Gather the party in list order.
	Common::Array<Goldbox::Data::ADnDCharacter *> party;
	for (Common::List<Goldbox::Data::PlayerCharacter *>::iterator it =
			_party.begin(); it != _party.end(); ++it) {
		party.push_back(static_cast<Goldbox::Data::ADnDCharacter *>(*it));
	}

	// Area safe-rest fields (zone1[REST_SAFE_TIME], zone1[REST_INTERRUPT_PCT]).
	const uint8 safeTime = mem.read8(
		layout.vmGlobalField(kVmGlobalFieldRestSafeTime).vmAddr);
	const uint8 interruptPct = mem.read8(
		layout.vmGlobalField(kVmGlobalFieldRestInterruptChance).vmAddr);

	_restOp.start(party, minutes, safeTime, interruptPct);
	return true;
}

bool ClassicEngine::stepRest(int maxTicks) {
	if (!_eclVm || !_restOp.isResting())
		return false;

	HostRestEnvironment env(_eclVm->getMemory(),
		clockAddresses(profile().gameConfig().getLayoutAccess()), _party,
		effectsRuntime(), getGameState());
	for (int i = 0; i < maxTicks && _restOp.isResting(); ++i)
		_restOp.advanceTick(env);
	return _restOp.isResting();
}

} // namespace Classic
} // namespace Goldbox
