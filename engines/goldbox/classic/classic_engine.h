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

#ifndef GOLDBOX_CLASSIC_CLASSIC_ENGINE_H
#define GOLDBOX_CLASSIC_CLASSIC_ENGINE_H

#include "common/ptr.h"
#include "goldbox/engine.h"
#include "goldbox/data/daxblock.h"
#include "goldbox/data/format/dax_format.h"
#include "goldbox/data/items/random_item.h"
#include "goldbox/ecl/ecl_vm.h"
#include "goldbox/ecl/runtime_layout.h"
#include "goldbox/gfx/battlefield_tilemap.h"
#include "goldbox/gfx/icon_manager.h"
#include "goldbox/gfx/walldef_surface_builder.h"
#include "goldbox/classic/ecl/classic_engine_host.h"
#include "goldbox/classic/location_context.h"
#include "goldbox/classic/post_combat.h"
#include "goldbox/classic/rest_operation.h"
#include "goldbox/classic/views/in_game_view.h"
#include "goldbox/runtime/runtime_exchange.h"

namespace Goldbox {

namespace Classic {

class ClassicRuntimeExchange;

namespace Views {
struct SharedViews;
namespace Dialogs {
class CharacterProfile;
}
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

/**
 * The first-generation Gold Box engine: the ECL game loop, party, camp, map
 * commands and services. A game derives from it, sets its GameProfile and adds
 * its own files, saves and overland travel.
 */
class ClassicEngine : public Goldbox::Engine {
public:
	ClassicEngine(OSystem *syst, const GoldboxGameDescription *gameDesc);
	~ClassicEngine() override;

	/**
	 * Get the global icon manager.
	 * @return Pointer to the icon manager
	 */
	Gfx::IconManager *getIconManager() const override { return _iconManager; }
	Gfx::BattlefieldTilemap &getBattlefield() { return _battlefield; }
	const Gfx::BattlefieldTilemap &getBattlefield() const { return _battlefield; }
	Data::Effects::EffectHandlerBase *effectsRuntime() { return _effectHandler; }
	ECL::AddressSpace *getEclMemory();
	const ECL::AddressSpace *getEclMemory() const;

	/** Add a character to the party; the engine owns it from here on. */
	void addPartyMember(Goldbox::Data::PlayerCharacter *member);

	/**
	 * The ECL host implementation, needed by roster actions (DROP /
	 * REMOVE) to invoke the shared active-party removal ownership op
	 * (removeLoadedCharacter). Returns nullptr before the runtime is set up.
	 */
	ClassicEngineHost *getEclHost() { return _eclHost.get(); }
	bool captureRuntimeMapSnapshot(::Goldbox::RuntimeMapSnapshot &snapshot) const override;
	ECL::EclVM *getEclVm() { return _eclVm.get(); }

	/** The kind of place a script runs in (view3dFlag 0: no 3D view). */
	virtual LocationKind classifyLocation(uint8 eclId,
			uint8 view3dFlag) const = 0;

	/** Authoritative location context (TYPE owner). */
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
	Common::SharedPtr<Data::DaxBlockGeo> getGeoBlockById(uint8 mapId);
	Common::SharedPtr<Data::DaxBlockGeo> getActiveGeoBlock();
	bool getActiveMapPosition(uint16 &x, uint16 &y, uint8 &dir) const;
	// End of the PROGRAM 8 ending: back to the game, the script resumes.
	void closeWinGame();
	uint8 getGameSpeed() const override;
	// Leave the PROGRAM 0 party menu and resume the waiting script.
	void closePartyMenuService();
	// Class mask of the training hall the party is in (0 = no training).
	uint8 trainingHallClasses() const;
	bool isTrainingFree() const { return _trainingFree; }
	// GDVars.monsterPics / portraitsOn (Camp Alter > Pics). Kept outside
	// VM memory and copied into zone0 settings when saving.
	bool monsterPicsOn() const { return _monsterPics; }
	bool portraitsOn() const { return _portraitsOn; }
	void setMonsterPics(bool on) { _monsterPics = on; }
	void setPortraitsOn(bool on) { _portraitsOn = on; }
	// Legacy DOS import/export path: reads/writes the original-format
	// SAVGAM%c.DAT plus per-character .SAV/.ITM/.SPC companions. This is a
	// separate path from the native ScummVM save (see
	// Engine::kNativeSaveImplemented).
	virtual bool saveGameSlotX86(char slotLetter, Common::String &errorMessage) = 0;
	/**
	 * Write the current game as an original save of another version (DOS or
	 * Amiga), into that version's save directory under the game path.
	 */
	virtual bool saveGameSlotAs(char slotLetter, Common::Platform platform,
		Common::Path &savePath, Common::String &errorMessage) = 0;
	virtual bool loadGameSlotX86(char slotLetter, Common::String &errorMessage) = 0;
	/** Whether a save slot holds an original save, and its file name. */
	virtual bool isSaveSlotUsed(char slotLetter) const = 0;
	virtual Common::String saveFileName(char slotLetter) const = 0;

