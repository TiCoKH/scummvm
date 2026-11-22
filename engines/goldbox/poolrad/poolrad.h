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

#ifndef GOLDBOX_POOLRAD_POOLRAD_H
#define GOLDBOX_POOLRAD_POOLRAD_H

#include "common/hashmap.h"
#include "goldbox/engine.h"
#include "goldbox/data/format/dax_format.h"
#include "goldbox/poolrad/views/views.h"
#include "goldbox/gfx/icon_manager.h"
#include "goldbox/gfx/battlefield_tilemap.h"
#include "goldbox/poolrad/effect_handler.h"
#include "goldbox/gfx/walldef_surface_builder.h"
#include "goldbox/ecl/ecl_vm.h"
#include "goldbox/runtime/runtime_exchange.h"
#include "goldbox/poolrad/ecl/poolrad_game_config.h"
#include "goldbox/poolrad/ecl/poolrad_engine_host_impl.h"
#include "goldbox/ecl/runtime_layout.h"
#include "goldbox/poolrad/location_context.h"
#include "goldbox/poolrad/rest_operation.h"
#include "goldbox/poolrad/wilderness_atlas.h"
#include "goldbox/poolrad/wilderness_travel.h"
#include "goldbox/data/daxblock.h"
#include "common/ptr.h"
//#include "goldbox/poolrad/data/character.h"
//#include "goldbox/poolrad/files/game_archive.h"
//#include "goldbox/poolrad/data/saved.h"
//#include "goldbox/poolrad/gfx/pics.h"

namespace Goldbox {
namespace Data {
}
}

namespace Goldbox {
namespace Poolrad {

class PoolradRuntimeExchange;

namespace Data {
typedef ::Goldbox::Data::DaxBlockGeo DaxBlockGeo;
}

struct DebugWallSetState {
	bool loaded = false;
	uint8 walldefBlockId = 0xFF;
	uint8 tileBlockId = 0xFF;
	uint8 chunkIndex = 0;
};

const int MAX_CHARACTERS = 8;
const int MAX_PC_IN_PARTY = 6;
const int MAX_NPC_IN_PARTY = 2;

class PoolradEngine : public Goldbox::Engine {
private:
	/** Write SAVGAMx.DAT and the party files in a platform's save format. */
	bool saveLegacyGame(char slotLetter, const Common::Path &savePath,
		const ::Goldbox::Data::DaxFormat &format, Common::String &errorMessage);

	bool _monsterPics = true;
	bool _portraitsOn = true;
	// Set once the game is won: training is free (not saved, as the original).
	bool _trainingFree = false;
	RestOperation _restOp;
	WildernessAtlas _wildernessAtlas;
	void loadWildernessAtlas();

	Poolrad::Views::Views *_views = nullptr;
	Gfx::IconManager *_iconManager = nullptr;
	Gfx::BattlefieldTilemap _battlefield;
	uint16 _mapX = 0, _mapY = 0;

	// -------------------------------------------------------------------
	// ECL VM runtime
	// -------------------------------------------------------------------

	/** Flags tracking async ECL completion states. */
	struct EclRuntimeFlags {
		bool wallsetReady  = false;
		bool geoReady      = false;
		bool mapDataReady  = false;
		bool screenRefresh = false;
		bool eclReady      = false;
		bool suspended     = false;
	};

	PoolradGameConfig                           _eclConfig;
	Common::ScopedPtr<ECL::EclVM>              _eclVm;
	Common::ScopedPtr<PoolradEngineHostImpl>   _eclHost;
	Common::ScopedPtr<PoolradRuntimeExchange>  _runtimeExchange;
	EclRuntimeFlags                            _eclFlags;
	bool                                       _mapRuntimeNeedsInit = false;
	bool                                       _mapRuntimeReady = false;

	// Step of NewEclDone that a yielded script belongs to.
	enum NewEclPhase {
		kNewEclIdle,
		kNewEclOnInit,
		kNewEclOnMove,
		kNewEclOnSearch
	};
	NewEclPhase                                _newEclPhase = kNewEclIdle;
	// ONREST yielded on Encamp; open camp once it completes.
	bool                                       _campEntryPending = false;
	// Wilderness step whose ONMOVE yielded; finished once it completes.
	struct WildernessMoveState {
		bool pending = false;
		WildernessTravel::Compass dir = WildernessTravel::Compass();
		::Goldbox::Data::PlayerCharacter *selection = nullptr;
	};
	WildernessMoveState                        _wildernessMove;

