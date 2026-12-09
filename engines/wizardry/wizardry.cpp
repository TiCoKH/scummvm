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

#include "wizardry/wizardry.h"
#include "wizardry/detection.h"
#include "wizardry/console.h"
#include "wizardry/views/werdna_start.h"
#include "wizardry/views/maze/maze_view.h"
#include "wizardry/views/town/town_view.h"
#include "wizardry/views/views.h"
#include "common/scummsys.h"
#include "common/config-manager.h"
#include "common/debug-channels.h"
#include "common/events.h"
#include "common/savefile.h"
#include "common/system.h"
#include "engines/util.h"
#include "graphics/paletteman.h"

namespace Wizardry {

WizardryEngine *g_engine;

WizardryEngine::WizardryEngine(OSystem *syst, const WizardryGameDescription *gameDesc) : Engine(syst),
	_gameDescription(gameDesc), _randomSource("Wizardry") {
	g_engine = this;
}

WizardryEngine::~WizardryEngine() {
	delete _speaker;
	delete _reader;
}

void WizardryEngine::speakerCue(int cue) {
	// The IBM-PC driver's tone: timer divisor 533, about 2239 Hz. Its
	// lengths are busy loops: 0x2000 and 0x400 rounds for the long and
	// the short sound, 0x8000 between two short ones, here taken at the
	// speed of a 4.77 MHz PC.
	enum {
		kDivisor = 533,
		kLongUs = 29000,
		kShortUs = 4000,
		kGapUs = 117000
	};
	const float freq = 1193182.0f / kDivisor;

	if (!_speaker)
		return;

	switch (cue) {
	case kCueBeep:
		_speaker->playQueue(Audio::PCSpeaker::kWaveFormSquare, freq, kLongUs);
		break;
	case kCueStep:
		_speaker->playQueue(Audio::PCSpeaker::kWaveFormSquare, freq, kShortUs);
		break;
	case kCueWall:
		_speaker->playQueue(Audio::PCSpeaker::kWaveFormSquare, freq, kShortUs);
		_speaker->playQueue(Audio::PCSpeaker::kWaveFormSilence, 0, kGapUs);
		_speaker->playQueue(Audio::PCSpeaker::kWaveFormSquare, freq, kShortUs);
		break;
	default:
		break;
	}
}

uint32 WizardryEngine::getFeatures() const {
	return _gameDescription->desc.flags;
}

GameType WizardryEngine::getGameType() const {
	return (GameType)_gameDescription->game;
}

Common::Platform WizardryEngine::getPlatform() const {
	return _gameDescription->desc.platform;
}

const GfxSet &WizardryEngine::getGfxSet() const {
	assert(_profile && _reader);
	bool high = _reader->prefersHighSet();

	if (high && !_profile->high.isPresent())
		high = false;
	if (!high && !_profile->low.isPresent())
		high = true;

	return high ? _profile->high : _profile->low;
}

void WizardryEngine::initTileScreen() {
	// The 640 wide sets are shown at 640x400; see TileRenderer. The others
	// at their own size.
	const GfxSet &gfx = getGfxSet();
	const int height = gfx.screenW == 640 ? 400 : gfx.screenH;
	initGraphics(gfx.screenW, height);

	// The title of the PlayStation has a mode of its own
	if (getScreen()) {
		getScreen()->create(gfx.screenW, height, Graphics::PixelFormat::createFormatCLUT8());
		_globals.applyPalette();
		_globals._tiles.markAllDirty();
	}
}

Common::String WizardryEngine::getGameId() const {
	return _gameDescription->desc.gameId;
}

Common::Error WizardryEngine::run() {
	_profile = findProfile(getGameType(), getPlatform(), (Edition)_gameDescription->edition);
	if (!_profile)
		error("No profile for %s on %s", getGameId().c_str(),
			Common::getPlatformDescription(getPlatform()));
	_reader = createReleaseReader(*_profile);
	_globals._rules = makeRules(*_profile);

	initTileScreen();

	// Set the engine's debugger console
	setDebugger(new Console());

	if (_reader->hasSpeaker()) {
		_speaker = new Audio::PCSpeaker();
		_speaker->init();
	}

	// Setup globals
	g_globals->setup();

	// Play the game
	runGame();

	return Common::kNoError;
}

bool WizardryEngine::msgKeypress(const KeypressMessage &msg) {
	// WIZARDRY 12 reads a character, turns lower case to upper, and takes
	// only those below '[' or above DEL; Tab is the engine's map key
	if (hasWerdna() && _globals._party.size() > 0 && msg.keycode != Common::KEYCODE_TAB &&
			(!ConfMan.hasKey("key_experience") || ConfMan.getBool("key_experience"))) {
		const uint16 ascii = Town::TownView::keyToAscii(msg);
		Character &werdna = _globals._party.member(0);
		if (ascii && (ascii < '[' || ascii > 127) && werdna.experience > 0) {
			--werdna.experience;
			++_keyExperience;
		}
	}
	return Events::msgKeypress(msg);
}

void WizardryEngine::applyGameSettings() {
	if (_profile) {
		_globals.applyPalette();
		_globals.loadMessages();
		_globals._tiles.markAllDirty();
	}
}

bool WizardryEngine::canSaveGameStateCurrently(Common::U32String *msg) {
	// Not on the title screen, where there is nothing yet to save
	if (hasTown())
		return isPresent(&g_events->views()._townCastle);
	if (!hasWerdna())
		return false;
	const InMaze::MazeView &maze = g_events->views()._werdnaMaze;
	return focusedView() == &maze && maze.waitsForCommand();
}

Common::Error WizardryEngine::syncGame(Common::Serializer &s) {
	// Only the releases with a game to play have anything to save
	if (!hasTown() && !hasWerdna()) {
		int dummy = 0;
		s.syncAsUint32LE(dummy);
		return Common::kNoError;
	}

	// The game the save belongs to, then what the original writes back
	// into its scenario file: the characters, who is in the party, the
	// stock of the trading post and the maze levels as they are after what
	// happened on them. Then the squares of each level the party has stood
	// on, Wizardry V's changed levels, flags and people, and the museum.
	enum {
		kSaveVersion = 1,
		kMaxLevels = 64
	};
	if (!s.syncVersion(kSaveVersion) || s.getVersion() != kSaveVersion)
		return Common::kReadingFailed;

	uint16 game = getGameType();
	s.syncAsUint16LE(game);
	if (s.isLoading() && game != getGameType())
		return Common::kReadingFailed;
	if (hasWerdna())
		return syncWerdna(s);

	if (s.isSaving()) {
		_globals._party.synchronize(s, getGameType() == kWizardry5);
		_globals._items.synchronize(s);

		uint16 count = _globals._mazeLevels.size();
		s.syncAsUint16LE(count);
		for (uint i = 0; i < count; ++i)
			_globals._mazeLevels[i].synchronize(s);
		_globals._explored.synchronize(s, count);
		if (getGameType() == kWizardry5)
			_globals._blockLevels.synchronize(s);
		_globals._party.museum().synchronize(s);
		return Common::kNoError;
	}

	// Loading: everything is read into copies first, so a save that is
	// damaged or does not belong to this game changes nothing
	Party party;
	ItemList items = _globals._items;
	if (!party.synchronize(s, getGameType() == kWizardry5) || !items.synchronize(s))
		return Common::kReadingFailed;

	uint16 count = 0;
	s.syncAsUint16LE(count);
	if (count > kMaxLevels)
		return Common::kReadingFailed;

	Common::Array<MazeLevel> levels;
	levels.resize(count);
	for (uint i = 0; i < count; ++i)
		levels[i].synchronize(s);
	ExploredMap explored;
	explored.synchronize(s, count);
	BlockLevels blockLevels;
	blockLevels.reset(_globals._scenario);
	if (getGameType() == kWizardry5 && !blockLevels.synchronize(s))
		return Common::kReadingFailed;
	Museum museum = _globals._party.museum();
	if (!museum.synchronize(s))
		return Common::kReadingFailed;
	if (s.err())
		return Common::kReadingFailed;
	if (_museumOnly) {
		*_museumOnly = museum;
		return Common::kNoError;
	}

	_globals._party = party;
	_globals._party.museum() = museum;
	_globals._items = items;
	_globals._mazeLevels = levels;
	_globals._explored = explored;
	_globals._blockLevels = blockLevels;

	// The view on screen may show what is no longer true
	if (focusedView())
		replaceView(&g_events->views()._townCastle, true);

	return Common::kNoError;
}

bool WizardryEngine::readSavedMuseum(Museum &museum) {
	// The newest save: dates and times sort as text
	const Common::String target = ConfMan.getActiveDomainName();
	const SaveStateList saves = getMetaEngine()->listSaves(target.c_str());
	int newest = -1;
	Common::String newestWhen;
	for (const SaveStateDescriptor &save : saves) {
		const SaveStateDescriptor info = getMetaEngine()->querySaveMetaInfos(target.c_str(), save.getSaveSlot());
		const Common::String when = info.getSaveDate() + " " + info.getSaveTime();
		if (newest < 0 || when >= newestWhen) {
			newest = save.getSaveSlot();
			newestWhen = when;
		}
	}
	if (newest < 0)
		return false;

	Common::InSaveFile *file = getSaveFileManager()->openForLoading(getSaveStateName(newest));
	if (!file)
		return false;
	Museum read = museum;
	_museumOnly = &read;
	Common::Serializer s(file, nullptr);
	const bool ok = syncGame(s).getCode() == Common::kNoError;
	_museumOnly = nullptr;
	delete file;

	if (ok)
		museum = read;
	return ok;
}

Common::Error WizardryEngine::syncWerdna(Common::Serializer &s) {
	WerdnaSaveGame game;
	ExploredMap explored = _globals._explored;
	uint32 keysHigh = (uint32)(_keyExperience >> 32), keysLow = (uint32)_keyExperience;

	if (s.isSaving())
		game = WerdnaStart::currentGame();

	byte block[WerdnaSaveGame::kBlockSize];
	memcpy(block, game.block(), sizeof(block));
	s.syncBytes(block, sizeof(block));

	Common::Array<byte> state = game.levelState();
	uint16 stateSize = state.size();
	s.syncAsUint16LE(stateSize);
	if (stateSize != 0 && stateSize != WerdnaSaveGame::kLevelStateSize)
		return Common::kReadingFailed;
	state.resize(stateSize);
	if (stateSize)
		s.syncBytes(state.data(), stateSize);

	uint16 levels = ExploredMap::kMaxLevels;
	s.syncAsUint16LE(levels);
	if (levels > ExploredMap::kMaxLevels)
		return Common::kReadingFailed;
	explored.synchronize(s, levels);
	s.syncAsUint32LE(keysHigh);
	s.syncAsUint32LE(keysLow);

	if (s.isSaving())
		return Common::kNoError;
	if (s.err())
		return Common::kReadingFailed;

	game.setBlock(block);
	game.setLevelState(state);
	if (game.isNewGame())
		return Common::kReadingFailed;
	_globals._explored = explored;
	_keyExperience = ((int64)keysHigh << 32) | keysLow;
	WerdnaStart::resume(game);
	return Common::kNoError;
}

} // End of namespace Wizardry