	/** The text file that lists the roster characters. */
	virtual Common::String rosterListFile() const = 0;
	/**
	 * Load a roster character with its items and effects. Returns nullptr and
	 * sets errorMessage when a file is missing or damaged.
	 */
	virtual Data::ADnDCharacter *loadRosterCharacter(const Common::Path &savePath,
		const Common::String &base, Common::String &errorMessage) = 0;
	/** Write a new character's files and list it in the roster. */
	virtual bool saveNewCharacter(Data::ADnDCharacter *character,
		const Common::Path &savePath) = 0;
	/** Whether the roster has a file for a character of this name. */
	virtual bool rosterCharacterExists(const Common::String &name) const {
		(void)name;
		return false;
	}
	/** Delete the roster files of a character that left for good. */
	virtual void removeRosterCharacter(const Common::String &name) {
		(void)name;
	}

	/**
	 * The roster characters in dir, when the game finds them itself; false
	 * to read the names from rosterListFile().
	 */
	virtual bool listRoster(const Common::Path &dir,
			Common::StringArray &names) const {
		(void)dir;
		(void)names;
		return false;
	}

	/** A new character sheet dialog of the game. The caller owns it. */
	virtual Views::Dialogs::CharacterProfile *createCharacterProfile(
			const Common::String &name) const;

	/**
	 * Draw the 3D view's background (View3D.DrawBackdrop) into the viewport,
	 * for the party facing dir (0-3). The cached color bands by default.
	 */
	virtual void drawViewBackdrop(Surface &s, uint8 dir);

	/**
	 * Create the dialog of a service (Dialogs::ShopType); nullptr for one
	 * the game doesn't have.
	 */
	virtual Views::Dialogs::ShopBaseDialog *createServiceDialog(uint8 shopType) const;
	/** The PIC blocks shown in camp and with the loot menu. */
	virtual uint8 campPictureId() const { return 29; }
	virtual uint8 lootPictureId() const { return 1; }
	/** Whether PICTURE shows this block as a BIGPIC over view and party. */
	virtual bool isBigPicture(uint8 picId) const {
		(void)picId;
		return false;
	}
	/** Change what the status line shows: position and direction (0-7). */
	virtual void adjustStatusLine(int &x, int &y, uint8 &dir, bool &hideCoords) const {
		(void)x; (void)y; (void)dir; (void)hideCoords;
	}
	/** Whether the Area command shows the map here. */
	virtual bool areaMapAvailable() const;
	/** The camp's Alter menu sets a difficulty ("camp.levels") instead of Pics. */
	virtual bool hasDifficultyLevels() const { return false; }
	virtual uint8 difficultyLevel() const { return 0; }
	virtual void setDifficultyLevel(uint8 level) { (void)level; }
	/** LOAD MONSTER: change the creature before its copies are made. */
	virtual void adjustLoadedMonster(Data::ADnDCharacter &monster) const {
		(void)monster;
	}
	/**
	 * After a fight: set how the spoils are divided, and what the script
	 * asked for. roster holds the characters behind input.combatants.
	 */
	virtual void preparePostCombat(PostCombatInput &input,
			const Common::Array<Data::PlayerCharacter *> &roster) const {
		(void)input;
		(void)roster;
	}
	/** The rewards are given; the foes are still there. */
	virtual void finishPostCombat(const PostCombatResult &result) {
		(void)result;
	}
	/** Whether a beaten party whose members are only down goes on. */
	virtual bool fallenPartyRecovers() const { return false; }
	/**
	 * The player has read that the party is dead: go back to the party menu.
	 * False when the game has no way back.
	 */
	virtual bool leaveDefeatedGame() { return false; }
	/** The view a running game returns to (GS_START_MENU). */
	virtual const char *startMenuView() const { return "Title"; }
	/** TREASURE: roll one random item. */
	virtual Data::Items::CharacterItem rollTreasureItem(
		Data::Items::IItemRollSource &source) const;
	/** Whether the game runs this party menu command (by its key) yet. */
	virtual bool partyCommandAvailable(char command) const {
		(void)command;
		return true;
	}

	/** Draw the overland map of a wilderness map type around a position. */
	virtual void drawOverland(Surface &s, uint8 mapType, const TilePos &pos) {
		(void)s;
		(void)mapType;
		(void)pos;
	}

	/** The ECL block of the running script (the map the party is on). */
	uint8 currentEclId();

	/** Load the script a new game, or one saved at the party menu, begins with. */
	void loadStartScript();

	/**
	 * The script GameLoop starts from the saved script id; a game may also
	 * pick its data disk here. The saved id by default.
	 */
	virtual uint8 startScriptId(uint8 savedId) { return savedId; }

	/**
	 * Store the running script as the saved script id once its on-load
	 * entry is done, when the game keeps the previous one until then.
	 */
	void commitCurrentScriptId();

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

	void setLegacyMenuStatus(uint8 status);
	bool getDebugWallSetState(int slot, DebugWallSetState &state) const;
	bool queueInGameCommand(Views::InGameView::InGameCommand cmd);

