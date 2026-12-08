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

protected:
	// Engine APIs
	Common::Error run() override;

	/**
	 * Returns true if the game should quit
	 */
	bool shouldQuit() const override {
		return Engine::shouldQuit();
	}

	/**
	 * Wizardry IV: WIZARDRY 12, the key reader, takes a point of
	 * Werdna's experience for every key it reads while he has any,
	 * unless the "key_experience" option is off
	 */
	bool msgKeypress(const KeypressMessage &msg) override;

public:
	WizardryEngine(OSystem *syst, const WizardryGameDescription *gameDesc);
	~WizardryEngine() override;

	uint32 getFeatures() const;

	enum SpeakerCue {
		kCueBeep = 0,     ///< a key that is not taken
		kCueStep = 1,     ///< a step forward in the maze
		kCueWall = 2      ///< walking into a wall
	};

	/**
	 * The sounds of the driver's speaker call. The game asks for others
	 * too (3 to 7, for spells, deaths and the end), which the IBM-PC
	 * driver leaves silent.
	 */
	void speakerCue(int cue);

	GameType getGameType() const;
	DataFamily getFamily() const;
	Common::Platform getPlatform() const;

	/**
	 * Apple II only: true if the data is inside a disk image
	 */
	bool isDiskImage() const;

	/**
	 * File names and formats of this release. It is nullptr for the
	 * Apple II release, which does not use the table.
	 */
	const Profile *getProfile() const {
		return _profile;
	}

	/** Reads the files of this release; nullptr where getProfile() is */
	ReleaseReader *getReader() const {
		return _reader;
	}

	/**
	 * The graphics files to use: the "200" or the "400" set, as chosen
	 * in the game options and as far as the release has them
	 */
	const GfxSet &getGfxSet() const;

	/**
	 * True for the releases whose town can be entered so far: Wizardry I
	 * to III, and V (its castle and tavern), on the IBM-PC and the PC-98
	 */
	bool hasTown() const {
		return ((getGameType() >= kWizardry1 && getGameType() <= kWizardry3) || getGameType() == kWizardry5) &&
			_reader != nullptr;
	}

	/**
	 * True for Wizardry IV on the IBM-PC and the PC-98, which starts in the
	 * maze with Werdna and has no town
	 */
	bool hasWerdna() const {
		return getGameType() == kWizardry4 && _reader != nullptr;
	}

	/** Wizardry IV: the experience keys took since the game started */
	int64 keyExperience() const { return _keyExperience; }
	void clearKeyExperience() { _keyExperience = 0; }

	/**
	 * False for Wizardry II and III, whose characters all come from another
	 * scenario: their training grounds have no C)REATE
	 */
	bool canCreateCharacters() const {
		return getGameType() != kWizardry2 && getGameType() != kWizardry3;
	}

	/**
	 * What wins the game when it is brought back to town; none where
	 * that is not known yet
	 */
	Maze::Goal goal() const {
		switch (getGameType()) {
		case kWizardry1:
			return Maze::kGoalAmulet;
		case kWizardry2:
			return Maze::kGoalStaff;
		case kWizardry3:
			return Maze::kGoalOrb;
		case kWizardry5:
			return Maze::kGoalSorn;
		default:
			return Maze::kGoalNone;
		}
	}

	/**
	 * True for the releases whose items and monsters the gallery can show:
	 * those of hasTown(), and Wizardry IV
	 */
	bool hasScenarioData() const {
		return getGameType() >= kWizardry1 && getGameType() <= kWizardry4 && _reader != nullptr;
	}

	/**
	 * Returns the game Id
	 */
	Common::String getGameId() const;

	/**
	 * Gets a random number
	 */
	uint32 getRandomNumber(uint maxNum) {
		return _randomSource.getRandomNumber(maxNum);
	}

	bool hasFeature(EngineFeature f) const override {
		return
		    (f == kSupportsLoadingDuringRuntime) ||
		    (f == kSupportsSavingDuringRuntime) ||
		    (f == kSupportsReturnToLauncher);
	};

	/**
	 * After the options dialog: the CGA palette may have changed
	 */
	void applyGameSettings() override;

	bool canLoadGameStateCurrently(Common::U32String *msg = nullptr) override {
		return hasTown() || hasWerdna();
	}
	/**
	 * In the castle; for Wizardry IV while Werdna waits for a command in
	 * the maze
	 */
	bool canSaveGameStateCurrently(Common::U32String *msg = nullptr) override;

	/**
	 * Uses a serializer to allow implementing savegame
	 * loading and saving using a single method
	 */
	Common::Error syncGame(Common::Serializer &s);
	/**
	 * Wizardry IV: the save game SHOPS 7 writes, with the level-5 state,
	 * then the squares stood on and the experience the keys took
	 */
	Common::Error syncWerdna(Common::Serializer &s);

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
#define SHOULD_QUIT ::Wizardry::g_engine->shouldQuit()

} // End of namespace Wizardry

#endif // WIZARDRY_H
