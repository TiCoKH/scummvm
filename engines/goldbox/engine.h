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

#ifndef GOLDBOX_ENGINE_H
#define GOLDBOX_ENGINE_H

#include "audio/mixer.h"
#include "common/system.h"
#include "common/error.h"
#include "common/list.h"
#include "common/random.h"
#include "common/serializer.h"
#include "common/translation.h"
#include "graphics/font.h"
#include "engines/engine.h"
#include "engines/savestate.h"

#include "goldbox/core/global.h"
#include "goldbox/detection.h"
#include "goldbox/events.h"
#include "goldbox/sound/sound_driver.h"
#include "goldbox/sound/sound_effects.h"
#include "goldbox/data/player_character.h"
#include "goldbox/data/strings_data.h"
#include "goldbox/data/items/base_items.h"
#include "goldbox/data/daxfilemanager.h"
#include "goldbox/gfx/walldef_surface_builder.h"
#include "goldbox/gfx/viewport_background.h"
#include "goldbox/gfx/area_map_cache.h"
#include "goldbox/gfx/encounter_sprite_cache.h"
#include "goldbox/gfx/picture_display_cache.h"
#include "goldbox/gfx/game_text.h"
#include "goldbox/runtime/runtime_geo.h"

namespace Goldbox {

struct GoldboxGameDescription;
class RuntimeExchange;
namespace Runtime { class TreasurePool; }
namespace Data { namespace Effects { class EffectHandlerBase; } }
namespace Spells { class SpellCastingService; }
namespace Combat { struct CombatContext; }
namespace Gfx { class GfxBackend; class IconManager; }
struct RuntimeMapSnapshot;
class AmigaMusic;
class AmigaSfx;
class GameProfile;

class Engine : public ::Engine, public Events {
private:
	const GoldboxGameDescription *_gameDescription;
	Common::RandomSource _randomSource;
	GameState _gameState = GS_START_MENU;

	GoldboxSoundDriver *_soundDriver;  ///< PC Speaker / Tandy sound driver
	AmigaMusic *_amigaMusic = nullptr; ///< Amiga music (Wally Beben player)
	AmigaSfx *_amigaSfx = nullptr;     ///< Amiga sound effects
	Audio::SoundHandle _amigaMusicHandle;
	Audio::SoundHandle _amigaSfxHandle;
	SoundMode _soundMode;              ///< Current sound mode from config
	bool _soundEnabled = true;         ///< Cleared by Ctrl-S
	int _soundSustainDepth = 0;
	uint16 _eclSoundEffect = 0;
	GameProfile *_profile = nullptr; ///< Owned by the game's engine
protected:
	Data::DaxFileManager _daxManager;
	RuntimeGeoBlock _runtimeGeo;
	Runtime::TreasurePool            *_treasurePool;
	Data::Effects::EffectHandlerBase *_effectHandler = nullptr;
	Spells::SpellCastingService      *_spellCasting  = nullptr;
	Gfx::ViewportBackground _viewportBg;
	Gfx::AreaMapCache _areaMapCache;
	Gfx::EncounterSpriteCache _encounterSpriteCache;
	Gfx::PictureDisplayCache _pictureDisplayCache;
	Gfx::GfxBackend *_gfx = nullptr; ///< Platform screen, palette, font and artwork
	/** Set the game's profile and install its rules; from the constructor. */
	void setProfile(GameProfile *profile);

	// Engine APIs
	Common::Error run() override;
	void setup() override;
	virtual GUI::Debugger *getConsole() = 0;

	/**
	 * Initialization template hooks called by Engine::setup().
	 * Derived engines override these to organize startup logic by purpose.
	 */
	virtual bool initializeGameData() {
		return true;
	}
	virtual bool loadGameAssets() {
		return true;
	}
	virtual bool initializeRuntimeSystems() {
		return true;
	}