	/**
	 * Shared engine/VM runtime state (legacy globals mirror).
	 *
	 * This intentionally centralizes variables used by both the ECL VM and
	 * host UI loop, mirroring original GB_EngineMain globals:
	 * BYTE_GAME_STATE, BOOL_STATE_LOADED, BYTE_MAP_ID, PTR_CHARACTER,
	 * BOOL_SUSPEND_FLAG, BOOL_3D_REDRAW, BOOL_PICTURE_READY.
	 */
	struct LegacySharedRuntimeState {
		GameState byteGameState = GS_START_MENU;
		bool boolStateLoaded = false;
		uint8 byteMapId = 0;
		uint8 byteMenuStatus = 0;
		void *ptrCharacter = nullptr;
		bool boolSuspendFlag = false;
		bool bool3dRedraw = true;
		bool boolPictureReady = false;

	};

	LegacySharedRuntimeState _legacySharedState;

	/**
	 * GB13-021 — authoritative location TYPE owner.
	 *
	 * _location holds the live location kind/region/coords independent of the
	 * indoor render flag. NewEclDone (initializeMapRuntimeForState) assigns it;
	 * RuntimeMapSnapshot.mapType is derived from it. _savedCallerLocation keeps
	 * the caller location across a camp/shop/temple/battle sub-loop so a
	 * service EXIT returns to the caller's location instead of unconditionally
	 * choosing GS_DUNGEON_MAP. _hasSavedCallerLocation guards the slot.
	 */
	LocationContext _location;
	LocationContext _savedCallerLocation;
	bool            _hasSavedCallerLocation = false;

	bool isMapRuntimeState(GameState state) const;
	Views::InGameView *getInGameView();
	void initializeMapRuntimeForState(GameState state);
	void applyLocationContext(const ::Goldbox::RuntimeMapSnapshot &snapshot,
			GameState dungeonState);
	// Runs NewEclDone after NEWECL; returns false when a script yielded.
	bool runNewEclDone();
	void refreshLegacySharedRuntimeState();
	VmResult runEclEntryPoint(ECL::EclRuntimeFieldId entryField,
			uint32 maxSteps = 1000000);
	void dispatchPlayerCommand();
	// MovePartyWilderness tail after ONMOVE: the step, then ONSEARCH.
	void continueWildernessMove();
	// EclVm.EnterCamp tail after ONREST: open CampMainMenu.
	void enterCampAfterOnRest();
	// EclVm.EnterCamp tail after CampMainMenu: map view, ONRESTINTR if the
	// rest was interrupted, then back to MapMainMenu.
	void leaveCamp(bool interrupted);

	// GB13-022 (Req 28.4): restore the selection saved at the command loop
	// boundary, but ONLY when that character is still in the party (stable-id
	// style check) so a member removed mid-command is not stale-restored.
	void restoreSelectionIfPresent(
			::Goldbox::Data::PlayerCharacter *savedSelection);

protected:
	void setup() override;
	bool initializeGameData() override;
	bool loadGameAssets() override;
	void loadDaxFiles();
	/** PC-98 Japanese: japanese_global_strings.yml over the English strings. */
	void loadJapaneseStrings();
	/** PC-98 English translation: poolrad98english.dat, the scripts' English. */
	void loadEnglishScripts();
	/** The English of a PC-98 script string by its 0x80 tag address. */
	static bool translateScriptString(uint16 tagAddr, Common::String &text);
	Common::HashMap<uint32, Common::String> _englishScripts;
	bool _pc98English = false;
	bool initializeRuntimeSystems() override;
	GUI::Debugger *getConsole() override;
	void onGameStateEnter(GameState prev, GameState next) override;
	bool tick() override;

public:
	PoolradEngine(OSystem *syst, const GoldboxGameDescription *gameDesc);
	~PoolradEngine() override;
	void initializePath(const Common::FSNode &gamePath) override;

	/**
	 * Get the global icon manager.
	 * @return Pointer to the icon manager
	 */
	Gfx::IconManager *getIconManager() const { return _iconManager; }
	Gfx::BattlefieldTilemap &getBattlefield() { return _battlefield; }
	const Gfx::BattlefieldTilemap &getBattlefield() const { return _battlefield; }
	EffectHandler *effectsRuntime() { return static_cast<EffectHandler *>(_effectHandler); }
	ECL::AddressSpace *getEclMemory();
	const ECL::AddressSpace *getEclMemory() const;

	/**
	 * GB13-020: the ECL host implementation, needed by roster actions (DROP /
	 * REMOVE) to invoke the shared active-party removal ownership op
	 * (removeLoadedCharacter). Returns nullptr before the runtime is set up.
	 */
	PoolradEngineHostImpl *getEclHost() { return _eclHost.get(); }
	bool captureRuntimeMapSnapshot(::Goldbox::RuntimeMapSnapshot &snapshot) const;
	ECL::EclVM *getEclVm() { return _eclVm.get(); }

