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

#include "wizardry/sid_sound.h"
#include "audio/sid.h"
#include "common/util.h"

namespace Wizardry {

enum {
	kTicksPerSecond = 60,
	kVoiceRegisters = 7,
	kRegFrequencyLow = 0,
	kRegFrequencyHigh = 1,
	kRegControl = 4,
	kRegSustainRelease = 6,
	kRegVolume = 24
};

// Waveforms, with the gate open
enum {
	kTriangle = 0x11,
	kSawtooth = 0x21,
	kNoise = 0x81
};

struct SidNote {
	uint16 frequency;
	byte control;
	byte ticks;
};

// In the order of the speaker cues. In I and II the beep is on the second voice,
// ring modulated by the first, but that one is stopped at once.
static const SidNote kEffects[][2] = {
	{ { 0x2af8, kTriangle, 4 }, { 0, 0, 0 } },
	{ { 0x07d0, kNoise, 1 }, { 0x1388, kNoise, 1 } },
	{ { 0x1388, kNoise, 1 }, { 0x05dc, kSawtooth, 4 } }
};

SidSound::~SidSound() {
	if (_sid)
		_sid->stop();
	delete _sid;
}

bool SidSound::init() {
	_sid = SID::Config::create(SID::Config::kSidNTSC);
	if (!_sid || !_sid->init()) {
		delete _sid;
		_sid = nullptr;
		return false;
	}

	for (int voice = 0; voice < kVoices; ++voice)
		_sid->writeReg(voice * kVoiceRegisters + kRegSustainRelease, 0xf0);
	_sid->writeReg(kRegVolume, 0x0f);
	_sid->start(new Common::Functor0Mem<void, SidSound>(this, &SidSound::onTimer), kTicksPerSecond);
	return true;
}

void SidSound::play(int effect) {
	if (effect < 0 || effect >= (int)ARRAYSIZE(kEffects))
		return;

	Common::StackLock lock(_mutex);
	_pending = effect;
}

void SidSound::writeVoice(int voice, uint16 frequency, byte control) {
	const int base = voice * kVoiceRegisters;
	_sid->writeReg(base + kRegFrequencyLow, frequency & 0xff);
	_sid->writeReg(base + kRegFrequencyHigh, frequency >> 8);
	_sid->writeReg(base + kRegControl, control);
}

void SidSound::onTimer() {
	Common::StackLock lock(_mutex);

	if (_pending >= 0) {
		for (int voice = 0; voice < kVoices; ++voice) {
			const SidNote &note = kEffects[_pending][voice];
			writeVoice(voice, note.frequency, note.control);
			_ticksLeft[voice] = note.ticks;
		}
		_pending = -1;
		return;
	}

	for (int voice = 0; voice < kVoices; ++voice) {
		if (_ticksLeft[voice] && !--_ticksLeft[voice])
			writeVoice(voice, 0, 0);
	}
}

} // End of namespace Wizardry