	/**
	 * Returns true if the game should quit
	 */
	bool shouldQuit() const override {
		return ::Engine::shouldQuit();
	}

public:
	Graphics::Font * _font = nullptr;
	GameText _gameText;
	Gfx::WalldefSlotCache _walldefSlotCache;
	Gfx::Tile8x8Cache _tileCache;
	Gfx::DaxTile *_fixedTileCacheSlot0 = nullptr;
	Data::StringsData _strings;
	Common::List<Data::PlayerCharacter *> _party;
	Data::PlayerCharacter * _selectedCharacter = nullptr;
	Data::PlayerCharacter * _targetCharacter = nullptr;
	Data::PlayerCharacter * _nextCharacter = nullptr;
	uint _textDelay = 3; // 1-5 range (1=fastest, 5=slowest), maps to original BYTE_DELAY
	static Goldbox::Data::Items::Storage gItemProps;

	// Mirrors IN_SPELL_PROCESS: set true while a spell or effect-triggered
	// action is being resolved, to suppress re-entrant EFFECT_add calls.
	bool _inSpellProcess = false;

	uint8 _skyColor = 0;
	uint8 _skylineColor = 0;
	uint8 _horizonColor = 0;
	uint8 _floorColor = 0;

	bool isInSpellProcess() const { return _inSpellProcess; }
	void setInSpellProcess(bool active) { _inSpellProcess = active; }

	/**
	 * Play a sound by ARRAY_SOUND_MAP index, like the original
	 * SOUND_Play(ARRAY_SOUND_MAP[index]):
	 *   0  = silence
	 *   1  = sound off (mute)
	 *   2  = sound on (unmute)
	 *   3+ = play sound table entry (index - 2)
	 */
	void soundPlay(uint8 soundIndex);

	/**
	 * SOUND_Setup: 0 starts continuous playback (sounds keep playing
	 * until the next non-zero setup); non-zero selects short blip mode.
	 */
	void soundSetup(uint16 flag);

	/**
	 * PlayMusic: start a song (1-6) or stop the music (0). Only the Amiga
	 * version has music; like the original, it stops the sound effects.
	 */
	void playMusic(int song);

	/** Play a sound effect from the original soundIds table. */
	void playSfx(SoundEffect sfx) { soundPlay(static_cast<uint8>(sfx)); }

	/**
	 * Play a v1.0 Tandy tune (title, combat start). Does nothing with the
	 * v1.3 sound data or the PC speaker, like the originals.
	 */
	void playV10TandyMusic(SoundEffect tune);

	/**
	 * v1.0 SOUND_Play(ARRAY_SOUND_MAP[1]) stop around the title; v1.3 has
	 * no sound calls there.
	 */
	void stopV10Music();

	/**
	 * Play a sound that runs for ms before auto-stop cuts it, like a
	 * SoundSetAutoStop(0) bracket around a pause that cannot block here.
	 */
	void playSfxFor(SoundEffect sfx, uint32 ms);

	/**
	 * Let sounds run to completion instead of being cut by auto-stop, like
	 * the original SoundSetAutoStop(0) ... SoundSetAutoStop(10) brackets
	 * around animations. Calls nest; use SoundSustain where possible.
	 */
	void beginSoundSustain();
	void endSoundSustain();

	/** Applies the "sound_tempo" setting as well. */
	void syncSoundSettings() override;

	/** Ctrl-S: silence and disable sound, or re-enable it. */
	void toggleSound();
	bool isSoundEnabled() const { return _soundEnabled; }

	/** ECL sndEffect ($3DE), read by the $BA03 sound call. */
	void setEclSoundEffect(uint16 value) { _eclSoundEffect = value; }
	uint16 getEclSoundEffect() const { return _eclSoundEffect; }

	/**
	 * Selects the sound data file for a given "sound_version" config value:
	 * "1.0" -> "poolrad10sound.dat"; "1.3", empty (default) and any other
	 * string -> "poolrad13sound.dat". When @p versionRecognized is non-null
	 * it is set false for an unrecognized (non-empty, non-"1.0"/"1.3") value
	 * so the caller can warn. Pure helper used by setup(); no engine state is
	 * touched.
	 */
	static const char *soundVersionDataFile(const Common::String &version,
			bool *versionRecognized = nullptr);