	/** GB13-021 authoritative location context (TYPE owner). */
	const LocationContext &getLocationContext() const { return _location; }
	void setLocationContext(const LocationContext &ctx) { _location = ctx; }

	/**
	 * Save/restore the caller location across a service sub-loop so a
	 * camp/shop/temple/battle EXIT resumes the map state it came from. A NEW
	 * ECL transition replaces the location instead and does NOT restore.
	 */
	void saveCallerLocation();
	bool restoreCallerLocation();
	bool hasSavedCallerLocation() const { return _hasSavedCallerLocation; }

	/**
	 * Map state (GS_DUNGEON_MAP vs GS_WILDERNESS_MAP) implied by a location
	 * context's kind. Used by the service-return path instead of
	 * unconditionally choosing GS_DUNGEON_MAP.
	 */
	static GameState mapStateForLocation(const LocationContext &ctx);
	Data::DaxBlockGeo *getGeoBlockById(uint8 mapId);
	Data::DaxBlockGeo *getActiveGeoBlock();
	void initGameDefaults();
	bool getActiveMapPosition(uint16 &x, uint16 &y, uint8 &dir) const;
	// End of the PROGRAM 8 ending: back to the game, the script resumes.
	void closeWinGame();
	uint8 getGameSpeed() const;
	// Leave the PROGRAM 0 party menu and resume the waiting script.
	void closePartyMenuService();
	// Class mask of the training hall the party is in (0 = no training).
	uint8 trainingHallClasses() const;
	bool isTrainingFree() const { return _trainingFree; }
	const WildernessAtlas &getWildernessAtlas() const { return _wildernessAtlas; }

	// GDVars.monsterPics / portraitsOn (Camp Alter > Pics). Kept outside
	// VM memory and copied into zone0 settings when saving.
	bool monsterPicsOn() const { return _monsterPics; }
	bool portraitsOn() const { return _portraitsOn; }
	void setMonsterPics(bool on) { _monsterPics = on; }
	void setPortraitsOn(bool on) { _portraitsOn = on; }
	// Legacy DOS import/export path: reads/writes the original-format
	// SAVGAM%c.DAT plus per-character .SAV/.ITM/.SPC companions. This is a
	// separate, working path and is NOT the native ScummVM save (that native
	// path is disabled for GB13-033 containment while Engine::syncGame is a
	// placeholder - see Engine::kNativeSaveImplemented).
	bool saveGameSlotX86(char slotLetter, Common::String &errorMessage);
	/**
	 * Write the current game as an original save of another version (DOS or
	 * Amiga), into that version's save directory under the game path.
	 */
	bool saveGameSlotAs(char slotLetter, Common::Platform platform,
		Common::Path &savePath, Common::String &errorMessage);
	bool loadGameSlotX86(char slotLetter, Common::String &errorMessage);
	/** The ECL block of the running script (the map the party is on). */
	uint8 currentEclId();

	/**
	 * Restore the map resources of freshly loaded VM memory: ECL header from
	 * VMBANK3, GEO block and saved wall sets (dungeon) or the icon block
	 * (wilderness), and the default skybox colours.
	 */
	void restoreLoadedMapResources(uint8 eclId, uint8 legacyMapType);

	/**
	 * Rebuild runtime and views after a load swapped in new state. Unlike
	 * setGameState() this also runs when the loaded state equals the current
	 * one, and always re-runs map initialization for map states.
	 */
	void rebuildAfterLoad(GameState state, bool intoRuntime);

	/**
	 * GB13-033 24.2: native (ScummVM) save/load serializer override. Drives the
	 * versioned NativeSave schema against this engine's authoritative state.
	 * Distinct from the legacy DOS path above.
	 */
	Common::Error syncGameState(Common::Serializer &s) override;

	/**
	 * GB13-033 24.3: native LOAD is transactional. We override loadGameStream
	 * so the load runs over the RAW stream (readInto -> validate -> commit)
	 * instead of through the Serializer seam used for saving: a Serializer
	 * hides the stream, and a short read on a MemoryReadStream sets only eos()
	 * (not err()), so end-of-stream truncation would otherwise be invisible. A
	 * failed load leaves the previous game fully usable. Saving still routes
	 * through the base saveGameStream -> syncGame -> syncGameState path.
	 */
	Common::Error loadGameStream(Common::SeekableReadStream *stream) override;

	/**
	 * GB13-033 24.2 (Requirement 30.3): native save is only offered at a stable
	 * save boundary. Routes through Engine::nativeSaveAllowed(context) so that
	 * once kNativeSaveImplemented flips on (24.3), saving stays DISABLED in
	 * unsupported combat/rest/modal contexts instead of being advertised.
	 */
	bool canSaveGameStateCurrently(Common::U32String *msg = nullptr) override;

