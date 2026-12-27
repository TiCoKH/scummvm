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
#include "wizardry/views/maze/werdna_maze_view.h"
#include "wizardry/views/town/town_view.h"
#include "wizardry/views/views.h"
#include "common/scummsys.h"
#include "common/config-manager.h"
#include "common/debug-channels.h"
#include "common/events.h"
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
	// The PC-98 driver (SYSTEM.INTERP 0x199C) turns the BIOS buzzer, a
	// fixed 2 kHz, on and off around LOOP rounds: 3 x 0x400 for the long
	// sound, 0x400 for the short one, 0x8000 between; 13 clocks a round
	// on an 8 MHz V30.
	enum {
		kDivisor = 533,
		kLongUs = 29000,
		kShortUs = 4000,
		kGapUs = 117000,
		kPc98Hz = 2000,
		kPc98LongUs = 3 * 0x400 * 13 / 8,
		kPc98ShortUs = 0x400 * 13 / 8,
		kPc98GapUs = 0x8000 * 13 / 8
	};

	if (!_speaker)
		return;

	const bool pc98 = getPlatform() == Common::kPlatformPC98;
	const float freq = pc98 ? (float)kPc98Hz : 1193182.0f / kDivisor;
	const uint32 longUs = pc98 ? kPc98LongUs : kLongUs;
	const uint32 shortUs = pc98 ? kPc98ShortUs : kShortUs;
	const uint32 gapUs = pc98 ? kPc98GapUs : kGapUs;

	switch (cue) {
	case kCueBeep:
		_speaker->playQueue(Audio::PCSpeaker::kWaveFormSquare, freq, longUs);
		break;
	case kCueStep:
		_speaker->playQueue(Audio::PCSpeaker::kWaveFormSquare, freq, shortUs);
		break;
	case kCueWall:
		_speaker->playQueue(Audio::PCSpeaker::kWaveFormSquare, freq, shortUs);
		_speaker->playQueue(Audio::PCSpeaker::kWaveFormSilence, 0, gapUs);
		_speaker->playQueue(Audio::PCSpeaker::kWaveFormSquare, freq, shortUs);
		break;
	default:
		break;
	}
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

Common::String WizardryEngine::getGameId() const {
	return _gameDescription->desc.gameId;
}

Common::Error WizardryEngine::run() {
	_profile = findProfile(getGameType(), getPlatform());
	if (!_profile)
		error("No profile for %s on %s", getGameId().c_str(),
			Common::getPlatformDescription(getPlatform()));
	_reader = createReleaseReader(*_profile);
	_globals._rules = makeRules(*_profile);

	// 320x200 for the four-colour CGA set. Everything else is 640 wide and
	// is shown at 640x400; see TileRenderer.
	const GfxSet &gfx = getGfxSet();
	initGraphics(gfx.screenW, gfx.screenW == 320 ? 200 : 400);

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
		return isPresent(&g_events->views()._townCastle) || mazeSaveAllowed();
	if (!hasWerdna())
		return false;
	const InMaze::MazeView &maze = g_events->views()._werdnaMaze;
	return focusedView() == &maze && maze.waitsForCommand();
}

bool WizardryEngine::mazeSaveAllowed() const {
	if (!hasTown() || !ConfMan.getBool("maze_save"))
		return false;
	const Views &views = g_events->views();
	if (getGameType() == kWizardry5)
		return focusedView() == &views._blockMaze && views._blockMaze.waitsForCommand();
	return focusedView() == &views._maze && views._maze.waitsForCommand();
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
	// on, and Wizardry V's changed levels, flags and people. Version 2
	// adds where the party is, for a save made in the maze, version 3 what
	// Wizardry IV itself does not save of the maze.
	enum {
		kSaveVersion = 3,
		kMaxLevels = 64
	};
	if (!s.syncVersion(kSaveVersion))
		return Common::kReadingFailed;

	uint16 game = getGameType();
	s.syncAsUint16LE(game);
	if (s.isLoading() && game != getGameType())
		return Common::kReadingFailed;
	if (hasWerdna())
		return syncWerdna(s);

	const bool wizardry5 = getGameType() == kWizardry5;
	if (s.isSaving()) {
		// The level the party is on is kept back as on leaving it
		byte inMaze = mazeSaveAllowed() ? 1 : 0;
		const int level = _globals._mazeState.level;
		if (inMaze && !wizardry5 && level >= 1 && level <= (int)_globals._mazeLevels.size()) {
			_globals._mazeLevels[level - 1] = _globals._mazeLevel;
			_globals._mazeLevels[level - 1].clearSquareAux();
		}

		_globals._party.synchronize(s, wizardry5);
		_globals._items.synchronize(s);

		uint16 count = _globals._mazeLevels.size();
		s.syncAsUint16LE(count);
		for (uint i = 0; i < count; ++i)
			_globals._mazeLevels[i].synchronize(s);
		_globals._explored.synchronize(s, count);
		if (wizardry5)
			_globals._blockLevels.synchronize(s);

		s.syncAsByte(inMaze, 2);
		if (inMaze && wizardry5)
			_globals._blockMazeState.synchronize(s);
		else if (inMaze)
			_globals._mazeState.synchronize(s);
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
	if (wizardry5 && !blockLevels.synchronize(s))
		return Common::kReadingFailed;

	byte inMaze = 0;
	s.syncAsByte(inMaze, 2);
	MazeState mazeState;
	BlockMazeState blockMazeState;
	if (inMaze && wizardry5)
		blockMazeState.synchronize(s);
	else if (inMaze)
		mazeState.synchronize(s);
	if (s.err() || (inMaze && !wizardry5 && (mazeState.level < 1 || mazeState.level > (int)count)))
		return Common::kReadingFailed;

	_globals._party = party;
	_globals._items = items;
	_globals._mazeLevels = levels;
	_globals._explored = explored;
	_globals._blockLevels = blockLevels;

	// The view on screen may show what is no longer true
	if (inMaze && wizardry5) {
		_globals._blockMazeState = blockMazeState;
		InMaze::BlockMazeView::resume();
	} else if (inMaze) {
		InMaze::MazeView::enter(&mazeState);
	} else if (focusedView()) {
		replaceView(&g_events->views()._townCastle, true);
	}

	return Common::kNoError;
}

Common::Error WizardryEngine::syncWerdna(Common::Serializer &s) {
	WerdnaSaveGame game;
	ExploredMap explored = _globals._explored;
	uint32 keysHigh = (uint32)(_keyExperience >> 32), keysLow = (uint32)_keyExperience;

	Werdna::Visit visit;
	if (s.isSaving()) {
		game = WerdnaStart::currentGame();
		visit = InMaze::WerdnaMazeView::visit();
	}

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
	if (s.getVersion() >= 3 && !visit.synchronize(s, _globals._scenario.levelCount()))
		return Common::kReadingFailed;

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
	if (!ConfMan.getBool("restore_maze"))
		visit = Werdna::Visit();
	WerdnaStart::resume(game, visit);
	return Common::kNoError;
}

} // End of namespace Wizardry
