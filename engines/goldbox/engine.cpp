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

#include "goldbox/engine.h"
#include "goldbox/data/effects/effect_handler_base.h"
#include "goldbox/spells/spell_casting.h"
#include "goldbox/runtime/treasure_pool.h"
#include "goldbox/combat/combat_session.h"
#include "goldbox/console.h"
#include "common/config-manager.h"
#include "common/gui_options.h"
#include "common/debug-channels.h"
#include "common/events.h"
#include "common/path.h"
#include "engines/util.h"
#include "graphics/cursorman.h"
#include "graphics/palette.h"
#include "graphics/wincursor.h"
#include "goldbox/data/format/dax_format.h"
#include "goldbox/gfx/backend/gfx_backend.h"
#include "goldbox/gfx/dax_tile.h"
#include "goldbox/gfx/mouse_pointer.h"
#include "goldbox/data/daxblock.h"
#include "goldbox/data/rules/rules.h"
#include "goldbox/game_profile.h"
#include "goldbox/sound/sound_driver.h"
#include "goldbox/sound/amiga_music.h"
#include "goldbox/sound/amiga_sfx.h"

namespace Goldbox {

Engine *g_engine;
Data::Items::Storage Engine::gItemProps;

Engine::Engine(OSystem *syst, const GoldboxGameDescription *gameDesc) : ::Engine(syst),
	_gameDescription(gameDesc), _randomSource("Goldbox"),
	_daxManager(gameDesc->desc.platform),
	_soundDriver(nullptr), _soundMode(kSoundTandy), _gameText(this) {
	g_engine = this;
	_treasurePool = new Runtime::TreasurePool();
	_gfx = Gfx::GfxBackend::create(gameDesc->desc.platform);
	// Before any game object sizes itself from the cell size.
	Shared::Gfx::g_cellSize = _gfx->cellSize();
}

Engine::~Engine() {
	delete _treasurePool;
	delete _effectHandler;
	delete _spellCasting;
	delete _soundDriver;
	_mixer->stopHandle(_amigaMusicHandle);
	_mixer->stopHandle(_amigaSfxHandle);
	delete _amigaMusic;
	delete _amigaSfx;
	delete _fixedTileCacheSlot0;
	delete _font;
	delete _gfx;
	_daxManager.clear();
	for (Common::List<Data::PlayerCharacter *>::iterator it = _party.begin(); it != _party.end(); ++it)
		delete *it;
	_party.clear();
}

void Engine::setProfile(GameProfile *profile) {
	_profile = profile;
	Data::Rules::setRulesProvider(&profile->rules());
}

Combat::CombatContext *Engine::getCombatContext() {
	return Combat::g_combatSession ? Combat::g_combatSession->getContext() : nullptr;
}

const Combat::CombatContext *Engine::getCombatContext() const {
	return Combat::g_combatSession ? Combat::g_combatSession->getContext() : nullptr;
}

Runtime::TreasurePool &Engine::getTreasurePool() { return *_treasurePool; }
const Runtime::TreasurePool &Engine::getTreasurePool() const { return *_treasurePool; }

const char *Engine::soundVersionDataFile(const Common::String &version,
		bool *versionRecognized) {
	if (version == "1.0") {
		if (versionRecognized)
			*versionRecognized = true;
		return "poolrad10sound.dat";
	}
	// "1.3", empty (default) and any other value fall back to v1.3 data,
	// which Curse and Silver Blades share.
	if (versionRecognized)
		*versionRecognized = version.empty() || version == "1.3";
	return "goldbox_dos_sound.dat";
}

void Engine::setup() {
	// Read sound mode from config: "tandy" (default), "speaker", or "off"
	Common::String modeStr = ConfMan.get("sound_mode");
	if (modeStr.equalsIgnoreCase("off")) {
		_soundMode = kSoundOff;
	} else if (modeStr.equalsIgnoreCase("speaker")) {
		_soundMode = kSoundPCSpeaker;
	} else {
		if (!modeStr.empty() && !modeStr.equalsIgnoreCase("tandy"))
			warning("Goldbox: invalid sound_mode '%s'; using Tandy",
				modeStr.c_str());
		_soundMode = kSoundTandy;
	}

	// Initialize sound driver (unless sound is off). The Tandy and PC
	// speaker sound data belong to the DOS version;
	// the Amiga and PC-98 versions have their own sound hardware.
	if (_soundMode != kSoundOff && getPlatform() == Common::kPlatformDOS) {
		const Common::String version = ConfMan.get("sound_version");
		bool versionRecognized = true;
		const char *dataFile = soundVersionDataFile(version, &versionRecognized);
		if (!versionRecognized)
			warning("Goldbox: invalid sound_version '%s'; using v1.3",
				version.c_str());
		_soundDriver = new GoldboxSoundDriver(_mixer, _soundMode);
		const bool v10 = Common::String(dataFile) == soundVersionDataFile("1.0");
		// "sound_autostop" false: play v1.3 sounds in full (no 1/10 s cut)
		const bool autoStop = !ConfMan.hasKey("sound_autostop") ||
			ConfMan.getBool("sound_autostop");
		if (_soundDriver->init(Common::Path(dataFile), v10, autoStop)) {
			syncSoundSettings();
			_soundDriver->setup(100);
		} else {
			warning("Goldbox: could not initialize sound using %s", dataFile);
			delete _soundDriver;
			_soundDriver = nullptr;
		}
	}

	// The Amiga version: music and sound effects of poolradamigasound.dat
	// (devtools/create_goldbox/poolrad/create_amiga_sound.py), one Paula
	// stream each so that the music and effect volumes apply.
	if (_soundMode != kSoundOff && getPlatform() == Common::kPlatformAmiga) {
		const Common::Path dat("poolradamigasound.dat");
		_amigaMusic = new AmigaMusic();
		if (_amigaMusic->load(dat)) {
			_mixer->playStream(Audio::Mixer::kMusicSoundType, &_amigaMusicHandle,
				_amigaMusic, -1, Audio::Mixer::kMaxChannelVolume, 0,
				DisposeAfterUse::NO);
		} else {
			delete _amigaMusic;
			_amigaMusic = nullptr;
		}
		_amigaSfx = new AmigaSfx();
		if (_amigaSfx->load(dat)) {
			_mixer->playStream(Audio::Mixer::kSFXSoundType, &_amigaSfxHandle,
				_amigaSfx, -1, Audio::Mixer::kMaxChannelVolume, 0,
				DisposeAfterUse::NO);
		} else {
			delete _amigaSfx;
			_amigaSfx = nullptr;
		}
	}

	if (!initializeGameData())
		return;

	if (!loadGameAssets())
		return;
	initMouseCursors();

	if (!initializeRuntimeSystems())
		return;
}

void Engine::initFixedTileCacheSlots(uint8 symbolsBlockId,
		uint8 slot0BlockId, uint16 lastSymbolId) {
	Data::DaxBlockPtr symbolsBlock = loadDax(Data::DaxFamily::k8x8d, symbolsBlockId);
	if (!symbolsBlock)
		error("Failed to load symbols block %u from 8x8d container",
			(unsigned)symbolsBlockId);

	Data::DaxBlock8x8D *symbols8x8 =
		dynamic_cast<Data::DaxBlock8x8D *>(symbolsBlock.get());
	if (!symbols8x8)
		error("8x8d block %u has unexpected type",
			(unsigned)symbolsBlockId);

	_tileCache.setLastSymbolId(lastSymbolId);
	_tileCache.setSlot(4, new Gfx::DaxTile(symbols8x8));

	Data::DaxBlockPtr slot0Block = loadDax(Data::DaxFamily::k8x8d, slot0BlockId);
	if (!slot0Block)
		error("Failed to load fixed tile cache block %u from 8x8d container",
			(unsigned)slot0BlockId);

	Data::DaxBlock8x8D *slot08x8 =
		dynamic_cast<Data::DaxBlock8x8D *>(slot0Block.get());
	if (!slot08x8)
		error("8x8d block %u has unexpected type",
			(unsigned)slot0BlockId);

	delete _fixedTileCacheSlot0;
	_fixedTileCacheSlot0 = new Gfx::DaxTile(slot08x8);
	_tileCache.setSlot(0, _fixedTileCacheSlot0);
}

void Engine::initMouseCursors() {
	_cursors.clear();
	if (!isMouseEnabled())
		return;

	const Gfx::PointerSet *pointers = mousePointers();
	uint8 indices[3];
	if (!pointers || !getGfx().pointerColors(pointers->colors, indices)) {
		// No game pointers: ScummVM's own arrow, without shape changes.
		Graphics::Cursor *cursor = Graphics::makeDefaultWinCursor();
		CursorMan.replaceCursor(cursor);
		delete cursor;
		return;
	}

	// The pointers are lores sprites: twice the size on the PC-98's
	// double-resolution screen.
	const int scale = getGfx().cellSize() / 8;
	_cursors.resize(Gfx::kPointerCount);
	for (int i = 0; i < Gfx::kPointerCount; ++i) {
		Graphics::ManagedSurface pointer;
		Gfx::decodePointer(pointers->pointers[i], 0, indices, pointer);
		if (scale <= 1) {
			_cursors[i]._image.copyFrom(pointer);
			continue;
		}
		Graphics::ManagedSurface &image = _cursors[i]._image;
		image.create(pointer.w * scale, pointer.h * scale, pointer.format);
		for (int y = 0; y < image.h; ++y) {
			for (int x = 0; x < image.w; ++x)
				image.setPixel(x, y, pointer.getPixel(x / scale, y / scale));
		}
	}
	setCursor(Gfx::kPointerDefault);
}

uint32 Engine::getFeatures() const {
	return _gameDescription->desc.flags;
}

Common::String Engine::getGameId() const {
	return _gameDescription->desc.gameId;
}

Common::Platform Engine::getPlatform() const {
	return _gameDescription->desc.platform;
}

Common::String Engine::getString(const Common::String &key) const {
    if (!_strings.contains(key)) {
        warning("Strings: missing key '%s'", key.c_str());
        return Common::String();
    }
    return _strings.getVal(key);
}

Common::Path Engine::resolveGameDataPath() const {
	Common::Path gamePath = ConfMan.getPath("path");
	if (gamePath.empty())
		gamePath = ConfMan.getPath("currentpath");

	return gamePath;
}

Common::Path Engine::resolveSavePath() const {
	Common::Path gamePath = resolveGameDataPath();
	if (!gamePath.empty())
		gamePath.joinInPlace(_daxManager.getFormat().saveFileLayout().directory);
	if (!gamePath.empty())
		return gamePath;

	// Fallback only when currentpath is unavailable.
	return ConfMan.getPath("savepath");
}

void Engine::setGameState(GameState state, bool reenter) {
	GameState prev = _gameState;
	if (prev == state && !reenter)
		return;

	debug(2, "Engine::setGameState prev=%d next=%d", (int)prev, (int)state);
	_gameState = state;
	if (g_events) {
		g_events->postEclStateMessage(EclVmMessage::ST_GAME_STATE,
			static_cast<uint16>(state), EclVmMessage::VT_UINT8);
	}
	onGameStateEnter(prev, state);
}

Common::Error Engine::run() {
	_gfx->initScreen();
	// The Amiga original has a mouse; the DOS and PC-98 games offer it as
	// an option.
	setMouseEnabled(_gfx->hasMouse()
		|| (checkGameGUIOption(GAMEOPTION_MOUSE, ConfMan.get("guioptions"))
			&& ConfMan.getBool("mouse")));

	// Set the engine's debugger console
	setDebugger(getConsole());

	runGame();

	return Common::kNoError;
}

Common::List<Data::PlayerCharacter *> &Engine::getParty() {
    return _party;
}

Common::Error Engine::syncGame(Common::Serializer &s) {
	// Route to the game-specific native serializer via the
	// virtual seam. Game engines (PoolradEngine) override syncGameState() to
	// drive their real versioned schema; the base default returns a clear
	// error so games without a native serializer (e.g. Curse) fail honestly
	// instead of silently accepting a dummy payload.
	//
	// This is distinct from the separate, working legacy DOS import/export
	// path (PoolradEngine::saveGameSlotX86 / loadGameSlotX86).
	return syncGameState(s);
}

Common::Error Engine::syncGameState(Common::Serializer &s) {
	// Base default: no native serializer for this game. Reject rather than
	// write/accept a placeholder payload. Flipping the whole engine family on
	// is the single kNativeSaveImplemented switch (engine.h); the per-game
	// serializer is wired through this override.
	return Common::Error(Common::kWritingFailed,
		"Goldbox: native save is not implemented for this game");
}

void Engine::playMusic(int song) {
	if (!_amigaMusic)
		return;
	if (_amigaSfx)
		_amigaSfx->stopEffects();
	_amigaMusic->playSong(_soundEnabled ? song : 0);
}

void Engine::soundPlay(uint8 soundIndex) {
	if (_amigaSfx) {
		// SoundCommand: the effect comes from the Amiga's sound id table,
		// and starting an effect stops the music. 0 is silence.
		if (soundIndex == 0 || !_soundEnabled) {
			_amigaSfx->stopEffects();
			return;
		}
		if (_amigaMusic)
			_amigaMusic->playSong(0);
		_amigaSfx->playSound(soundIndex);
		return;
	}
	if (_soundMode == kSoundOff || !_soundDriver || !_soundEnabled)
		return;

	// ARRAY_SOUND_MAP = { 0xFF, 0, 1, 2, ... }
	_soundDriver->play(soundIndex == 0 ? 0xFF : soundIndex - 1);
}

void Engine::playSfxFor(SoundEffect sfx, uint32 ms) {
	if (_amigaSfx) {
		// Amiga effects have their own length.
		soundPlay(static_cast<uint8>(sfx));
		return;
	}
	if (_soundMode == kSoundOff || !_soundDriver || !_soundEnabled)
		return;
	if (sfx == kSfxStop) {
		soundPlay(kSfxStop);
		return;
	}
	_soundDriver->play(static_cast<uint8>(sfx) - 1, ms);
}

void Engine::syncSoundSettings() {
	::Engine::syncSoundSettings();
	if (_soundDriver)
		_soundDriver->setTempo(ConfMan.hasKey("sound_tempo") ?
			ConfMan.getInt("sound_tempo") : kDefaultSoundTempo);
}

void Engine::soundSetup(uint16 flag) {
	if (_soundDriver)
		_soundDriver->setup(flag);
}

void Engine::beginSoundSustain() {
	if (_soundSustainDepth++ == 0)
		soundSetup(0);
}

void Engine::endSoundSustain() {
	if (_soundSustainDepth > 0 && --_soundSustainDepth == 0)
		soundSetup(kSoundAutoStop);
}

void Engine::toggleSound() {
	if (_soundEnabled) {
		soundPlay(kSfxStop);
		if (_amigaMusic)
			_amigaMusic->playSong(0);
		_soundEnabled = false;
	} else {
		_soundEnabled = true;
		if (_soundDriver)
			_soundDriver->resume();
		else
			soundPlay(kSfxStop);
	}
}

void Engine::playV10TandyMusic(SoundEffect tune) {
	// v1.0: if (BYTE_SOUND_MODE == SC_TANDY_SOUND) SOUND_Play(tune)
	if (_soundDriver && _soundDriver->isV10() && _soundMode == kSoundTandy)
		soundPlay(static_cast<uint8>(tune));
}

void Engine::stopV10Music() {
	if (_soundDriver && _soundDriver->isV10())
		soundPlay(1);
}

} // End of namespace Goldbox
