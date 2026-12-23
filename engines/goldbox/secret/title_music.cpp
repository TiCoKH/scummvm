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

#include "goldbox/secret/title_music.h"
#include "audio/fmopl.h"
#include "audio/mixer.h"
#include "common/config-manager.h"
#include "common/endian.h"
#include "common/util.h"

namespace Goldbox {
namespace Secret {

namespace {

// The driver sets the timer to 1193182 / 16384 = 72.8 Hz.
const int kTimerRate = 73;
// Lengths are divided by this for ticks.
const uint32 kTempo = 118;
const uint32 kLongestNote = 0x6900;

// Event codes; lower ones are notes.
const uint8 kEventRest = 0x80;
const uint8 kEventInstrument = 0x81;
const uint8 kEventEnd = 0xFF;
// In an event's length.
const uint8 kLengthTied = 0x40;

// The block: "GLBR", its size, 2 bytes, then the instruments' count and
// sizes and the instruments. "SLBR" follows with the songs' count, their
// offsets and the songs.
const uint32 kInstrumentCount = 10;
const uint32 kInstrumentSizes = 12;
const uint32 kSongCount = 8;
const uint32 kSongOffsets = 10;
// A song: 3 bytes, the track count, the tracks' offsets, the tracks.
const uint32 kTrackCount = 3;
const uint32 kTrackOffsets = 4;
const uint32 kTrackData = 14;

// An instrument's bytes; the pairs are modulator and carrier.
const int kInstrFlags = 2;
const int kInstrLevel = 4;
const int kInstrAttack = 6;
const int kInstrSustain = 8;
const int kInstrFeedback = 10;

const uint8 kModulator[] = { 0, 1, 2 };
const uint8 kCarrier[] = { 3, 4, 5 };

const uint16 kFrequencies[] = {
	0x157, 0x16D, 0x181, 0x198, 0x1B1, 0x1CB,
	0x1E6, 0x203, 0x222, 0x243, 0x266, 0x28A
};

/** A length: a power of two, dotted, or some parts of 3, 5 or 7. */
uint32 noteLength(uint8 code) {
	uint32 length = kLongestNote >> (code & 7);
	if (code & 8)
		length = (length >> 1) * 3;
	const uint32 parts = (code & 0x30) >> 3;
	if (parts)
		length = length / (parts + 1) * parts;
	return length;
}

} // namespace

TitleMusic::TitleMusic() {
	memset(_instruments, 0, sizeof(_instruments));
	memset(_trackStart, 0, sizeof(_trackStart));
}

TitleMusic::~TitleMusic() {
	stop();
}

bool TitleMusic::start(const Common::Array<uint8> &data) {
	stop();
	_data = data;
	if (!parse())
		return false;

	// The chip's stream does not follow the music volume.
	const int volume = MIN<int>(ConfMan.getInt("music_volume"),
		Audio::Mixer::kMaxMixerVolume);
	if (volume <= 0)
		return true;
	_attenuation = (int)(20 * log10((double)Audio::Mixer::kMaxMixerVolume / volume)
		/ 0.75 + 0.5);

	_opl.reset(OPL::Config::create());
	if (!_opl || !_opl->init()) {
		_opl.reset();
		return false;
	}
	resetChip();
	_ticks = 0;
	startTracks();
	_opl->start(new Common::Functor0Mem<void, TitleMusic>(this,
		&TitleMusic::onTimer), kTimerRate);
	return true;
}

void TitleMusic::stop() {
	if (_opl)
		_opl->stop();
	_opl.reset();
}

bool TitleMusic::parse() {
	const uint32 size = _data.size();
	const byte *data = _data.data();
	if (size < kInstrumentSizes || READ_BE_UINT32(data) != MKTAG('G', 'L', 'B', 'R'))
		return false;

	const uint32 count = READ_BE_UINT16(data + kInstrumentCount);
	uint32 pos = kInstrumentSizes + count * 2;
	if (count < (uint32)kVoices || pos > size)
		return false;
	for (int i = 0; i < kVoices; ++i) {
		const uint32 length = READ_BE_UINT16(data + kInstrumentSizes + i * 2);
		if (length < (uint32)kInstrumentSize || pos + length > size)
			return false;
		memcpy(_instruments[i], data + pos, kInstrumentSize);
		pos += length;
	}

	const uint32 songs = READ_BE_UINT32(data + 4);
	if (songs > size || size - songs < kSongOffsets
			|| READ_BE_UINT32(data + songs) != MKTAG('S', 'L', 'B', 'R'))
		return false;
	const uint32 song = songs + kSongOffsets + (data[songs + kSongCount] + 1) * 2;
	if (song + kTrackData > size || data[song + kTrackCount] <= kVoices)
		return false;
	for (int i = 0; i < kVoices; ++i)
		_trackStart[i] = song + kTrackData
			+ READ_BE_UINT16(data + song + kTrackOffsets + (i + 1) * 2);
	return true;
}

void TitleMusic::startTracks() {
	for (int i = 0; i < kVoices; ++i) {
		_tracks[i] = Track();
		_tracks[i].pos = _trackStart[i];
		_tracks[i].time = _ticks;
		_tracks[i].playing = true;
	}
}

void TitleMusic::onTimer() {
	// The driver looks at the tracks every other tick.
	if (++_ticks & 1)
		return;
	bool playing = false;
	for (int i = 0; i < kVoices; ++i) {
		if (_tracks[i].playing && _tracks[i].time <= _ticks)
			runTrack(i);
		playing = playing || _tracks[i].playing;
	}
	if (!playing)
		startTracks();
}

void TitleMusic::runTrack(int voice) {
	Track &track = _tracks[voice];
	if (track.state == kNoteRepeats) {
		silence(voice);
		++track.time;
		return;
	}

	while (track.pos + 1 < _data.size() && _data[track.pos] > kEventRest
			&& _data[track.pos] != kEventEnd) {
		// The other codes do nothing in this song.
		if (_data[track.pos] == kEventInstrument) {
			silence(voice);
			setInstrument(voice);
		}
		track.pos += 2;
	}
	if (track.pos + 1 >= _data.size() || _data[track.pos] == kEventEnd) {
		silence(voice);
		track.playing = false;
		return;
	}
	playEvent(voice);
}

void TitleMusic::playEvent(int voice) {
	Track &track = _tracks[voice];
	const uint8 note = _data[track.pos];
	const uint8 length = _data[track.pos + 1];
	track.pos += 2;

	track.fraction += noteLength(length);
	track.time += track.fraction / kTempo;
	track.fraction %= kTempo;

	if (note == kEventRest) {
		silence(voice);
		return;
	}
	if (track.state != kNoteTied) {
		silence(voice);
		noteOn(voice, note);
	}
	if (length & kLengthTied) {
		track.state = kNoteTied;
	} else if (track.pos < _data.size() && _data[track.pos] == note) {
		--track.time;
		track.state = kNoteRepeats;
	} else {
		track.state = kNoteEnds;
	}
}

void TitleMusic::silence(int voice) {
	if (_tracks[voice].state != kNoteSilent)
		noteOff(voice);
	_tracks[voice].state = kNoteSilent;
}

void TitleMusic::resetChip() {
	_opl->writeReg(0x01, 0);
	_opl->writeReg(0x08, 0x40);
	// The driver leaves the three rhythm voices on, unused.
	_opl->writeReg(0xBD, 0x20);
	for (int i = 0; i < kVoices; ++i) {
		noteOff(i);
		setInstrument(i);
	}
}

void TitleMusic::setInstrument(int voice) {
	// Each voice has the instrument of its number.
	const byte *instrument = _instruments[voice];
	const uint8 slots[] = { kModulator[voice], kCarrier[voice] };
	for (int i = 0; i < 2; ++i) {
		_opl->writeReg(0x40 + slots[i], instrument[kInstrLevel + i]);
		_opl->writeReg(0x60 + slots[i], instrument[kInstrAttack + i]);
		_opl->writeReg(0x80 + slots[i], instrument[kInstrSustain + i]);
		_opl->writeReg(0x20 + slots[i], instrument[kInstrFlags + i]);
	}
	_opl->writeReg(0xC0 + voice, instrument[kInstrFeedback]);
}

void TitleMusic::noteOff(int voice) {
	_opl->writeReg(0xA0 + voice, 0x4A);
	_opl->writeReg(0xB0 + voice, 0x0E);
}

void TitleMusic::noteOn(int voice, uint8 note) {
	noteOff(voice);
	const uint8 level = _instruments[voice][kInstrLevel + 1];
	// Notes play at 127 / 128 of the instrument's level.
	const int loudness = ((0x3F - (level & 0x3F)) * 127 >> 7) - _attenuation;
	_opl->writeReg(0x40 + kCarrier[voice],
		(level & 0xC0) | (0x3F - MAX(loudness, 0)));

	const int octave = CLIP(note / 12 - 1, 0, 7);
	const uint16 frequency = kFrequencies[note % 12];
	_opl->writeReg(0xA0 + voice, frequency & 0xFF);
	_opl->writeReg(0xB0 + voice, 0x20 | octave << 2 | frequency >> 8);
}

} // namespace Secret
} // namespace Goldbox