	/**
	 * Returns the current sound mode.
	 */
	SoundMode getSoundMode() const { return _soundMode; }

	/**
	 * Gets the current game state.
	 */
	GameState getGameState() const { return _gameState; }

	/**
	 * Sets the current game state and triggers state-enter hook.
	 * With @p reenter the hook also runs when the state is unchanged.
	 */
	void setGameState(GameState state, bool reenter = false);

	/**
	 * Hook called on every game state transition.
	 * Default implementation does nothing; engines override to route screens.
	 */
	virtual void onGameStateEnter(GameState prev, GameState next) {}

	void setColors(uint8 sky, uint8 skyline, uint8 horizon, uint8 floor) {
		_skyColor = sky;
		_skylineColor = skyline;
		_horizonColor = horizon;
		_floorColor = floor;
		_viewportBg.set3DViewportColors(sky, skyline, horizon, floor);
	}

	const Gfx::ViewportBackground &getViewportBackground() const {
		return _viewportBg;
	}

	Gfx::AreaMapCache &getAreaMapCache() { return _areaMapCache; }
	const Gfx::AreaMapCache &getAreaMapCache() const { return _areaMapCache; }

	Gfx::EncounterSpriteCache &getEncounterSpriteCache() { return _encounterSpriteCache; }
	const Gfx::EncounterSpriteCache &getEncounterSpriteCache() const { return _encounterSpriteCache; }

	Gfx::PictureDisplayCache &getPictureDisplayCache() { return _pictureDisplayCache; }
	const Gfx::PictureDisplayCache &getPictureDisplayCache() const { return _pictureDisplayCache; }

	/**
	 * Returns the currently selected character.
	 */
	Data::PlayerCharacter *getSelectedCharacter() const { return _selectedCharacter; }

	/**
	 * Sets the currently selected character.
	 */
	void setSelectedCharacter(Data::PlayerCharacter *character) { _selectedCharacter = character; }

	/**
	 * Returns the currently selected trade/combat target character.
	 */
	Data::PlayerCharacter *getTargetCharacter() const { return _targetCharacter; }

	/**
	 * Sets the currently selected trade/combat target character.
	 */
	void setTargetCharacter(Data::PlayerCharacter *character) { _targetCharacter = character; }

	/**
	 * Gets the text display delay (1-5 range).
	 * 1 = fastest (shortest display time)
	 * 5 = slowest (longest display time)
	 * Maps to original BYTE_DELAY: low value = fast, high value = slow
	 */
	uint getTextDelay() const { return _textDelay; }

	GameText &getGameText() { return _gameText; }
	const GameText &getGameText() const { return _gameText; }

	/**
	 * Sets the text display delay (1-5 range).
	 * Affects message display duration in PromptMessage and other text dialogs.
	 * Low value = fast display, High value = slow display.
	 */
	void setTextDelay(uint delay) {
		if (delay < 1) delay = 1;
		if (delay > 5) delay = 5;
		_textDelay = delay;
	}

	Engine(OSystem *syst, const GoldboxGameDescription *gameDesc);
	~Engine() override;

	uint32 getFeatures() const;

	/**
	 * Returns the game Id
	 */
	Common::String getGameId() const;

	/**
	 * Returns the platform
	 */
	Common::Platform getPlatform() const;
	Common::Language getLanguage() const { return _gameDescription->desc.language; }
	/** Platform graphics backend (screen, palette, font, artwork). */
	Gfx::GfxBackend &getGfx() const { return *_gfx; }

	/**
	 * Gets a random number
	 */
	uint32 getRandomNumber(uint maxNum) {
		return _randomSource.getRandomNumber(maxNum);
	}
	uint32 getRandomNumber(uint minVal, uint maxVal) {
		return _randomSource.getRandomNumberRng(minVal, maxVal);
	}
	Common::RandomSource &getRandomSource() {
		return _randomSource;
	}

