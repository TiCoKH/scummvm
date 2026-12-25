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

#ifndef ULTIMA_ULTIMA1_TOWNS_SOUND_H
#define ULTIMA_ULTIMA1_TOWNS_SOUND_H

#include "common/array.h"

class EuphonyPlayer;

namespace Audio {
class Mixer;
}

namespace Ultima {
namespace Ultima1 {

/** Tunes of the game. The others can only be heard in the music test. */
enum TownsTune {
	kTuneWorld = 0,
	kTuneSpace = 1,
	kTuneDungeon = 2,
	kTuneBattle = 3,
	kTuneCastle = 6,
	kTuneCity = 8
};

/** Audio tracks of the CD */
enum TownsCdTrack {
	kCdTrackTitle = 4,		// Also for the intro
	kCdTrackRoster = 7,
	kCdTrackEnding = 8
};

/** Sound effects, named after the list in the sound test */
enum TownsEffect {
	kEffectBump,
	kEffectWhat,
	kEffectSwell,
	kEffectFuzz,
	kEffectFire,
	kEffectCast,
	kEffectSword,
	kEffectMonster,
	kEffectHit,
	kEffectDoor,
	kEffectSpell,
	kEffectWhirl,
	kEffectWind,
	kEffectPunch,
	kEffectCount
};

/**
 * Music and sound effects of the FM Towns version. It stays silent when the
 * files are missing.
 */
class TownsSound {
public:
	static const int kTuneCount = 12;

	TownsSound(Audio::Mixer *mixer);
	~TownsSound();

	/** Play one of the tunes (0 to 11) until another one starts */
	void playTune(int number);
	/** Play a track of the CD, if there is one, until something else starts */
	void playCdTrack(TownsCdTrack track);
	/** Also stops the CD */
	void stopTune();

	/** Play an effect after those of the same turn, cutting them short */
	void playEffect(int number);
	/** Forget the effects that haven't started yet */
	void clearPendingEffects();

	/** Switch to the next combination of music and effects being on or off */
	void cycleMode();
	bool isMusicOn() const { return !(_mode & 1); }
	bool areEffectsOn() const { return !(_mode & 2); }
	/** Use the volume settings of ScummVM */
	void updateVolume();

	/** Must be called regularly */
	void update();

private:
	EuphonyPlayer *_player;
	Common::Array<byte> _track;
	uint _loopStart = 0;	// Where the introduction ends, until it has been played
	Common::Array<byte> _effects[kEffectCount];
	Common::Array<int> _pendingEffects;
	uint32 _nextEffectTime = 0;
	int _mode = 0;

	void loadInstruments();
	void loadEffects();
	/** Returns false if the file is missing or damaged */
	bool loadTrack(const char *name, int &barLength, int &tempo);
	/** Position in the track after a number of bars */
	uint findBar(int bar) const;
	void startEffect(int number);
};

} // namespace Ultima1
} // namespace Ultima

#endif
