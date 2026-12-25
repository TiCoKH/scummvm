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

#include "ultima/ultima1/towns_sound.h"

#include "audio/mixer.h"
#include "audio/softsynth/fmtowns_pc98/towns_euphony.h"
#include "backends/audiocd/audiocd.h"
#include "common/config-manager.h"
#include "common/endian.h"
#include "common/file.h"
#include "common/system.h"
#include "common/textconsole.h"

namespace Ultima {
namespace Ultima1 {

static const int FM_CHANNELS = 6;
static const int EFFECT_CHANNEL = 0x47;
static const int PAN_CENTER = 0x40;
static const int MAX_VOLUME = 127;
static const int PART_COUNT = 32;

// Track files
static const int64 TRACK_BAR_LENGTH_POS = 0x804;
static const uint TRACK_HEADER_SIZE = 0x806;
static const uint EVENT_SIZE = 6;
static const byte EVENT_BAR = 0xf2;
static const byte EVENT_END = 0xfe;
static const byte EVENT_NONE = 0xff;

// Effect files
static const uint EFFECT_HEADER_SIZE = 32;
static const uint EFFECT_LENGTH_POS = 12;
static const uint EFFECT_LOOP_POS = 16;
static const uint EFFECT_LOOP_SIZE = 8;
static const uint EFFECT_NOTE_POS = 28;

// Estimate, as the original waits between the steps of a fight
static const uint32 EFFECT_MILLIS = 250;

// In the order of TownsEffect
static const char *const EFFECT_FILES[kEffectCount] = {
	"BUMP.SND", "WHAT.SND", "MAGIC3.SND", "BUL1.SND", "FIRE.SND",
	"MAGIC4.SND", "KATANA1.SND", "MONSTER1.SND", "BOMB5.SND", "DOOR3.SND",
	"BOMB4.SND", "MAGIC2.SND", "UZUMAKI1.SND", "BOMB2.SND"
};

struct Tune {
	const char *_file;
	byte _instruments[FM_CHANNELS];	// Starting with 1
	byte _parts[FM_CHANNELS];		// Same
	byte _loopBar;					// The bars before it are only played once
	byte _lastBar;
};

static const Tune TUNES[TownsSound::kTuneCount] = {
	{ "MAP.EUP", { 9, 5, 5, 5, 27, 122 }, { 2, 3, 3, 3, 7, 10 }, 4, 27 },
	{ "SOUGON.EUP", { 18, 18, 18, 31, 9, 122 }, { 2, 2, 2, 3, 5, 10 }, 0, 27 },
	{ "DUNGEON.EUP", { 112, 13, 13, 117, 8, 122 }, { 2, 3, 3, 5, 7, 10 }, 0, 19 },
	{ "MAPF1.EUP", { 22, 22, 4, 4, 32, 122 }, { 2, 2, 3, 3, 5, 10 }, 0, 22 },
	{ "MAPF2.EUP", { 1, 12, 12, 8, 114, 122 }, { 2, 3, 3, 5, 7, 10 }, 4, 31 },
	{ "DANF.EUP", { 19, 84, 84, 22, 22, 122 }, { 2, 3, 3, 5, 5, 10 }, 8, 35 },
	{ "OSIRO.EUP", { 4, 114, 9, 12, 12, 122 }, { 2, 7, 3, 5, 5, 10 }, 2, 19 },
	{ "BRIGHT1.EUP", { 8, 56, 56, 31, 31, 122 }, { 2, 3, 3, 5, 5, 10 }, 0, 15 },
	{ "TOWN.EUP", { 8, 81, 81, 31, 31, 122 }, { 2, 3, 3, 5, 5, 10 }, 0, 15 },
	{ "BRIGHT1.EUP", { 8, 56, 56, 31, 31, 122 }, { 2, 3, 3, 5, 5, 10 }, 1, 15 },
	{ "MAP.EUP", { 9, 4, 4, 4, 3, 122 }, { 2, 3, 3, 3, 7, 10 }, 4, 27 },
	{ "MAP.EUP", { 9, 4, 4, 4, 3, 122 }, { 2, 3, 3, 3, 7, 10 }, 4, 27 }
};

TownsSound::TownsSound(Audio::Mixer *mixer) : _player(new EuphonyPlayer(mixer)) {
	g_system->getAudioCDManager()->open();
	if (!_player->init()) {
		warning("Could not start the FM Towns sound");
		delete _player;
		_player = nullptr;
		return;
	}

	_player->driver()->reserveSoundEffectChannels(1);
	loadInstruments();
	loadEffects();
	updateVolume();
}

TownsSound::~TownsSound() {
	g_system->getAudioCDManager()->stop();
	// It uses the data of the track and the effects
	delete _player;
}

void TownsSound::playTune(int number) {
	// Also stops the CD, which works without the player
	stopTune();
	if (!_player)
		return;

	const Tune &tune = TUNES[number];
	int barLength, tempo;
	if (!loadTrack(tune._file, barLength, tempo))
		return;

	_loopStart = findBar(tune._loopBar);
	byte *end = &_track[findBar(tune._lastBar + 1)];
	end[0] = EVENT_END;
	end[2] = end[3] = 0;

	// The channels are the ones of the events, as in the original
	for (int i = 0; i < PART_COUNT; ++i) {
		_player->configPart_setType(i, 0xff);
		_player->configPart_remap(i, 0xff);
	}
	for (int i = 0; i < FM_CHANNELS; ++i) {
		_player->driver()->assignPartToChannel(i, tune._parts[i] - 1);
		_player->driver()->setInstrument(i, tune._instruments[i] - 1);
	}
	_player->setTempo(tempo);
	_player->setLoopStatus(true);
	_player->startTrack(&_track[0], _track.size(), barLength);
}

void TownsSound::playCdTrack(TownsCdTrack track) {
	const int CD_CHANNELS = 1;
	const int CD_VOLUME = 127;

	stopTune();
	// The driver mutes the CD until its volume is set
	if (_player)
		_player->driver()->setOutputVolume(CD_CHANNELS, CD_VOLUME, CD_VOLUME);
	// As in the original, the noise switch has no effect on the CD
	g_system->getAudioCDManager()->play(track, -1, 0, 0);
}

void TownsSound::stopTune() {
	if (_player)
		_player->stop();
	_loopStart = 0;
	g_system->getAudioCDManager()->stop();
}

void TownsSound::playEffect(int number) {
	_pendingEffects.push_back(number);
	update();
}

void TownsSound::clearPendingEffects() {
	_pendingEffects.clear();
}

void TownsSound::cycleMode() {
	const int MODES = 4;
	_mode = (_mode + 1) % MODES;
	updateVolume();
}

void TownsSound::updateVolume() {
	if (!_player)
		return;

	const bool mute = ConfMan.hasKey("mute") && ConfMan.getBool("mute");
	_player->driver()->setMusicVolume(
		mute || !isMusicOn() ? 0 : ConfMan.getInt("music_volume"));
	_player->driver()->setSoundEffectVolume(
		mute || !areEffectsOn() ? 0 : ConfMan.getInt("sfx_volume"));
}

void TownsSound::update() {
	if (!_player) {
		_pendingEffects.clear();
		return;
	}

	// Without its introduction, the track repeats from the right bar
	if (_loopStart != 0 && _player->getPosition() > &_track[_loopStart]) {
		memset(&_track[0], EVENT_NONE, _loopStart);
		_loopStart = 0;
	}

	const uint32 now = g_system->getMillis();
	if (!_pendingEffects.empty() && now >= _nextEffectTime) {
		startEffect(_pendingEffects.remove_at(0));
		_nextEffectTime = now + EFFECT_MILLIS;
	}
}

void TownsSound::loadInstruments() {
	const int INSTRUMENT_COUNT = 128;
	const int INSTRUMENT_SIZE = 48;
	const int NAME_SIZE = 8;

	Common::File f;
	byte data[INSTRUMENT_SIZE];
	if (!f.open("ULTIMA.FMB") || !f.seek(NAME_SIZE)) {
		warning("Could not load the FM Towns instruments");
		return;
	}
	for (int i = 0; i < INSTRUMENT_COUNT; ++i) {
		if (f.read(data, INSTRUMENT_SIZE) != INSTRUMENT_SIZE)
			break;
		_player->driver()->loadInstrument(0, i, data);
	}
}

void TownsSound::loadEffects() {
	for (int i = 0; i < kEffectCount; ++i) {
		Common::File f;
		if (!f.open(EFFECT_FILES[i]) || f.size() <= EFFECT_HEADER_SIZE) {
			warning("Could not load the FM Towns sound %s", EFFECT_FILES[i]);
			continue;
		}

		Common::Array<byte> &effect = _effects[i];
		effect.resize(f.size());
		if (f.read(&effect[0], effect.size()) != effect.size() ||
				READ_LE_UINT32(&effect[EFFECT_LENGTH_POS]) > effect.size() - EFFECT_HEADER_SIZE) {
			warning("The FM Towns sound %s is damaged", EFFECT_FILES[i]);
			effect.clear();
			continue;
		}
		// None of them are repeated
		memset(&effect[EFFECT_LOOP_POS], 0, EFFECT_LOOP_SIZE);
	}
}

bool TownsSound::loadTrack(const char *name, int &barLength, int &tempo) {
	Common::File f;
	if (!f.open(name) || f.size() < TRACK_HEADER_SIZE + EVENT_SIZE) {
		warning("Could not load the FM Towns music %s", name);
		return false;
	}

	f.seek(TRACK_BAR_LENGTH_POS);
	barLength = f.readByte();
	tempo = f.readByte();
	_track.resize((f.size() - TRACK_HEADER_SIZE) / EVENT_SIZE * EVENT_SIZE);
	return f.read(&_track[0], _track.size()) == _track.size();
}

uint TownsSound::findBar(int bar) const {
	uint pos = 0;
	for (; bar > 0 && pos + EVENT_SIZE < _track.size(); pos += EVENT_SIZE) {
		if (_track[pos] == EVENT_BAR)
			--bar;
	}
	return pos;
}

void TownsSound::startEffect(int number) {
	const Common::Array<byte> &effect = _effects[number];
	if (effect.empty())
		return;

	EuphonyDriver *driver = _player->driver();
	driver->stopSoundEffect(EFFECT_CHANNEL);
	driver->channelPan(EFFECT_CHANNEL, PAN_CENTER);
	driver->playSoundEffect(EFFECT_CHANNEL, effect[EFFECT_NOTE_POS], MAX_VOLUME, &effect[0]);
}

} // namespace Ultima1
} // namespace Ultima