	int rollDice(int number, int sides) {
		assert(number >= 0 && sides > 0);
		int total = 0;
		for (int i = 0; i < number; ++i) {
			total += getRandomNumber(sides - 1) + 1;
		}
		return total;
	}

	/**
	 * Retrieves a string from StringsData with a default value if the key is not found.
	 * @param key The key of the string to retrieve.
	 * @return The string associated with the key, or the default value if not found.
	 */
	Common::String getString(const Common::String &key) const;

	/**
	 * Resolves the active game data root folder for Goldbox content.
	 *
	 * Priority:
	 *   1) target path
	 *   2) currentpath
	 */
	Common::Path resolveGameDataPath() const;

	/**
	 * Resolves the legacy Goldbox save directory.
	 *
	 * Legacy game artifacts (.SAV/.CHA/.ITM/.SPC/.DAT/CHARLIST.TXT) are
	 * intentionally stored in the game data folder under "save".
	 */
	Common::Path resolveSavePath() const;

	// Native save/load is available. Saving is still refused in combat, rest,
	// modal and suspended contexts by canSaveGameStateCurrently().
	static const bool kNativeSaveImplemented = true;

	// Pure, headless-testable capability decision. Native save/load is only
	// allowed when the real serializer exists and the current context
	// (no modal, combat or rest) permits it.
	static bool nativeSaveAllowed(bool contextAllows = true) {
		return kNativeSaveImplemented && contextAllows;
	}

	bool hasFeature(EngineFeature f) const override {
		// Runtime save/load track kNativeSaveImplemented.
		// kSupportsReturnToLauncher is always honest.
		if (f == kSupportsReturnToLauncher)
			return true;
		if (f == kSupportsSavingDuringRuntime || f == kSupportsLoadingDuringRuntime)
			return kNativeSaveImplemented;
		return false;
	};

	bool canLoadGameStateCurrently(Common::U32String *msg = nullptr) override {
		// Loading is honest whenever native save is implemented.
		// Unlike saving, loading has no stable-boundary requirement: the load is
		// transactional (parse -> validate -> swap) so it is safe at startup and
		// at any point; a bad/truncated/wrong-profile/missing-resource save
		// surfaces a truthful error and leaves the current game intact. Startup
		// load routes through the same transactional loadGameStream path.
		if (!nativeSaveAllowed()) {
			if (msg)
				*msg = _("Loading is not supported in this engine.");
			return false;
		}
		return true;
	}
	bool canSaveGameStateCurrently(Common::U32String *msg = nullptr) override {
		// Base default: no live context predicate. Game engines that support
		// native save (Poolrad) OVERRIDE this to AND in a stable-boundary
		// predicate so saving is disabled in modal/combat/rest contexts
		// instead of being advertised.
		if (!nativeSaveAllowed()) {
			if (msg)
				*msg = _("Saving is not yet supported in this engine.");
			return false;
		}
		return true;
	}

	Common::List<Data::PlayerCharacter *> &getParty();

