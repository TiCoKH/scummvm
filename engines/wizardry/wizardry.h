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

#ifndef WIZARDRY_H
#define WIZARDRY_H

#include "common/scummsys.h"
#include "common/system.h"
#include "common/error.h"
#include "common/fs.h"
#include "common/hash-str.h"
#include "common/random.h"
#include "common/serializer.h"
#include "common/util.h"
#include "audio/softsynth/pcspk.h"
#include "engines/engine.h"
#include "engines/savestate.h"
#include "graphics/screen.h"

#include "wizardry/detection.h"
#include "wizardry/events.h"
#include "wizardry/profile.h"
#include "wizardry/data/globals.h"
#include "wizardry/resources/release_reader.h"

namespace Wizardry {

struct WizardryGameDescription;

class WizardryEngine : public Engine, public Events {
private:
	const WizardryGameDescription *_gameDescription;
	Common::RandomSource _randomSource;
	Globals _globals;
	const Profile *_profile = nullptr;
	ReleaseReader *_reader = nullptr;
	Audio::PCSpeaker *_speaker = nullptr;
	int64 _keyExperience = 0;   ///< Wizardry IV: the experience keys took
	/** When set, loading a save only reads its museum into it */
	Museum *_museumOnly = nullptr;

protected:
	// Engine APIs
	Common::Error run() override;

	bool shouldQuit() const override {
		return Engine::shouldQuit();
	}

	/** Wizardry IV: each key costs a point of experience (WIZARDRY 12) */
	bool msgKeypress(const KeypressMessage &msg) override;

public:
	WizardryEngine(OSystem *syst, const WizardryGameDescription *gameDesc);
	~WizardryEngine() override;

	enum SpeakerCue {
		kCueBeep = 0,     ///< a key that is not taken
		kCueStep = 1,     ///< a step forward in the maze
		kCueWall = 2      ///< walking into a wall
	};

	/** The speaker sounds; the IBM-PC driver leaves cues 3 to 7 silent */
	void speakerCue(int cue);

	GameType getGameType() const;
	Common::Platform getPlatform() const;

	const Profile *getProfile() const {
		return _profile;
	}

	ReleaseReader *getReader() const {
		return _reader;
	}

	/** The "200" or the "400" set, as the game options choose */
	const GfxSet &getGfxSet() const;

	/** Sets the screen mode of the tile screen, and draws it again */
	void initTileScreen();

	bool hasTown() const {
		return _globals._rules.town;
	}

	bool hasWerdna() const {
		return _globals._rules.isWerdna();
	}

	/** Wizardry IV: the experience keys took since the game started */
	int64 keyExperience() const { return _keyExperience; }
	void clearKeyExperience() { _keyExperience = 0; }

	Common::String getGameId() const;

	uint32 getRandomNumber(uint maxNum) {
		return _randomSource.getRandomNumber(maxNum);
	}

	bool hasFeature(EngineFeature f) const override {
		return
		    (f == kSupportsLoadingDuringRuntime) ||
		    (f == kSupportsSavingDuringRuntime) ||
		    (f == kSupportsReturnToLauncher);
	};

	void applyGameSettings() override;

	bool canLoadGameStateCurrently(Common::U32String *msg = nullptr) override {
		return hasTown() || hasWerdna();
	}
	bool canSaveGameStateCurrently(Common::U32String *msg = nullptr) override;

	/** The "maze_save" option, which the original does not have */
	bool mazeSaveAllowed() const;

	Common::Error syncGame(Common::Serializer &s);
	/** The save game of SHOPS 7, then the maze as it is for "restore_maze" */
	Common::Error syncWerdna(Common::Serializer &s);

	/**
	 * Llylgamyn Saga: reads the museum of the newest save, as the original
	 * reads its memory card before a game
	 * @returns false if there is no save, or it cannot be read
	 */
	bool readSavedMuseum(Museum &museum);

	Common::Error saveGameStream(Common::WriteStream *stream, bool isAutosave = false) override {
		Common::Serializer s(nullptr, stream);
		return syncGame(s);
	}
	Common::Error loadGameStream(Common::SeekableReadStream *stream) override {
		Common::Serializer s(stream, nullptr);
		return syncGame(s);
	}
};

extern WizardryEngine *g_engine;

} // End of namespace Wizardry

#endif // WIZARDRY_H