	/**
	 * Write cardinal direction to VM memory and trigger viewport redraw.
	 * Called by InGameView on turn keys (4/6/2) without dispatching ONMOVE.
	 */
	void syncViewDirection(uint8 cardinal) override;

	/**
	 * Execute ECL bytecode from an absolute script VM address.
	 * Returns VM_YIELD when an async syscall suspends the VM.
	 */
	VmResult executeEclAtScriptAddress(uint16 scriptPc,
			uint32 maxSteps = 1000000);
	/**
	 * Run the shared camp/spell-book rest operation to completion.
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
	 * Host-owned PROGRAM service entry.
	 *
	 * The PROGRAM opcode (0x38) evaluates its id and the host
	 * (ClassicEngineHost::executeProgram) restores any temporary LOAD
	 * CHARACTER selection, then routes here so the game-specific service runs
	 * where the ECL VM / lifecycle signals (eclReady, suspended, shouldQuit)
	 * live and ecl/ stays game-free.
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
	bool isRuntimeSuspended() const override {
		return _legacySharedState.boolSuspendFlag;
	}

protected:
	bool _monsterPics = true;
	bool _portraitsOn = true;
	// Set once the game is won: training is free (not saved, as the original).
	bool _trainingFree = false;
	Gfx::IconManager *_iconManager = nullptr;
	Views::SharedViews *_sharedViews = nullptr;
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

	Common::ScopedPtr<ECL::EclVM>              _eclVm;
	Common::ScopedPtr<ClassicEngineHost> _eclHost;
	Common::ScopedPtr<ClassicRuntimeExchange> _runtimeExchange;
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
	// The map menu waits for the script that the first one switched to.
	bool                                       _mapMenuPending = false;
	// ONREST yielded on Encamp; open camp once it completes.
	bool                                       _campEntryPending = false;
	// A dungeon step waits for its yielded ONMOVE: where it goes, and what
	// the step had before ONMOVE ran.
	struct DungeonMoveState {
		bool pending = false;
		uint8 destX = 0;
		uint8 destY = 0;
		uint8 cardinal = 0;
		uint8 previousX = 0;
		uint8 previousY = 0;
		Data::PlayerCharacter *selection = nullptr;
	};
	DungeonMoveState _dungeonMove;
	// An overland step waits for its yielded ONMOVE.
	bool                                       _travelPending = false;

	LegacySharedRuntimeState _legacySharedState;

	/**
	 * Authoritative location TYPE owner.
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
	// The first script's on-load entry is done: play starts, or the script
	// it switched to.
	void finishFirstScript();
	void showMapMenu();
	void applyLocationContext(const ::Goldbox::RuntimeMapSnapshot &snapshot,
			GameState dungeonState);
	// Runs NewEclDone after NEWECL; returns false when a script yielded.
	bool runNewEclDone();
	void refreshLegacySharedRuntimeState();
	VmResult runEclEntryPoint(ECL::EclRuntimeFieldId entryField,
			uint32 maxSteps = 1000000);
	void dispatchPlayerCommand();
	// The dungeon step after ONMOVE: commit, time, door, ONSEARCH.
	void finishDungeonMove();
	// EclVm.EnterCamp tail after ONREST: open CampMainMenu.
	void enterCampAfterOnRest();
	// EclVm.EnterCamp tail after CampMainMenu: map view, ONRESTINTR if the
	// rest was interrupted, then back to MapMainMenu.
	void leaveCamp(bool interrupted);

	// Restore the selection saved at the command loop
	// boundary, but ONLY when that character is still in the party (stable-id
	// style check) so a member removed mid-command is not stale-restored.
	void restoreSelectionIfPresent(
			Data::PlayerCharacter *savedSelection);

	// -------------------------------------------------------------------
	// What each game supplies
	// -------------------------------------------------------------------

	/**
	 * Create the game's own views; the shared ones follow. The start view is
	 * named "Title".
	 */
	virtual void createViews() = 0;
	/** Write the state of a new game into VM memory. */
	virtual void initGameDefaults() = 0;
	/** The part of initGameDefaults() that puts the engine at the start menu. */
	void resetToStartMenu();
	/** The party entered another place; _location is up to date. */
	virtual void onLocationChanged() {}
	/** PROGRAM 8: whether the game has an ending view, and showing it. */
	virtual bool hasEnding() const { return false; }
	virtual void showEnding() {}
	/** Overland step: remember it, before the step script runs. */
	virtual void beginTravelStep(Data::PlayerCharacter *selection) { (void)selection; }
	/** Overland step: finish it after the step script, if _travelPending. */
	virtual void finishTravelStep() {}

	bool initializeRuntimeSystems() override;
	void onGameStateEnter(GameState prev, GameState next) override;
	bool tick() override;

	/**
	 * A saved game waits at the party menu; its script starts without
	 * clearing the script flags.
	 */
	bool _resumeSavedGame = false;

private:
	RestOperation _restOp;
};

extern ClassicEngine *g_engine;

} // namespace Classic

} // namespace Goldbox

#endif // GOLDBOX_CLASSIC_CLASSIC_ENGINE_H