	/**
	 * DAX File Management - Accessors for all DAX containers
	 * These containers persist across the entire engine lifetime
	 * and are cleaned up only when the engine is destroyed.
	 */
	Data::DaxBlockContainer &getDax8x8d() { return _daxManager.get8x8d(); }
	Data::DaxBlockContainer &getDaxBacpac() { return _daxManager.getBacpac(); }
	Data::DaxBlockContainer &getDaxDungcom() { return _daxManager.getDungcom(); }
	Data::DaxBlockContainer &getDaxRandcom() { return _daxManager.getRandcom(); }
	Data::DaxBlockContainer &getDaxSqrpaci() { return _daxManager.getSqrpaci(); }
	Data::DaxBlockContainer &getDaxBody() { return _daxManager.getBody(); }
	Data::DaxBlockContainer &getDaxCBody() { return _daxManager.getCBody(); }
	Data::DaxBlockContainer &getDaxCHead() { return _daxManager.getCHead(); }
	Data::DaxBlockContainer &getDaxComSpr() { return _daxManager.getComSpr(); }
	Data::DaxBlockContainer &getDaxEcl() { return _daxManager.getEcl(); }
	Data::DaxBlockContainer &getDaxGeo() { return _daxManager.getGeo(); }
	Data::DaxBlockContainer &getDaxHead() { return _daxManager.getHead(); }
	Data::DaxBlockContainer &getDaxMonCha() { return _daxManager.getMonCha(); }
	Data::DaxBlockContainer &getDaxMonItm() { return _daxManager.getMonItm(); }
	Data::DaxBlockContainer &getDaxItem() { return _daxManager.getItem(); }
	Data::DaxBlockContainer &getDaxMonSpc() { return _daxManager.getMonSpc(); }
	Data::DaxBlockContainer &getDaxPic() { return _daxManager.getPic(); }
	Data::DaxBlockContainer &getDaxCPic() { return _daxManager.getCPic(); }
	Data::DaxBlockContainer &getDaxSprit() { return _daxManager.getSprit(); }
	Data::DaxBlockContainer &getDaxTitle() { return _daxManager.getTitle(); }
	Data::DaxBlockContainer &getDaxWalldef() { return _daxManager.getWalldef(); }
	Data::DaxBlockContainer &getDaxWildcom() { return _daxManager.getWildcom(); }

	// Const accessors
	const Data::DaxBlockContainer &getDax8x8d() const { return _daxManager.get8x8d(); }
	const Data::DaxBlockContainer &getDaxBacpac() const { return _daxManager.getBacpac(); }
	const Data::DaxBlockContainer &getDaxDungcom() const { return _daxManager.getDungcom(); }
	const Data::DaxBlockContainer &getDaxRandcom() const { return _daxManager.getRandcom(); }
	const Data::DaxBlockContainer &getDaxSqrpaci() const { return _daxManager.getSqrpaci(); }
	const Data::DaxBlockContainer &getDaxBody() const { return _daxManager.getBody(); }
	const Data::DaxBlockContainer &getDaxCBody() const { return _daxManager.getCBody(); }
	const Data::DaxBlockContainer &getDaxCHead() const { return _daxManager.getCHead(); }
	const Data::DaxBlockContainer &getDaxComSpr() const { return _daxManager.getComSpr(); }
	const Data::DaxBlockContainer &getDaxEcl() const { return _daxManager.getEcl(); }
	const Data::DaxBlockContainer &getDaxGeo() const { return _daxManager.getGeo(); }
	const Data::DaxBlockContainer &getDaxHead() const { return _daxManager.getHead(); }
	const Data::DaxBlockContainer &getDaxMonCha() const { return _daxManager.getMonCha(); }
	const Data::DaxBlockContainer &getDaxMonItm() const { return _daxManager.getMonItm(); }
	const Data::DaxBlockContainer &getDaxItem() const { return _daxManager.getItem(); }
	const Data::DaxBlockContainer &getDaxMonSpc() const { return _daxManager.getMonSpc(); }
	const Data::DaxBlockContainer &getDaxPic() const { return _daxManager.getPic(); }
	const Data::DaxBlockContainer &getDaxCPic() const { return _daxManager.getCPic(); }
	const Data::DaxBlockContainer &getDaxSprit() const { return _daxManager.getSprit(); }
	const Data::DaxBlockContainer &getDaxTitle() const { return _daxManager.getTitle(); }
	const Data::DaxBlockContainer &getDaxWalldef() const { return _daxManager.getWalldef(); }
	const Data::DaxBlockContainer &getDaxWildcom() const { return _daxManager.getWildcom(); }

	/**
	 * Direct access to the DaxFileManager for advanced operations
	 */
	Data::DaxFileManager &getDaxManager() { return _daxManager; }
	const Data::DaxFileManager &getDaxManager() const { return _daxManager; }

	Gfx::WalldefSlotCache &getWalldefSlotCache() { return _walldefSlotCache; }
	const Gfx::WalldefSlotCache &getWalldefSlotCache() const {
		return _walldefSlotCache;
	}