	/**
	 * GB13-033 24.2 (Requirement 30.3): true only when the current context
	 * supports a clean native save (stable dungeon/wilderness map state, VM not
	 * suspended mid-script, no unresolved host request / pending transaction).
	 * Feeds canSaveGameStateCurrently so saving is DISABLED, not advertised, in
	 * unsupported combat/rest/modal contexts.
	 */
	bool isSaveBoundaryStable() const;
	void setLegacyMenuStatus(uint8 status);
	bool getDebugWallSetState(int slot, DebugWallSetState &state) const;
	bool queueInGameCommand(Views::InGameView::InGameCommand cmd);

	/**
	 * Write cardinal direction to VM memory and trigger viewport redraw.
	 * Called by InGameView on turn keys (4/6/2) without dispatching ONMOVE.
	 */
	void syncViewDirection(uint8 cardinal);

	/**
	 * Execute ECL bytecode from an absolute script VM address.
	 * Returns VM_YIELD when an async syscall suspends the VM.
	 */
	VmResult executeEclAtScriptAddress(uint16 scriptPc,
			uint32 maxSteps = 1000000);
	/**
	 * GB13-018: run the shared camp/spell-book rest operation to completion.
	 *
	 * Computes the max regain time from the party (ACTION_Rest), reads the
	 * area REST_SAFE_TIME / REST_INTERRUPT_PCT fields, then drives the shared
	 * RestOperation in five-minute ticks (frame-bounded internally) advancing
	 * the clock/effects, healing, spell preparation, base preparation and the
	 * interruption roll in the exact original order.
	 *
	 * ECL (ONREST / ONRESTINTR) is NOT invoked here: only the completion
	 * reason is returned so the camp wiring decides whether to run the camp
	 * interruption entry. Returns true when an interruption ended the rest.
	 */
	bool runRest();

	/**
	 * Camp.CampRestMenu: the party's longest CampSpellPrepTime in minutes;
	 * also sets each character's base preparation timer.
	 */
	uint16 campRestMinutes();

	/** GameTime.CampRest: start resting for @p minutes (frame-driven). */
	bool beginRest(uint32 minutes);

	/** Run up to @p maxTicks five-minute ticks; true while still resting. */
	bool stepRest(int maxTicks);

	/** "Stop Resting?" answered Yes. */
	void stopRest() { _restOp.requestStop(); }

	uint32 restRemainingMinutes() const { return _restOp.remainingMinutes(); }
	bool restInterrupted() const { return _restOp.shouldRunInterruptionEcl(); }

	/**
	 * GB13-007 (Requirement 31.1): host-owned PROGRAM service entry.
	 *
	 * The PROGRAM opcode (0x38) evaluates its id and the host
	 * (PoolradEngineHostImpl::executeProgram) restores any temporary LOAD
	 * CHARACTER selection, then routes here so the game-specific service runs
	 * where the ECL VM / lifecycle signals (eclReady, suspended, shouldQuit)
	 * live and ecl/ stays poolrad-free.
	 *
	 *   - PROGRAM 0  -> roster/training workflow, preserving the caller
	 *                   LocationContext and restoring the interface on return.
	 *   - PROGRAM 8  -> WinGame victory presentation, restoring the saved
	 *                   interface state afterward (NOT VM_HALTED, NOT a generic
	 *                   game-over view).
	 *   - PROGRAM 9  -> EnterCamp: ONREST -> camp -> optional ONRESTINTR, then
	 *                   restore the saved instruction position and EXIT,
	 *                   including nested camp interruption and NEW ECL (a NEW
	 *                   ECL during camp replaces the script; the obsolete saved
	 *                   PC is NOT resumed).
	 *
	 * Quit, a NEW ECL replacing the script, and a missing service resource all
	 * unwind without resuming an obsolete script and never delete the party.
	 */
	VmResult runProgramService(uint8 programID);

	RuntimeExchange *getRuntimeExchange() override;
	const RuntimeExchange *getRuntimeExchange() const override;
	const LegacySharedRuntimeState &getLegacySharedRuntimeState() const {
		return _legacySharedState;
	}
};

extern PoolradEngine *g_engine;

// Referencing this symbol from metaengine.cpp forces the archive member
// containing this file's GameFactory::Registrar to be linked into static
// builds (module.mk builds each engine as a real .a, so otherwise nothing
// would pull in an object whose only effect is a static initializer).
extern int kForceLinkPoolrad;

} // namespace Poolrad
} // namespace Goldbox

#endif