	/** The running game; only engines that set a profile have one. */
	GameProfile &profile() const {
		assert(_profile);
		return *_profile;
	}

	RuntimeGeoBlock &getRuntimeGeo() { return _runtimeGeo; }
	const RuntimeGeoBlock &getRuntimeGeo() const { return _runtimeGeo; }

	Runtime::TreasurePool &getTreasurePool();
	const Runtime::TreasurePool &getTreasurePool() const;

	Data::Effects::EffectHandlerBase *getEffectHandler() { return _effectHandler; }
	const Data::Effects::EffectHandlerBase *getEffectHandler() const { return _effectHandler; }

	Spells::SpellCastingService *getSpellCasting() { return _spellCasting; }
	const Spells::SpellCastingService *getSpellCasting() const { return _spellCasting; }

	/** Nullable - only valid during an active combat session. */
	Combat::CombatContext *getCombatContext();
	const Combat::CombatContext *getCombatContext() const;

	Gfx::Tile8x8Cache &getTileCache() { return _tileCache; }
	const Gfx::Tile8x8Cache &getTileCache() const { return _tileCache; }

	/**
	 * Load and bind the fixed 8x8 tile cache slots used by original Goldbox
	 * runtimes:
	 *   - symbolsBlockId -> slot 4
	 *   - slot0BlockId   -> slot 0
	 */
	void initFixedTileCacheSlots(uint8 symbolsBlockId = 202,
			uint8 slot0BlockId = 203);

	/**
	 * Uses a serializer to allow implementing savegame
	 * loading and saving using a single method
	 */
	Common::Error syncGame(Common::Serializer &s);

	/**
	 * Game-specific native serializer seam.
	 *
	 * syncGame() routes here so a game engine can drive its own versioned
	 * native schema (load+save in one pass via Serializer::isLoading()/
	 * isSaving()). The base default returns a clear error so an engine without
	 * a native serializer (e.g. Curse) fails honestly instead of accepting a
	 * placeholder payload. The base engine stays free of game-specific
	 * includes; the Poolrad override lives in the poolrad/ layer.
	 */
	virtual Common::Error syncGameState(Common::Serializer &s);

	Common::Error saveGameStream(Common::WriteStream *stream, bool isAutosave = false) override {
		Common::Serializer s(nullptr, stream);
		return syncGame(s);
	}
	Common::Error loadGameStream(Common::SeekableReadStream *stream) override {
		Common::Serializer s(stream, nullptr);
		return syncGame(s);
	}

	/**
	 * Runtime data exchange bridge used by game-specific engines.
	 * Base engine exposes a nullable hook so callers can use a generic
	 * contract without depending on a specific game implementation.
	 */
	virtual RuntimeExchange *getRuntimeExchange() {
		return nullptr;
	}

	virtual const RuntimeExchange *getRuntimeExchange() const {
		return nullptr;
	}

	// Runtime state VmInterface reads; game engines override these.
	virtual Gfx::IconManager *getIconManager() const { return nullptr; }
	virtual uint8 getGameSpeed() const { return 1; }
	virtual void syncViewDirection(uint8 cardinal) {}
	virtual bool isRuntimeSuspended() const { return false; }
	virtual bool captureRuntimeMapSnapshot(RuntimeMapSnapshot &snapshot) const {
		return false;
	}
};

extern Engine *g_engine;
#define SHOULD_QUIT ::Goldbox::g_engine->shouldQuit();

/** Scoped Engine::beginSoundSustain() / endSoundSustain(). */
class SoundSustain {
public:
	SoundSustain() {
		if (g_engine)
			g_engine->beginSoundSustain();
	}
	~SoundSustain() {
		if (g_engine)
			g_engine->endSoundSustain();
	}

private:
	SoundSustain(const SoundSustain &);
	SoundSustain &operator=(const SoundSustain &);
};

} // End of namespace Goldbox

#endif // GOLDBOX_ENGINE_H
